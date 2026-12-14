# /// script
# requires-python = ">=3.10"
# dependencies = ["harp>=0.5", "pyserial"]
# ///
"""Step 13: StepRelative range and admission, and follow-on relative moves
(audit d0025ed findings 8, 5 and 10). Home first: uv run 11_home_rig.py --port <port>.

  slowjog    Motor<m>StepRelative = 20000 and 1000000 us must be refused (the pulse timer
             cannot go slower than 16.38 ms, so they ran at 61 pulses/s); 16000 runs at
             62.5 pulses/s for 2 s.
  admission  With every MaxPosition set to the current position (a positive jog has no
             room, so nothing moves), StepRelative [20,20,20,20] must be refused (four
             motors need at least 29 us) and [50,50,50,50] admitted.
  followon   MoveRelative +200, then +200 again after a delay swept across the end of the
             first move. Every trial must end at +400; a follow-on that arrives between
             the last pulse and the next planner tick was acknowledged and dropped.
  homing     (PR 1 review) While motor <m> homes, StepRelative with 0 for it and a jog for the
             next motor: the reply must match what happens. An array that is refused must
             leave every axis untouched; one with a jog for the homing motor is refused.
             Run with --only homing.

    uv run 13_jog_and_followon.py --port COM20 --motor 0
    uv run 13_jog_and_followon.py --port COM20 --only followon --trials 200

The admission check changes the travel limits: re-home afterwards (11_home_rig.py).
"""
import argparse
import struct
import sys
import threading
import time

from harp.device.client import DeviceError
from harp.protocol import MessageType

from stepper import add_port_arg, open_stepper, position, positions, read, sd, wait_stopped, write

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
add_port_arg(p)
p.add_argument("--motor", type=int, default=0)
p.add_argument("--park-mm", type=float, default=15.0)
p.add_argument("--mm-per-pulse", type=float, default=1 / 800)
p.add_argument("--only", choices=["slowjog", "admission", "followon", "homing"])
p.add_argument("--trials", type=int, default=160, help="follow-on trials")
args = p.parse_args()

m = args.motor
M = f"Motor{m}"
dev = open_stepper(args.port)
if not int(read(dev, sd.HomingState).homed) & (1 << m):
    sys.exit(f"motor {m} is not homed: run 11_home_rig.py first")
park = round(args.park_mm / args.mm_per_pulse)
lock = threading.Lock()
acked, stopped = [], []


def on_msg(msg):
    with lock:
        if msg.message_type == MessageType.Write:
            acked.append((msg.address, msg.has_error))
        elif msg.address == sd.MotorStopped.address:
            stopped.append(bytes(msg.payload_bytes)[0] >> 4)


dev.subscribe_all(on_msg, message_types=(MessageType.Event, MessageType.Write))


def frame(reg, fmt_pt, value):
    fmt, pt = fmt_pt
    body = bytes([reg.address, 255, pt]) + struct.pack(fmt, value)
    msg = bytes([2, len(body) + 1]) + body
    return msg + bytes([sum(msg) & 0xFF])


S32 = ("<i", 0x84)


def refused(reg, value) -> bool:
    try:
        write(dev, reg, value)
        return False
    except DeviceError:
        return True


def go_park():
    write(dev, getattr(sd, f"{M}MoveAbsolute"), park)
    wait_stopped(dev, m)


bad = []


def record(name, ok, detail):
    print(f"  {'ok  ' if ok else 'FAIL'} {name}: {detail}")
    if not ok:
        bad.append(name)


# ------------------------------------------------------------------- slowjog
if args.only in (None, "slowjog"):
    print("slowjog (finding 8)")
    go_park()
    reg = getattr(sd, f"{M}StepRelative")
    for us in (20000, 1000000, -20000):
        p0 = position(dev, m)
        r = refused(reg, us)
        if not r:
            time.sleep(2.0)
            write(dev, reg, 0)
            wait_stopped(dev, m)
        moved = position(dev, m) - p0
        record(f"StepRelative {us} us", r and moved == 0,
               "refused" if r else f"ACCEPTED, {abs(moved)} pulses in 2 s (asked {2e6 / abs(us):.0f})")
    p0 = position(dev, m)
    t0 = time.perf_counter()
    write(dev, reg, 16000)
    time.sleep(2.0)
    write(dev, reg, 0)
    dt = time.perf_counter() - t0
    wait_stopped(dev, m)
    moved = position(dev, m) - p0
    record("StepRelative 16000 us", abs(moved - 62.5 * dt) <= 8, f"{moved} pulses in {dt:.2f} s (expected {62.5 * dt:.0f})")
    go_park()

# ------------------------------------------------------------------- admission
if args.only in (None, "admission"):
    print("admission (finding 5): no motion, every positive jog is at its travel limit")
    pos = positions(dev)
    for k in range(4):
        write(dev, getattr(sd, f"Motor{k}MaxPosition"), pos[k])
    time.sleep(0.05)
    with lock:
        stopped.clear()
    write(dev, getattr(sd, f"{M}StepRelative"), 16000)
    time.sleep(0.2)
    write(dev, getattr(sd, f"{M}StepRelative"), 0)
    guard = positions(dev) == pos
    record("guard: a jog at the limit makes no pulse", guard, f"positions {positions(dev)} vs {pos}")
    if guard:
        arr = sd.StepRelativePayload
        for us, want_refused in ((20, True), (50, False)):
            with lock:
                stopped.clear()
            r = refused(sd.StepRelative, arr(motor0=us, motor1=us, motor2=us, motor3=us))
            time.sleep(0.2)
            write(dev, sd.StepRelative, arr(motor0=0, motor1=0, motor2=0, motor3=0))
            with lock:
                n = len(stopped)
            record(f"StepRelative [{us}]*4", r == want_refused and positions(dev) == pos,
                   f"{'refused' if r else 'ACCEPTED'} (want {'refused' if want_refused else 'admitted'}), "
                   f"MotorStopped events {n}, positions {positions(dev)}")
    print("  travel limits changed: re-home with 11_home_rig.py")

# ------------------------------------------------------------------- followon
if args.only in (None, "followon"):
    print("followon (finding 10)")
    if args.only is None:
        print("  skipped after the admission check: re-home, then --only followon")
    else:
        mv = getattr(sd, f"{M}MoveRelative")
        go_park()
        # duration of one +200 move, from the time the frame is sent to the last change seen
        t0 = time.perf_counter()
        dev._transport.write(frame(mv, S32, 200))
        last, t_last, p_prev = None, None, position(dev, m)
        while time.perf_counter() - t0 < 1.0:
            pnow = position(dev, m)
            if pnow != p_prev:
                t_last, p_prev = time.perf_counter(), pnow
        T = (t_last - t0) if t_last else 0.08
        print(f"  a +200 move takes about {T * 1000:.0f} ms (host view); sweeping the follow-on over it +-12 ms")
        lost, invalid, hits = 0, 0, []
        for k in range(args.trials):
            go_park()
            d = T - 0.012 + 0.024 * k / max(1, args.trials - 1)
            with lock:
                acked.clear()
            t0 = time.perf_counter()
            dev._transport.write(frame(mv, S32, 200))
            while time.perf_counter() - t0 < d:
                pass
            dev._transport.write(frame(mv, S32, 200))
            time.sleep(0.25)
            wait_stopped(dev, m)
            with lock:
                n_ack = sum(1 for a, e in acked if a == mv.address and not e)
            moved = position(dev, m) - park
            if n_ack < 2:
                invalid += 1                      # a frame was dropped by the core: says nothing
            elif moved != 400:
                lost += 1
                hits.append((round(d * 1000, 2), moved))
        valid = args.trials - invalid
        record("follow-on moves made", lost == 0,
               f"{lost} of {valid} acknowledged follow-ons lost {hits[:8]}; {invalid} trials with a dropped frame")
        go_park()

# ------------------------------------------------------------------- homing
if args.only == "homing":
    j = (m + 1) % 4
    print(f"homing (PR 1 review): motor {m} homes, motor {j} jogs at 1000 us")
    arr = sd.StepRelativePayload
    if not int(read(dev, sd.HomingState).homed) & (1 << j):
        sys.exit(f"motor {j} is not homed: run 11_home_rig.py first")
    pj = position(dev, j)
    for label, values, want_ok in (("[jog on the homing motor, jog]", {m: 1000, j: 1000}, False),
                                   ("[0 on the homing motor, jog]", {m: 0, j: 1000}, True)):
        go_park()                                     # about 1 s of homing from here
        write(dev, sd.HomeMotors, 1 << m)
        time.sleep(0.1)
        homing = bool(int(read(dev, sd.HomingState).homing) & (1 << m))
        p0 = position(dev, j)
        r = refused(sd.StepRelative, arr(**{f"motor{k}": values.get(k, 0) for k in range(4)}))
        time.sleep(0.3)
        moved = position(dev, j) - p0
        write(dev, getattr(sd, f"Motor{j}StepRelative"), 0)
        wait_stopped(dev, j)
        t0 = time.time()
        while time.time() - t0 < 10 and int(read(dev, sd.HomingState).homing) & (1 << m):
            time.sleep(0.05)
        homed = bool(int(read(dev, sd.HomingState).homed) & (1 << m))
        consistent = (moved == 0) if r else (moved > 0)
        record(label, homing and homed and consistent and (not r) == want_ok,
               f"{'refused' if r else 'accepted'} (want {'accepted' if want_ok else 'refused'}), motor {j} moved {moved}, "
               f"motor {m} homing at the write {homing}, homed after {homed}")
        write(dev, getattr(sd, f"Motor{j}MoveAbsolute"), pj)
        wait_stopped(dev, j)
    go_park()

print(f"{len(bad)} failed: {bad}" if bad else "all passed")
dev.close()

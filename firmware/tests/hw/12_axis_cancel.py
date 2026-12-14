# /// script
# requires-python = ">=3.10"
# dependencies = ["harp>=0.5", "pyserial"]
# ///
"""Step 12: a stop must cancel motion queued before it (audit d0025ed, finding 3).

Each check sends its writes 1.5 ms apart, so they reach the device within a few
milliseconds (harp-python waits for every reply otherwise), then reports whether
the axis moved after the stop:

  reversal   MoveRelative +4000, then (100 ms later) MoveRelative -8000 + StopMotors.
             The part of the reversal that cannot cut the running move stays queued.
  held-rel   StepInterval change (the profile is staged, the motor held ~5 ms)
             + MoveRelative +800 + StopMotors.
  held-abs   the same with MoveAbsolute (+800 from here).
  disable    StepInterval change + MoveRelative +800 + DisableDriver: AccumulatedSteps
             must not count pulses into the disabled driver. Forgets homing: run last
             and re-home afterwards (11_home_rig.py).

LEAK = queued motion ran after the stop (firmware without axis_cancel); clean = it did not.
Home first (uv run 11_home_rig.py --port <port>); the checks run on one motor between
--park-mm and about 6 mm below it, inside the rig's travel limits.

    uv run 12_axis_cancel.py --port COM20 --motor 0
    uv run 12_axis_cancel.py --port COM20 --motor 0 --disable    # also the DisableDriver check
"""
import argparse
import struct
import sys
import threading
import time

from harp.protocol import MessageType

from stepper import add_port_arg, enable, open_stepper, position, read, sd, wait_stopped, write

WRITE = 2
PT = {"U8": (0x01, "<B"), "U16": (0x02, "<H"), "S32": (0x84, "<i")}


def frame(reg, kind: str, value: int) -> bytes:
    """A Harp write frame (no timestamp, port 255)."""
    pt, fmt = PT[kind]
    body = bytes([reg.address, 255, pt]) + struct.pack(fmt, value)
    msg = bytes([WRITE, len(body) + 1]) + body
    return msg + bytes([sum(msg) & 0xFF])


p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
add_port_arg(p)
p.add_argument("--motor", type=int, default=0)
p.add_argument("--park-mm", type=float, default=15.0, help="start position of each check")
p.add_argument("--mm-per-pulse", type=float, default=1 / 800, help="M0/M3 on the rig: 2 mm lead, 1/8 step")
p.add_argument("--trials", type=int, default=3)
p.add_argument("--disable", action="store_true", help="also run the DisableDriver check (forgets homing)")
args = p.parse_args()

m = args.motor
M = f"Motor{m}"
dev = open_stepper(args.port)
homed = int(read(dev, sd.HomingState).homed)
if not homed & (1 << m):
    sys.exit(f"motor {m} is not homed: run 11_home_rig.py first")

interval = int(read(dev, getattr(sd, f"{M}StepInterval")))
other_interval = interval + 5 if interval + 5 <= 16000 else interval - 5
park = round(args.park_mm / args.mm_per_pulse)

stops = []          # (time, mask) of MotorStopped events for this motor
errors = []         # write replies with the error flag set
acked = []          # addresses of write replies since the last burst
lock = threading.Lock()


def on_msg(msg):
    if msg.message_type == MessageType.Event and msg.address == sd.MotorStopped.address:
        if bytes(msg.payload_bytes)[0] & (1 << (4 + m)):
            with lock:
                stops.append(time.time())
    elif msg.message_type == MessageType.Write:
        with lock:
            acked.append(msg.address)
            if msg.has_error:
                errors.append(msg.address)


dev.subscribe_all(on_msg, message_types=(MessageType.Event, MessageType.Write))


def go_park():
    write(dev, getattr(sd, f"{M}MoveAbsolute"), park)
    wait_stopped(dev, m)
    time.sleep(0.1)
    with lock:
        stops.clear(); errors.clear()


def burst(*frames, gap_s=0.0015):
    """Send frames close together. Not in one serial write: the core keeps only the
    first of several frames that arrive back to back (measured on the rig: a second
    frame is always lost with no gap, sometimes with 0.5 ms; a third frame 1.5 ms after
    the second is sometimes lost too). Returns the addresses sent, for all_acked()."""
    with lock:
        acked.clear()
    for k, f in enumerate(frames):
        if k:
            t = time.perf_counter()
            while time.perf_counter() - t < gap_s:
                pass
        dev._transport.write(f)
    return [f[2] for f in frames]


def all_acked(addresses, wait_s=0.05):
    """True once the device has replied to every frame of the burst. A frame without a
    reply was dropped by the core, so the trial says nothing about the firmware."""
    t0 = time.time()
    while time.time() - t0 < wait_s:
        with lock:
            if all(a in acked for a in addresses):
                return True
        time.sleep(0.005)
    return False


def settle_and_judge(name, p_at_stop, expect_desc):
    wait_stopped(dev, m, timeout_s=10)
    time.sleep(0.3)
    p_end = position(dev, m)
    moved = p_end - p_at_stop
    with lock:
        n_stops, errs = len(stops), list(errors)
    verdict = "LEAK " if abs(moved) > 20 else "clean"
    print(f"  {name:9s} {verdict} moved {moved:+6d} pulses after the stop ({expect_desc}); "
          f"MotorStopped x{n_stops}; error replies {errs or 'none'}")
    return verdict.strip()


results = {}
for t in range(args.trials):
    print(f"trial {t + 1}")

    # reversal remainder
    for attempt in range(5):
        go_park()
        write(dev, getattr(sd, f"{M}MoveRelative"), 4000)
        time.sleep(0.1)
        sent = burst(frame(getattr(sd, f"{M}MoveRelative"), "S32", -8000), frame(sd.StopMotors, "U8", 1 << m))
        time.sleep(0.03)                   # the stop lands at the next pulse
        p_stop = position(dev, m)
        if all_acked(sent):
            results.setdefault("reversal", []).append(
                settle_and_judge("reversal", p_stop, "the queued reversal would be about -4800"))
            break
        wait_stopped(dev, m, timeout_s=10)
        print("  reversal  (a frame got no reply: dropped by the core, retrying)")

    # held motor, relative and absolute
    for name, mv in (("held-rel", frame(getattr(sd, f"{M}MoveRelative"), "S32", 800)),
                     ("held-abs", frame(getattr(sd, f"{M}MoveAbsolute"), "S32", park + 800))):
        for attempt in range(5):
            go_park()
            p0 = position(dev, m)
            sent = burst(frame(getattr(sd, f"{M}StepInterval"), "U16", other_interval), mv,
                         frame(sd.StopMotors, "U8", 1 << m))
            ok = all_acked(sent)
            if ok:
                results.setdefault(name, []).append(settle_and_judge(name, p0, "a leak moves +800"))
            else:
                wait_stopped(dev, m, timeout_s=10)
                print(f"  {name:9s} (a frame got no reply: dropped by the core, retrying)")
            write(dev, getattr(sd, f"{M}StepInterval"), interval)
            if ok:
                break

    # a stop must not get in the way of the next command
    go_park()
    write(dev, sd.StopMotors, 1 << m)
    write(dev, getattr(sd, f"{M}MoveRelative"), -800)
    wait_stopped(dev, m)
    ok = abs(position(dev, m) - (park - 800)) <= 1
    print(f"  {'after':9s} {'ok   ' if ok else 'FAIL '} MoveRelative -800 after StopMotors ends at {position(dev, m)} "
          f"(expected {park - 800})")
    results.setdefault("after", []).append("ok" if ok else "FAIL")

if args.disable:
    print("disable check (homing is lost; re-home afterwards)")
    for attempt in range(5):
        go_park()
        p0 = position(dev, m)
        sent = burst(frame(getattr(sd, f"{M}StepInterval"), "U16", other_interval),
                     frame(getattr(sd, f"{M}MoveRelative"), "S32", 800), frame(sd.DisableDriver, "U8", 1 << m))
        ok = all_acked(sent)
        time.sleep(1.0)
        moved = position(dev, m) - p0
        if ok:
            break
        print("  disable   (a frame got no reply: dropped by the core, retrying)")
        write(dev, getattr(sd, f"{M}StepInterval"), interval)
        enable(dev, 1 << m)
    print(f"  {'disable':9s} {'LEAK ' if abs(moved) > 20 else 'clean'} AccumulatedSteps changed by {moved:+d} "
          f"with the driver disabled (a leak counts +800 pulses that never moved the motor)")
    results["disable"] = ["LEAK" if abs(moved) > 20 else "clean"]
    write(dev, getattr(sd, f"{M}StepInterval"), interval)
    enable(dev, 1 << m)
else:
    go_park()

print("summary:", {k: f"{v.count('LEAK') + v.count('FAIL')}/{len(v)} bad" for k, v in results.items()})
print("positions", [int(x) for x in read(dev, sd.AccumulatedSteps).payload_array])
dev.close()

# /// script
# requires-python = ">=3.10"
# dependencies = ["harp>=0.5", "pyserial"]
# ///
"""Step 15: slot margins on the paths the audit fixes changed. Needs a -DMOTION_PROFILE_1MS
build (see 10_planner_timing.py) and a rig homed with 11_home_rig.py (all four axes; the
script centres them and bursts in both directions). Phases, each followed by the worst
1 ms callback, the worst slot and the smallest margin to a slot deadline:
  array     four-axis StepRelative arrays, 40 ms bursts, StopMotors 0xF, alternating sign
  reversal  four-axis jogs reversed by an array write (stop, then relaunch in one tick)
  trip      four-axis jogs, then an InterlockEnabled write that trips the interlock, then restore
  queue     four MoveRelative + four queued MoveRelative, then StopMotors 0xF
  current   MaximumRunCurrent rewritten (same value) while four axes move: a float divide
            and a bit-banged I2C transfer (~75 us of busy-waiting) in the write slot
A slot overrun halts the device (fast-blinking state LED, drivers off): power-cycle it.
Before db541c1 the reversal at 29 us did exactly that.

    uv run 15_slot_margins.py --port <port> [--fast-us 29] [--reps 40] [--reversal-us 100,60,45]
The command-slot column (Reserved16, profiling builds from 2026-12-11 on) is the longest
slot in which the 1 ms callback did not run: the core parsed a command there.
"""
import sys, time, argparse
from typing import ClassVar
from harp.device.client import DeviceError
from harp.device.core import RegisterU16, RegisterU8
from harp.protocol import RegisterS16
from stepper import add_port_arg, open_stepper, positions, read, sd, write, wait_stopped

def reg(addr, signed=False):
    base = RegisterS16 if signed else RegisterU16
    return type(f"R{addr}", (base,), {"address": addr, "__annotations__": {"address": ClassVar[int]}})
T1MS, SLOT, TICKS, LAT, MARGIN, MARGIN_OVF = (reg(a) for a in (121, 122, 123, 124, 125, 126))
CMD = type("R129", (RegisterU8,), {"address": 129, "__annotations__": {"address": ClassVar[int]}})
LATE, OVF = reg(127, True), reg(128, True)

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
add_port_arg(p)
p.add_argument("--fast-us", type=int, default=29)
p.add_argument("--slow-us", type=int, default=100)
p.add_argument("--reps", type=int, default=40)
p.add_argument("--reversal-us", default=None,
               help="comma-separated jog intervals for the reversal phase (default: slow,fast); '' skips it")
a = p.parse_args()
dev = open_stepper(a.port)
rd = lambda r: int(dev.read(r).payload)
ticks = rd(TICKS)
if not ticks:
    sys.exit("not a -DMOTION_PROFILE_1MS build")
US = 500.0 / ticks
worst = {"margin": None, "late": 0}

def sample(name):
    t1, sl, lat = rd(T1MS), rd(SLOT), rd(LAT)
    m, mo = rd(MARGIN), rd(MARGIN_OVF)
    late, ovf = rd(LATE), rd(OVF)
    try:
        cmd = f"{rd(CMD) * 4} us"     # builds from before the command-slot counter reply 0
    except DeviceError:
        cmd = "-"
    f = lambda v: "-" if v == 0xFFFF else f"{v * US:.1f} us"
    ms = [v for v in (m, mo) if v != 0xFFFF]
    if ms:
        mm = min(ms) * US
        worst["margin"] = mm if worst["margin"] is None else min(worst["margin"], mm)
    worst["late"] += late
    print(f"{name:28s} callback max {t1 * US:6.1f} us, slot max {sl * US:6.1f} us (command slots {cmd}), latency max {lat * US:5.1f} us"
          f" | margin compare {f(m)}, 1 s {f(mo)} ({ovf} 1 s slots), late {late}", flush=True)

J = lambda v: sd.StepRelativePayload(motor0=v, motor1=v, motor2=v, motor3=v)
def rawwrite(r, v):
    try:
        write(dev, r, v); return True
    except DeviceError:
        return False

sample("since boot (homing)")
time.sleep(1.2); sample("idle")

# centre every axis so bursts in both directions stay inside the limits
centre = [12000, 6000, 6000, 12000]
for m in range(4):
    write(dev, getattr(sd, f"Motor{m}MoveAbsolute"), centre[m])
for m in range(4):
    wait_stopped(dev, m)
sample("centring moves")

for us in (a.slow_us, a.fast_us):
    refused = 0
    for k in range(a.reps):
        s = 1 if k % 2 == 0 else -1
        if not rawwrite(sd.StepRelative, J(s * us)):
            refused += 1
        time.sleep(0.04)
        write(dev, sd.StopMotors, 0xF)
        time.sleep(0.03)
    print(f"  array @{us} us: {refused}/{a.reps} refused")
    sample(f"array @{us} us")
for m in range(4):
    write(dev, getattr(sd, f"Motor{m}MoveAbsolute"), centre[m])
for m in range(4):
    wait_stopped(dev, m)

reversal = (a.slow_us, a.fast_us) if a.reversal_us is None else tuple(int(v) for v in a.reversal_us.split(",") if v.strip())
for us in reversal:
    refused = 0
    for k in range(a.reps // 2):
        if not rawwrite(sd.StepRelative, J(us)):
            refused += 1
        time.sleep(0.03)
        if not rawwrite(sd.StepRelative, J(-us)):    # reverse: stop, then relaunch
            refused += 1
        time.sleep(0.03)
        write(dev, sd.StopMotors, 0xF)
        time.sleep(0.03)
    print(f"  reversal @{us} us: {refused}/{a.reps} writes refused")
    sample(f"reversal @{us} us")
for m in range(4):
    write(dev, getattr(sd, f"Motor{m}MoveAbsolute"), centre[m])
for m in range(4):
    wait_stopped(dev, m)

refused = 0
for k in range(a.reps // 2):
    s = 1 if k % 2 == 0 else -1
    if not rawwrite(sd.StepRelative, J(s * a.fast_us)):
        refused += 1
    time.sleep(0.03)
    write(dev, sd.InterlockEnabled, 0)      # connector open, setting Closed: trips
    time.sleep(0.05)
    write(dev, sd.InterlockEnabled, 1)
    time.sleep(0.35)                        # 250 ms debounce, then the drivers come back
print(f"  trip: {refused}/{a.reps // 2} jogs refused")
sample("interlock trips while jogging")
for m in range(4):
    write(dev, getattr(sd, f"Motor{m}MoveAbsolute"), centre[m])
for m in range(4):
    wait_stopped(dev, m)

for k in range(a.reps):
    s = 1 if k % 2 == 0 else -1
    for m in range(4):
        write(dev, getattr(sd, f"Motor{m}MoveRelative"), s * 1600)
    for m in range(4):
        rawwrite(getattr(sd, f"Motor{m}MoveRelative"), s * 800)   # queued behind the first
    time.sleep(0.02)
    write(dev, sd.StopMotors, 0xF)
    time.sleep(0.03)
sample("StopMotors with queued moves")
for m in range(4):
    write(dev, getattr(sd, f"Motor{m}MoveAbsolute"), centre[m])
for m in range(4):
    wait_stopped(dev, m)
cur = [float(read(dev, getattr(sd, f"Motor{m}MaximumRunCurrent"))) for m in range(4)]
for k in range(a.reps // 4):
    s = 1 if k % 2 == 0 else -1
    for m in range(4):
        write(dev, getattr(sd, f"Motor{m}MoveRelative"), s * 4000)
    for _ in range(3):
        for m in range(4):
            write(dev, getattr(sd, f"Motor{m}MaximumRunCurrent"), cur[m])
    for m in range(4):
        wait_stopped(dev, m)
sample("current writes while moving")
for m in range(4):
    write(dev, getattr(sd, f"Motor{m}MoveAbsolute"), centre[m])
for m in range(4):
    wait_stopped(dev, m)
sample("recentre")
print(f"WORST margin {worst['margin']:.1f} us, late {worst['late']}, positions {positions(dev)}, "
      f"MotorRaisedError {int(read(dev, sd.MotorRaisedError))}")
dev.close()

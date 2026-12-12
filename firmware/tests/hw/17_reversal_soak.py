# /// script
# requires-python = ">=3.10"
# dependencies = ["harp>=0.5", "pyserial"]
# ///
"""Step 17: soak the four-jog reversal that hung the release build of f7a5936 (issue 1;
WATCHDOG_PLAN.md step 6). Each set: StepRelative +us on all four axes, 30 ms, StepRelative
-us (stop, then relaunch in one tick), 30 ms, StopMotors 0xF, 30 ms. The axes are centred
first and every 20 sets. Every reply is checked; on a missed reply the run stops, waits for
the board and prints ResetStatus (cause, fault count, stage and register before the reset).
Each speed in --us runs --sets sets; the run stops at the first failure.

Needs the rig homed (11_home_rig.py, all four axes). With the watchdog, a wedge resets the
board within ~10 ms and the motors stop; someone stays at the rig all the same.

    uv run 17_reversal_soak.py --port COM20 --us 60,45,29 --sets 200
    uv run 17_reversal_soak.py --port COM20 --motors 0,1,2     # leave motor 3 (vertical) still

Motor 3 on the rig is a vertical stage: jogs start at full speed with no ramp, and above
~20 mm/s (62 us) it loses steps under gravity and drifts down. The firmware counts pulses, not
travel, so a drifted axis reaches its end while its position still reads mid-travel.
"""
from __future__ import annotations

import argparse
import importlib
import sys
import time

from harp.device.client import DeviceError

from stepper import add_port_arg, open_stepper, positions, sd, wait_stopped, write

wd = importlib.import_module("16_watchdog")
CENTRE = [12000, 6000, 6000, 12000]

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
add_port_arg(p)
p.add_argument("--us", default="60,45,29", help="comma-separated jog intervals, run in order")
p.add_argument("--sets", type=int, default=200)
p.add_argument("--motors", default="0,1,2,3", help="axes to jog; the others stay still")
a = p.parse_args()
dev = open_stepper(a.port)
dev.REPLY_TIMEOUT = 0.5
start = wd.status(dev)
wd.show(start, "start: ")
MOTORS = [int(m) for m in a.motors.split(",")]
MASK = sum(1 << m for m in MOTORS)
homed = int(dev.read(sd.HomingState).payload.homed)
if homed & MASK != MASK:
    sys.exit(f"homed {homed:#x}: home the axes in --motors first (11_home_rig.py)")
J = lambda v: sd.StepRelativePayload(**{f"motor{m}": (v if m in MOTORS else 0) for m in range(4)})


def centre() -> None:
    for m in MOTORS:
        write(dev, getattr(sd, f"Motor{m}MoveAbsolute"), CENTRE[m])
        time.sleep(0.002)
    for m in MOTORS:
        wait_stopped(dev, m)


def lost(what: str, us: int, k: int) -> None:
    global dev
    print(f"\nNO REPLY at {us} us, set {k}: {what}")
    try:
        dev.close()
    except Exception:  # noqa: BLE001
        pass
    dev, dt = wd.connect(a.port, timeout_s=20.0)
    print(f"board answered {dt:.1f} s later")
    wd.show(wd.status(dev), "after: ")
    sys.exit(1)


centre()
refused = 0
for us in [int(v) for v in a.us.split(",") if v.strip()]:
    t0 = time.time()
    for k in range(1, a.sets + 1):
        for name, step in (("jog", lambda: write(dev, sd.StepRelative, J(us))),
                           ("reverse", lambda: write(dev, sd.StepRelative, J(-us))),
                           ("stop", lambda: write(dev, sd.StopMotors, MASK))):
            try:
                step()
            except DeviceError:
                refused += 1           # an error reply: the board is alive
            except Exception as e:  # noqa: BLE001 - a timeout: the board may have reset
                lost(f"{name}: {e}", us, k)
            time.sleep(0.03)
        if k % 20 == 0:
            try:
                centre()
                s = wd.status(dev)
            except Exception as e:  # noqa: BLE001
                lost(f"centre/status: {e}", us, k)
            if s["count"] != start["count"]:
                wd.show(s, "FAULT COUNT CHANGED: ")
                sys.exit(1)
            print(f"\r{us} us: {k}/{a.sets} sets, {refused} writes refused", end="", flush=True)
    print(f"\n{us} us: {a.sets} sets in {time.time() - t0:.0f} s, fault count {start['count']} unchanged")
centre()
print("positions", positions(dev))

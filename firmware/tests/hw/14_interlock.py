# /// script
# requires-python = ">=3.10"
# dependencies = ["harp>=0.5", "pyserial"]
# ///
"""Step 14: interlock checks (audit d0025ed finding 1). Home first (11_home_rig.py), motor 0
parked mid-travel and enabled, InterlockEnabled = 1 (enabled while the connector is open).

Whether a driver is energized is read through Motor0MoveRelative: its handler refuses a
move when the DRIVE_ENABLE pin is off, so an accepted 1 mm move (then undone) proves the
pin is on. The stage visibly moves too.

  --step polarity   plug OUT. Write InterlockEnabled = 0, so the open connector no longer
                    permits the drivers. Correct firmware disables them; the finding says
                    they stay on.
  --step tripped    after the plug was inserted (mode 1: closed = not permitted). The
                    drivers must be off: the normal trip path.
  --step hold       plug IN. Keeps the firmware in its 250 ms re-enable window (InterlockEnabled
                    toggled every 100 ms, so the debounce counter never completes) and sends
                    EnableDriver while permitted. Pull the plug while it runs: correct firmware
                    shuts down on that edge; the finding says the edge is ignored because the
                    counter is non-zero. Ends when EnableDriver is refused (plug out), then checks.
  --step restore    drivers off, InterlockEnabled = 1. Re-home afterwards.
"""
import argparse
import sys
import time

from harp.device.client import DeviceError

from stepper import add_port_arg, open_stepper, position, read, sd, wait_stopped, write

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
add_port_arg(p)
p.add_argument("--step", required=True, choices=["polarity", "tripped", "hold", "restore"])
p.add_argument("--seconds", type=float, default=120.0, help="hold: give up after this long")
args = p.parse_args()

dev = open_stepper(args.port)


def ok(reg, value) -> bool:
    try:
        write(dev, reg, value)
        return True
    except DeviceError:
        return False


def state() -> str:
    v = read(dev, sd.DeviceState)
    try:
        return {0: "Disabled", 1: "Enabled"}.get(int(v), str(v))
    except (TypeError, ValueError):
        return str(v)


def m0_energized() -> bool:
    """Accepted 1 mm move = DRIVE_ENABLE_M0 is on. Undone straight away."""
    p0 = position(dev, 0)
    if not ok(sd.Motor0MoveRelative, 800):
        return False
    wait_stopped(dev, 0)
    write(dev, sd.Motor0MoveRelative, -800)
    wait_stopped(dev, 0)
    print(f"    (moved +800 and back: {p0} -> {position(dev, 0)})")
    return True


if args.step == "polarity":
    if int(read(dev, sd.InterlockEnabled)) != 1:
        sys.exit("expected InterlockEnabled = 1 with the plug out")
    print(f"before: DeviceState {state()}, M0 energized {m0_energized()}")
    write(dev, sd.InterlockEnabled, 0)          # open connector now means "not permitted"
    time.sleep(0.3)
    en = ok(sd.EnableDriver, 1)
    on = m0_energized()
    print(f"after InterlockEnabled = 0: DeviceState {state()}, EnableDriver {'accepted' if en else 'refused'}, "
          f"M0 energized {on}")
    print("  FINDING 1 (polarity route) REPRODUCED: driver on while the interlock forbids it" if on else
          "  ok: drivers disabled by the polarity write")
    write(dev, sd.InterlockEnabled, 1)
    time.sleep(0.3)
    print(f"restored InterlockEnabled = 1: DeviceState {state()}, M0 energized {m0_energized()}")

elif args.step == "tripped":
    en = ok(sd.EnableDriver, 1)
    on = m0_energized()
    print(f"plug in, InterlockEnabled {int(read(dev, sd.InterlockEnabled))}: DeviceState {state()}, "
          f"EnableDriver {'accepted' if en else 'refused'}, M0 energized {on}")
    print("  ok: the trip disabled the drivers" if not on and not en else "  FAIL: the trip did not disable M0")

elif args.step == "hold":
    t0 = time.time()
    enabled_once = False
    n = 0
    while time.time() - t0 < args.seconds:
        write(dev, sd.InterlockEnabled, 1)      # plug in: not permitted -> the 1 ms callback resets the counter to 1
        time.sleep(0.01)
        write(dev, sd.InterlockEnabled, 0)      # plug in: permitted -> counting, at most ~10 counts before the next reset
        if ok(sd.EnableDriver, 1):
            enabled_once = True
            n += 1
        elif enabled_once:
            break                               # refused while "closed" is required: the plug is out
        time.sleep(0.08)
    else:
        print("timed out without seeing the plug pulled")
    # leave InterlockEnabled = 0: with the plug out the drivers are not permitted
    time.sleep(0.3)
    on = m0_energized()
    print(f"plug out, InterlockEnabled 0 (not permitted), {n} enables during the hold: DeviceState {state()}, "
          f"M0 energized {on}")
    print("  FINDING 1 (recovery-window route) REPRODUCED: the trip edge was ignored and M0 stayed on" if on else
          "  ok: the edge disabled the drivers")

elif args.step == "restore":
    write(dev, sd.DisableDriver, 0x0F)
    write(dev, sd.InterlockEnabled, 1)
    time.sleep(0.3)
    print(f"drivers off, InterlockEnabled 1, DeviceState {state()}; re-home with 11_home_rig.py")

dev.close()

# /// script
# requires-python = ">=3.10"
# dependencies = ["harp>=0.5", "pyserial"]
# ///
"""Tighten MaxPosition while a motor moves (PR 1 review: the planner's limit trim
could wrap the pulse count if a pulse landed inside it). Home first (11_home_rig.py).

Each trial parks the motor, starts a long positive move at the speed 11_home_rig.py
left (10 mm/s), and after --after-s writes MaxPosition ahead of the motor:

  ahead    --ahead-mm in front: the motor must decelerate and stop exactly on the limit.
  behind   one pulse in front of the last position read. The read and the write take a
           few ms, so the limit lands behind the moving motor: it must stop at once (no
           ramp), within the pulses of that latency (--behind-ms at 10 mm/s), the board must keep
           answering and the fault count stay 0.

    uv run 21_limit_while_moving.py --port COM20 --motor 1
"""
import argparse
import sys
import time

from stepper import add_port_arg, open_stepper, position, read, sd, wait_stopped, write

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
add_port_arg(p)
p.add_argument("--motor", type=int, default=1)
p.add_argument("--mm-per-pulse", type=float, default=None, help="default: 1/800 for motors 0 and 3, 1/400 for 1 and 2")
p.add_argument("--park-mm", type=float, default=3.0)
p.add_argument("--far-mm", type=float, default=27.0)
p.add_argument("--after-s", type=float, default=0.5)
p.add_argument("--ahead-mm", type=float, default=2.0)
p.add_argument("--trials", type=int, default=5)
p.add_argument("--behind-ms", type=float, default=8.0, help="host latency allowed past a limit that lands behind the motor, at 10 mm/s")
args = p.parse_args()

m = args.motor
mmpp = args.mm_per_pulse or (1 / 800 if m in (0, 3) else 1 / 400)
behind_slack = round(args.behind_ms * 0.010 / mmpp)   # pulses at 10 mm/s
M = f"Motor{m}"
dev = open_stepper(args.port)
if not int(read(dev, sd.HomingState).homed) & (1 << m):
    sys.exit(f"motor {m} is not homed: run 11_home_rig.py first")
max_reg = getattr(sd, f"{M}MaxPosition")
move_abs = getattr(sd, f"{M}MoveAbsolute")
orig_max = int(read(dev, max_reg))
park, far = round(args.park_mm / mmpp), round(args.far_mm / mmpp)
if far >= orig_max:
    sys.exit(f"--far-mm is beyond the current MaxPosition ({orig_max})")


def fault_count() -> int:
    return int(dev.read(sd.ResetStatus).payload.fault_count)


bad = []
try:
    count0 = fault_count()
    for mode in ("ahead", "behind"):
        for k in range(args.trials):
            write(dev, move_abs, park)
            wait_stopped(dev, m)
            write(dev, move_abs, far)
            time.sleep(args.after_s)
            here = position(dev, m)
            limit = here + (round(args.ahead_mm / mmpp) if mode == "ahead" else 1)
            write(dev, max_reg, limit)
            wait_stopped(dev, m)
            end = position(dev, m)
            over = end - limit
            ok = over == 0 if mode == "ahead" else 0 <= over <= behind_slack
            print(f"  {'ok  ' if ok else 'FAIL'} {mode} {k + 1}: limit {limit} (written at {here}), stopped at {end}, past the limit {over}")
            if not ok:
                bad.append(f"{mode} {k + 1}")
            write(dev, max_reg, orig_max)
    count1 = fault_count()
    print(f"  {'ok  ' if count1 == count0 else 'FAIL'} fault count {count0} -> {count1}")
    if count1 != count0:
        bad.append("fault count")
finally:
    write(dev, max_reg, orig_max)
    write(dev, move_abs, park)
    wait_stopped(dev, m)
    dev.close()

print(f"{len(bad)} failed: {bad}" if bad else "all passed")

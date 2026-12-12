# /// script
# requires-python = ">=3.10"
# dependencies = ["harp>=0.5", "pyserial"]
# ///
"""Step 18: the highest acceleration an axis follows without losing steps. For each
acceleration (mm/s^2, lowest first) and each trial: home the motor (11_home_rig.py, parks
at --park-mm), move --distance-mm out and back at --speed-mm-s with that acceleration, then
approach the endstop at the homing final-approach speed with the input stop armed. The
distance travelled should equal the parked position; the difference is steps lost. Positive:
the stage ended further out than its count (steps lost on the way back); negative: nearer
the endstop (steps lost on the way out). Stops at the first acceleration that loses more
than --tolerance pulses. --current defaults to 0.5 A, the rig motors' rating.

    uv run 18_accel_test.py --port COM20 --motor 0
    uv run 18_accel_test.py --port COM20 --motor 1 --accels 250,500,1000

Rig: lead 2 / 4 / 4 / 2 mm on motors 0-3, 1/8 microstepping, endstops active high.
"""
from __future__ import annotations

import argparse
import subprocess
import sys
import time
from pathlib import Path

from stepper import add_port_arg, configure_motor, open_stepper, positions, read, sd, wait_stopped, write

LEAD_MM = [2.0, 4.0, 4.0, 2.0]
MICROSTEPS = {0: 8, 1: 16, 2: 32, 3: 64}

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
add_port_arg(p)
p.add_argument("--motor", type=int, required=True)
p.add_argument("--accels", default="250,500,1000,2000,4000,8000", help="mm/s^2, tried in order")
p.add_argument("--speed-mm-s", type=float, default=100.0)
p.add_argument("--distance-mm", type=float, default=15.0)
p.add_argument("--park-mm", type=float, default=3.0)
p.add_argument("--approach-mm-s", type=float, default=2.5, help="endstop approach (the homing final approach)")
p.add_argument("--current", type=float, default=0.5)
p.add_argument("--trials", type=int, default=2)
p.add_argument("--tolerance", type=int, default=4, help="pulses")
a = p.parse_args()
m = a.motor
M = f"Motor{m}"
here = Path(__file__).resolve().parent


def home() -> None:
    r = subprocess.run(["uv", "run", str(here / "11_home_rig.py"), "--port", a.port, "--motors", str(m),
                        "--current", str(a.current), "--start-mm", str(a.park_mm)],
                       capture_output=True, text=True, cwd=here)
    if r.returncode != 0 or "travel limits set" not in r.stdout:
        sys.exit(f"homing failed:\n{r.stdout}{r.stderr}")


def pos(dev) -> int:
    return positions(dev)[m]


results = []
for acc_mm in [float(v) for v in a.accels.split(",")]:
    for trial in range(1, a.trials + 1):
        home()
        dev = open_stepper(a.port)
        micro = MICROSTEPS.get(int(read(dev, getattr(sd, f"{M}MicrostepResolution"))), 8)
        mm = LEAD_MM[m] / (200 * micro)                       # mm per pulse
        top_us = max(10, round(mm / a.speed_mm_s * 1e6))
        acc = round(acc_mm / mm)                               # pulses/s^2
        dist = round(a.distance_mm / mm)
        configure_motor(dev, m, step_interval_us=top_us, start_interval_us=2000, accel_steps_s2=acc,
                        current_a=a.current)
        start = pos(dev)
        t0 = time.time()
        write(dev, getattr(sd, f"{M}MoveRelative"), dist)
        wait_stopped(dev, m)
        write(dev, getattr(sd, f"{M}MoveRelative"), -dist)
        wait_stopped(dev, m)
        t_move = time.time() - t0
        parked = pos(dev)
        if parked != start:
            print(f"  position {parked} after the round trip, expected {start}")

        # approach the endstop: constant speed, input stop armed, limits off
        app_us = round(mm / a.approach_mm_s * 1e6)
        write(dev, getattr(sd, f"{M}StepInterval"), app_us); time.sleep(0.002)
        write(dev, getattr(sd, f"{M}MaximumStepInterval"), app_us); time.sleep(0.002)
        write(dev, getattr(sd, f"{M}MinPosition"), 0); time.sleep(0.002)
        write(dev, getattr(sd, f"{M}MaxPosition"), 0); time.sleep(0.002)
        write(dev, sd.EnableDigitalInputs, 1 << m); time.sleep(0.002)
        write(dev, getattr(sd, f"Input{m}OpMode"), 0x20 + m); time.sleep(0.002)   # stop when the line goes high
        budget = parked + round(2.0 / mm)                       # 2 mm past the expected edge at most
        write(dev, getattr(sd, f"{M}MoveRelative"), -budget)
        wait_stopped(dev, m, timeout_s=budget * app_us * 1e-6 + 5)
        write(dev, getattr(sd, f"Input{m}OpMode"), 0); time.sleep(0.002)
        travelled = parked - pos(dev)
        dev.close()
        if travelled >= budget:
            sys.exit(f"{acc_mm:g} mm/s^2 trial {trial}: endstop not found within {budget} pulses; stopping")
        lost = travelled - parked
        results.append((acc_mm, trial, lost))
        print(f"{acc_mm:6g} mm/s^2 ({acc} pulses/s^2), {top_us} us top: trial {trial}, round trip {t_move:.2f} s, "
              f"endstop at {travelled} pulses vs {parked} expected: {lost:+d} pulses ({lost * mm * 1000:+.0f} um)",
              flush=True)
        if abs(lost) > a.tolerance:
            print(f"steps lost at {acc_mm:g} mm/s^2; stopping")
            home()
            sys.exit(0)
home()
print("no steps lost at any acceleration tried")

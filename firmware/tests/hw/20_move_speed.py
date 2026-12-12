# /// script
# requires-python = ">=3.10"
# dependencies = ["harp>=0.5", "pyserial"]
# ///
"""Step 20: does a ramped move really reach its top speed, without losing steps? Homes the
motor and parks it at --park-mm, streams AccumulatedSteps events at 100 Hz (device timestamps)
through one MoveAbsolute to --far-mm and back, then approaches the endstop at the homing
final-approach speed with the input stop armed. Reports the speed profile (10 ms samples),
the plateau speed, and the steps lost (endstop distance against the parked position).

    uv run 20_move_speed.py --port COM20 --motor 1 --speed-mm-s 150 --accel-mm-s2 8000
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
p.add_argument("--motor", type=int, default=1)
p.add_argument("--speed-mm-s", type=float, default=150.0)
p.add_argument("--accel-mm-s2", type=float, default=8000.0)
p.add_argument("--park-mm", type=float, default=1.0)
p.add_argument("--far-mm", type=float, default=27.0)
p.add_argument("--approach-mm-s", type=float, default=2.5)
p.add_argument("--current", type=float, default=0.5)
a = p.parse_args()
m, M = a.motor, f"Motor{a.motor}"
here = Path(__file__).resolve().parent

r = subprocess.run(["uv", "run", str(here / "11_home_rig.py"), "--port", a.port, "--motors", str(m),
                    "--current", str(a.current), "--start-mm", str(a.park_mm)], capture_output=True, text=True, cwd=here)
if r.returncode != 0 or "travel limits set" not in r.stdout:
    sys.exit(f"homing failed:\n{r.stdout}{r.stderr}")

dev = open_stepper(a.port)
mm = LEAD_MM[m] / (200 * MICROSTEPS.get(int(read(dev, getattr(sd, f"{M}MicrostepResolution"))), 8))
top_us = max(10, round(mm / a.speed_mm_s * 1e6))
configure_motor(dev, m, step_interval_us=top_us, start_interval_us=2000, accel_steps_s2=round(a.accel_mm_s2 / mm),
                current_a=a.current)
park = positions(dev)[m]
far = round(a.far_mm / mm)

samples: list[tuple[float, int]] = []
source = {"device": 0, "host": 0}
def on_steps(msg):
    t = getattr(msg, "timestamp", None)
    source["device" if t is not None else "host"] += 1
    samples.append((float(t) if t is not None else time.perf_counter(), int(msg.payload.payload_array[m])))
dev.subscribe(sd.AccumulatedSteps, on_steps)
write(dev, sd.AccumulatedStepsSamplingRate, 3)        # 100 Hz
time.sleep(0.1)
write(dev, getattr(sd, f"{M}MoveAbsolute"), far)
wait_stopped(dev, m)
time.sleep(0.1)
write(dev, sd.AccumulatedStepsSamplingRate, 0)
time.sleep(0.05)
out = list(samples)
write(dev, getattr(sd, f"{M}MoveAbsolute"), park)
wait_stopped(dev, m)

# speed per sample interval (mm/s)
v = [((p2 - p1) * mm / (t2 - t1), t2) for (t1, p1), (t2, p2) in zip(out, out[1:]) if t2 > t1]
t_start = next((t for s, t in v if s > 1.0), None)
print(f"motor {m}: commanded {a.speed_mm_s:g} mm/s ({top_us} us, {mm * 1e6 / top_us:.1f} mm/s exact) at "
      f"{a.accel_mm_s2:g} mm/s^2, {park}->{far} pulses; {len(out)} samples, "
      f"timestamps: {source}")
if t_start is not None:
    for s, t in v:
        if s > 1.0 or (t - t_start) < 0.05:
            print(f"  {1e3 * (t - t_start):7.1f} ms  {s:7.1f} mm/s")
moving = sorted(s for s, _ in v if s > 1.0)
if moving:
    plateau = [s for s in moving if s >= 0.9 * moving[-1]]
    print(f"peak {moving[-1]:.1f} mm/s, plateau mean {sum(plateau) / len(plateau):.1f} mm/s over {len(plateau)} samples")

# steps lost: back at park, approach the endstop
app_us = round(mm / a.approach_mm_s * 1e6)
for reg, val in ((f"{M}StepInterval", app_us), (f"{M}MaximumStepInterval", app_us), (f"{M}MinPosition", 0),
                 (f"{M}MaxPosition", 0)):
    write(dev, getattr(sd, reg), val); time.sleep(0.002)
write(dev, sd.EnableDigitalInputs, 1 << m); time.sleep(0.002)
write(dev, getattr(sd, f"Input{m}OpMode"), 0x20 + m); time.sleep(0.002)
budget = park + round(2.0 / mm)
write(dev, getattr(sd, f"{M}MoveRelative"), -budget)
wait_stopped(dev, m, timeout_s=budget * app_us * 1e-6 + 5)
write(dev, getattr(sd, f"Input{m}OpMode"), 0)
travelled = park - positions(dev)[m]
print(f"endstop at {travelled} pulses vs {park} parked: {travelled - park:+d} pulses lost"
      + (" (endstop not found)" if travelled >= budget else ""))
dev.close()

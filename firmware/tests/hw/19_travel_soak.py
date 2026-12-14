# /// script
# requires-python = ">=3.10"
# dependencies = ["harp>=0.5", "pyserial"]
# ///
"""Step 19: realistic soak. All four axes move together between --near-mm and --far-mm
(ramped MoveAbsolute, per-axis top speed and acceleration) for --minutes. ResetStatus is read
after every cycle. Every --check-min minutes the axes park at --park-mm and each approaches its
endstop at the homing final-approach speed with the input stop armed: the distance against the
parked position is the steps lost since the last homing. Then the rig is re-homed. The run stops
at the first lost step (> --tolerance pulses), reset, missed reply or refused write.

Defaults are the rig's tested settings (18_accel_test.py, 2026-12-11, 0.5 A): motor 0 100 mm/s
at 2000 mm/s^2, motor 1 150 mm/s at 8000, motor 2 100 mm/s at 2000, motor 3 (vertical) 20 mm/s
at 1000.

    uv run 19_travel_soak.py --port COM20 --minutes 30
"""
from __future__ import annotations

import argparse
import importlib
import subprocess
import sys
import time
from pathlib import Path

from stepper import add_port_arg, configure_motor, open_stepper, positions, read, sd, wait_stopped, write

wd = importlib.import_module("16_watchdog")
LEAD_MM = [2.0, 4.0, 4.0, 2.0]
MICROSTEPS = {0: 8, 1: 16, 2: 32, 3: 64}

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
add_port_arg(p)
p.add_argument("--minutes", type=float, default=30.0)
p.add_argument("--check-min", type=float, default=5.0)
p.add_argument("--motors", default="0,1,2,3", help="axes that move; the others stay parked")
p.add_argument("--speeds", default="100,150,100,20", help="mm/s per motor 0-3")
p.add_argument("--accels", default="2000,8000,2000,1000", help="mm/s^2 per motor 0-3")
p.add_argument("--near-mm", type=float, default=1.0)
p.add_argument("--far-mm", type=float, default=27.0)
p.add_argument("--park-mm", type=float, default=3.0)
p.add_argument("--approach-mm-s", type=float, default=2.5)
p.add_argument("--current", type=float, default=0.5)
p.add_argument("--tolerance", type=int, default=4)
a = p.parse_args()
here = Path(__file__).resolve().parent
speeds = [float(v) for v in a.speeds.split(",")]
accels = [float(v) for v in a.accels.split(",")]
MOTORS = [int(m) for m in a.motors.split(",")]


def home() -> None:
    r = subprocess.run(["uv", "run", str(here / "11_home_rig.py"), "--port", a.port, "--current", str(a.current),
                        "--start-mm", str(a.park_mm)], capture_output=True, text=True, cwd=here)
    if r.returncode != 0 or "travel limits set" not in r.stdout:
        sys.exit(f"homing failed:\n{r.stdout}{r.stderr}")


def connect():
    dev = open_stepper(a.port)
    dev.REPLY_TIMEOUT = 1.0
    return dev


def mm_per_pulse(dev) -> list[float]:
    return [LEAD_MM[m] / (200 * MICROSTEPS.get(int(read(dev, getattr(sd, f"Motor{m}MicrostepResolution"))), 8))
            for m in range(4)]


def configure(dev, mm) -> None:
    for m in MOTORS:
        configure_motor(dev, m, step_interval_us=max(10, round(mm[m] / speeds[m] * 1e6)), start_interval_us=2000,
                        accel_steps_s2=round(accels[m] / mm[m]), current_a=a.current)


def fail(dev, text: str) -> None:
    print(f"\nFAIL: {text}")
    try:
        dev.close()
    except Exception:  # noqa: BLE001
        pass
    dev2, dt = wd.connect(a.port, timeout_s=20.0)
    wd.show(wd.status(dev2), "after: ")
    try:
        write(dev2, sd.StopMotors, 0xF)
    except Exception:  # noqa: BLE001
        pass
    dev2.close()
    sys.exit(1)


def move_all(dev, targets: list[int]) -> None:
    for m in MOTORS:
        write(dev, getattr(sd, f"Motor{m}MoveAbsolute"), targets[m])
        time.sleep(0.002)
    for m in MOTORS:
        if not wait_stopped(dev, m, timeout_s=20):
            raise RuntimeError(f"motor {m} did not stop")
    pos = positions(dev)
    if [pos[m] for m in MOTORS] != [targets[m] for m in MOTORS]:
        raise RuntimeError(f"positions {pos}, targets {targets}")


def endstop_check(dev, mm) -> list[int]:
    """Lost steps per axis since homing (all axes parked first)."""
    park = [round(a.park_mm / mm[m]) for m in range(4)]
    move_all(dev, park)
    lost = []
    for m in MOTORS:
        M = f"Motor{m}"
        app_us = round(mm[m] / a.approach_mm_s * 1e6)
        write(dev, getattr(sd, f"{M}StepInterval"), app_us); time.sleep(0.002)
        write(dev, getattr(sd, f"{M}MaximumStepInterval"), app_us); time.sleep(0.002)
        write(dev, getattr(sd, f"{M}MinPosition"), 0); time.sleep(0.002)
        write(dev, getattr(sd, f"{M}MaxPosition"), 0); time.sleep(0.002)
        write(dev, sd.EnableDigitalInputs, 0x0F); time.sleep(0.002)
        write(dev, getattr(sd, f"Input{m}OpMode"), 0x20 + m); time.sleep(0.002)
        start = positions(dev)[m]
        budget = start + round(2.0 / mm[m])
        write(dev, getattr(sd, f"{M}MoveRelative"), -budget)
        wait_stopped(dev, m, timeout_s=budget * app_us * 1e-6 + 5)
        write(dev, getattr(sd, f"Input{m}OpMode"), 0); time.sleep(0.002)
        travelled = start - positions(dev)[m]
        lost.append(travelled - start if travelled < budget else 10**6)
    return lost


home()
dev = connect()
start = wd.status(dev)
wd.show(start, "start: ")
mm = mm_per_pulse(dev)
configure(dev, mm)
near = [round(a.near_mm / mm[m]) for m in range(4)]
far = [round(a.far_mm / mm[m]) for m in range(4)]
print("settings:", ", ".join(f"m{m} {speeds[m]:g} mm/s {accels[m]:g} mm/s^2" for m in MOTORS),
      f"| {a.near_mm:g}-{a.far_mm:g} mm, check every {a.check_min:g} min", flush=True)

t_end = time.time() + 60 * a.minutes
t_check = time.time() + 60 * a.check_min
cycles = 0
checks = 0
while True:
    try:
        move_all(dev, far)
        move_all(dev, near)
        s = wd.status(dev)
    except Exception as e:  # noqa: BLE001 - timeout, error reply or a motor off target
        fail(dev, f"cycle {cycles + 1}: {e}")
    cycles += 1
    if s["count"] != start["count"] or s["cause"] != start["cause"]:
        wd.show(s, "RESET STATUS CHANGED: ")
        fail(dev, "the board reset")
    done = time.time() >= t_end
    if time.time() >= t_check or done:
        try:
            lost = endstop_check(dev, mm)
        except Exception as e:  # noqa: BLE001
            fail(dev, f"endstop check: {e}")
        checks += 1
        mins = (time.time() - (t_end - 60 * a.minutes)) / 60
        print(f"{mins:5.1f} min, {cycles} cycles: lost steps per axis {lost}", flush=True)
        if any(abs(v) > a.tolerance for v in lost):
            fail(dev, f"steps lost: {lost}")
        dev.close()
        home()
        dev = connect()
        configure(dev, mm)
        t_check = time.time() + 60 * a.check_min
        if done:
            break
print(f"PASS: {cycles} cycles in {a.minutes:g} min, {checks} endstop checks, fault count {start['count']}")
dev.close()

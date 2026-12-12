# /// script
# requires-python = ">=3.10"
# dependencies = ["harp>=0.5", "pyserial"]
# ///
"""Step 16: the watchdog (firmware/WATCHDOG_PLAN.md). Reads ResetStatus (152), makes the
firmware reset in each way it can, and checks what the board reports afterwards.

  status            ResetStatus, and the RST.STATUS flags seen at boot (Reserved8, release
                    build only)
  reset             a requested reset (ResetDevice, boot mode kept): expect Cause 1, count kept.
                    --default resets to the default registers instead, a path that writes
                    EEPROM inside the handler (like a save; the board then boots from defaults)
  save              a register save: writes Motor3MaximumStepInterval - 1, saves, checks the
                    value came back and Cause 1, then writes the old value and saves again.
                    Prints how long each save held the board. With --jog-us the motor
                    (--motor, homed) jogs during the first save: it must stop at once
  idle --minutes N  poll every 2 s; the fault count must not change
  drill MODE        profiling build only: hang the firmware on purpose (1 interrupts off,
                    2 spin in the 1 ms callback, 3 overrun one slot, 4 spin in a register
                    handler). With --jog-us the motor (--motor, homed, mid-travel) jogs
                    first at --current. Checks: the board answers within 10 s (the bootloader waits ~5.5 s), Cause 2 (3 for
                    mode 3), count up by 1, EnableDriver off and still off after the 250 ms
                    debounce. With --coast it then measures how far the stage coasted
                    (a slow move back to the endstop; re-home afterwards)
  feedgap           profiling build only: the longest interval between watchdog feeds since
                    the last read

Writes are spaced 1.5 ms or more apart and every reply is checked. A bench rule from the plan:
someone is at the rig whenever this script moves a motor.

    uv run 16_watchdog.py --port COM20 status
    uv run 16_watchdog.py --port COM20 save
    uv run 16_watchdog.py --port COM20 drill 2 --jog-us 100 --current 0.2 --coast
"""
from __future__ import annotations

import argparse
import sys
import time
from typing import ClassVar

from harp import serial
from harp.device import core
from harp.device.core import RegisterU8, RegisterU16

from stepper import add_port_arg, sd

CAUSES = {0: "power-on/external", 1: "requested", 2: "WATCHDOG TIMEOUT", 3: "HALT (slot overrun)",
          4: "MOTION CHECK"}
CHECKS = {1: "timer running with no move", 2: "pulse count wrapped", 3: "no pulse counted for 40 ms",
          4: "past a travel limit"}
STAGES = {0: "-", 1: "slot start", 2: "1 ms callback", 3: "homing tick", 4: "planner tick",
          5: "slot end", 6: "register handler", 7: "core, after a handler"}
RST_FLAGS = ["PORF", "EXTRF", "BORF", "WDRF", "PDIRF", "SRF", "SDRF"]
RESERVED16 = 129
# Private registers (not in the schema module): Reserved8 (121), Reserved10 (123), Reserved16 (129)
_reg = lambda base, addr: type(f"R{addr}", (base,), {"address": addr, "__annotations__": {"address": ClassVar[int]}})
R8, R10, R16 = _reg(RegisterU16, 121), _reg(RegisterU16, 123), _reg(RegisterU8, RESERVED16)
WD_PERIOD_MS = 8           # nominal (WD_PERIOD in watchdog.h)
WD_TOLERANCE = 1.30        # assumed oscillator tolerance (WATCHDOG_PLAN.md, still open 5)


def connect(port: str, timeout_s: float = 5.0):
    """Open the device, retrying while it resets. Returns (device, seconds waited)."""
    t0 = time.perf_counter()
    while True:
        dev = None
        try:
            dev = serial.open_device(sd, port=port)
            dev.REPLY_TIMEOUT = 0.2
            dev.read(core.WhoAmI)
            dev.REPLY_TIMEOUT = 2.0
            return dev, time.perf_counter() - t0
        except Exception:  # noqa: BLE001 - not answering yet
            if dev is not None:
                try:
                    dev.close()
                except Exception:  # noqa: BLE001
                    pass
            if time.perf_counter() - t0 > timeout_s:
                sys.exit(f"no answer on {port} within {timeout_s:.1f} s")
            time.sleep(0.05)


def rd(dev, reg) -> int:
    return int(dev.read(reg).payload)


def status(dev) -> dict:
    p = dev.read(sd.ResetStatus).payload
    s = {"cause": int(p.cause), "count": int(p.fault_count), "stage": int(p.stage), "reg": int(p.register)}
    # Profiling build: Reserved10 is 2000 (ticks per slot) and Reserved8 the longest 1 ms callback
    # (>= 120 ticks even idle). Release build: Reserved8 is the RST.STATUS flags (<= 0x7F); its
    # Reserved10 is a stored value, which a register save made in the profiling build sets to 2000.
    r8 = rd(dev, R8)
    s["profiling"] = rd(dev, R10) == 2000 and r8 > 0x7F
    s["flags"] = None if s["profiling"] else r8
    return s


def show(s: dict, label: str = "") -> None:
    flags = "n/a (profiling build)" if s["flags"] is None else \
        (" ".join(n for i, n in enumerate(RST_FLAGS) if s["flags"] >> i & 1) or "none") + f" (0x{s['flags']:02x})"
    stage = (f"motor {s['stage'] & 15}: {CHECKS.get(s['stage'] >> 4, '?')}" if s["cause"] == 4
             else STAGES.get(s["stage"], "?"))
    print(f"{label}ResetStatus: cause {s['cause']} {CAUSES.get(s['cause'], '?')}, fault count {s['count']}, "
          f"stage {s['stage']} {stage}, register {s['reg']}; RST.STATUS at boot: {flags}")


def boot_mode_flag(dev) -> int:
    flags = rd(dev, core.ResetDevice)
    return core.ResetFlags.RESTORE_EEPROM if flags & core.ResetFlags.BOOT_FROM_EEPROM else core.ResetFlags.RESTORE_DEFAULT


def raw_write(dev, address: int, payload_type: int, data: bytes) -> None:
    """A Harp write frame straight to the port: no reply is expected when it hangs the board."""
    body = bytes([address, 255, payload_type]) + data
    msg = bytes([2, len(body) + 1]) + body
    dev._transport.write(msg + bytes([sum(msg) & 0xFF]))


def requested_reset(dev, port: str, flags: int, what: str):
    """Send ResetDevice; return (new device, seconds until it answered again)."""
    t0 = time.perf_counter()
    raw_write(dev, core.ResetDevice.address, 0x01, bytes([flags]))
    time.sleep(0.05)
    dev.close()
    dev, _ = connect(port, timeout_s=20.0)
    dt = time.perf_counter() - t0
    print(f"{what}: board answered again after {dt * 1e3:.0f} ms")
    return dev, dt


def check(ok: bool, text: str, failures: list) -> None:
    print(("  ok    " if ok else "  FAIL  ") + text)
    if not ok:
        failures.append(text)


def start_jog(dev, motor: int, us: int, current: float) -> int:
    homed = int(dev.read(sd.HomingState).payload.homed)
    if not homed & (1 << motor):
        sys.exit(f"motor {motor} is not homed: run 11_home_rig.py first")
    dev.write(getattr(sd, f"Motor{motor}MaximumRunCurrent"), current)
    time.sleep(0.002)
    pos = [int(v) for v in dev.read(sd.AccumulatedSteps).payload.payload_array][motor]
    dev.write(getattr(sd, f"Motor{motor}StepRelative"), us)   # positive: away from the endstop
    return pos


def coast(dev, motor: int, before: int, allowed: int, failures: list) -> None:
    """Move back to the endstop at 500 us with the input stop armed and compare the distance
    with the position read before the hang. Home zero is the endstop edge at the same speed."""
    M = f"Motor{motor}"
    dev.write(sd.EnableDriver, 1 << motor); time.sleep(0.4)
    dev.write(getattr(sd, f"{M}MaximumRunCurrent"), 0.2); time.sleep(0.002)
    dev.write(getattr(sd, f"{M}StepInterval"), 500); time.sleep(0.002)
    dev.write(getattr(sd, f"{M}MaximumStepInterval"), 500); time.sleep(0.002)
    # Travel limits restored from EEPROM would stop the move short: the position restarts at 0
    dev.write(getattr(sd, f"{M}MinPosition"), 0); time.sleep(0.002)
    dev.write(getattr(sd, f"{M}MaxPosition"), 0); time.sleep(0.002)
    dev.write(sd.EnableDigitalInputs, 1 << motor); time.sleep(0.002)
    # Rig endstops: line high when triggered = DigitalInputState falling (see InputOpModeConfig)
    dev.write(getattr(sd, f"Input{motor}OpMode"), 0x20 + motor); time.sleep(0.002)
    limit = before + 2 * allowed + 400
    start = [int(v) for v in dev.read(sd.AccumulatedSteps).payload.payload_array][motor]   # restored from EEPROM if saved
    dev.write(getattr(sd, f"{M}MoveRelative"), -limit)
    t0 = time.time()
    last, still = None, 0
    while time.time() - t0 < limit * 500e-6 + 5:
        time.sleep(0.05)
        p = [int(v) for v in dev.read(sd.AccumulatedSteps).payload.payload_array][motor]
        still = still + 1 if p == last else 0
        last = p
        if still >= 3:
            break
    travelled = start - last
    hit = 0 < travelled < limit
    check(hit, f"endstop found after {travelled} pulses (move limit {limit})", failures)
    if hit:
        c = travelled - before
        check(-50 <= c <= allowed, f"coast {c} pulses past the last position read ({before}); allowed {allowed}", failures)
    print("  re-home before any further motion: uv run 11_home_rig.py --port ...")


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    add_port_arg(p)
    p.add_argument("command", choices=["status", "reset", "save", "idle", "drill", "feedgap"])
    p.add_argument("mode", nargs="?", type=int, choices=[1, 2, 3, 4], help="drill mode")
    p.add_argument("--default", action="store_true", help="reset: restore the default registers")
    p.add_argument("--minutes", type=float, default=10.0, help="idle: how long")
    p.add_argument("--motor", type=int, default=0)
    p.add_argument("--jog-us", type=int, default=0, help="jog the motor at this interval first (0: no motion)")
    p.add_argument("--jog-s", type=float, default=0.3, help="drill: seconds of jogging before the hang")
    p.add_argument("--current", type=float, default=0.2, help="run current for the jog, A")
    p.add_argument("--coast", action="store_true", help="drill: measure the coast after the reset")
    a = p.parse_args()
    if not a.port:
        sys.exit("pass --port")

    failures: list[str] = []
    dev, _ = connect(a.port)
    before = status(dev)
    show(before, "before: ")

    if a.command == "status":
        pass

    elif a.command == "reset":
        flag = core.ResetFlags.RESTORE_DEFAULT if a.default else boot_mode_flag(dev)
        dev, _ = requested_reset(dev, a.port, flag, "reset")
        s = status(dev); show(s, "after:  ")
        check(s["cause"] == 1, "cause 1 (requested)", failures)
        check(s["count"] == before["count"], "fault count unchanged", failures)

    elif a.command == "save":
        reg = sd.Motor3MaximumStepInterval
        old = rd(dev, reg)
        new = old - 1 if old > 1000 else old + 1
        dev.write(reg, new); time.sleep(0.002)
        if a.jog_us:
            start_jog(dev, a.motor, a.jog_us, a.current)
            time.sleep(0.3)
            print(f"motor {a.motor} jogging at {a.jog_us} us: it must stop as the save starts")
        dev, dt = requested_reset(dev, a.port, core.ResetFlags.SAVE, "save")
        s = status(dev); show(s, "after:  ")
        check(s["cause"] == 1, "cause 1 (requested)", failures)
        check(s["count"] == before["count"], "fault count unchanged", failures)
        check(rd(dev, reg) == new, f"saved value read back ({new})", failures)
        dev.write(reg, old); time.sleep(0.002)
        dev, _ = requested_reset(dev, a.port, core.ResetFlags.SAVE, "restore save")
        check(rd(dev, reg) == old, f"old value restored ({old})", failures)

    elif a.command == "idle":
        t_end = time.time() + 60 * a.minutes
        n = 0
        while time.time() < t_end:
            time.sleep(2.0)
            try:
                s = status(dev)
            except Exception as e:  # noqa: BLE001
                check(False, f"no reply after {n} polls: {e}", failures); break
            n += 1
            if s["count"] != before["count"] or s["cause"] != before["cause"]:
                show(s, "changed: "); check(False, "reset status changed while idle", failures); break
        else:
            check(True, f"{n} polls over {a.minutes:g} min, fault count {before['count']} unchanged", failures)

    elif a.command == "feedgap":
        if not before["profiling"]:
            sys.exit("feedgap needs the profiling build (make PROFILE=1)")
        raw_write(dev, RESERVED16, 0x01, bytes([0x10]))   # select the feed gap for the next read
        time.sleep(0.05)
        g = rd(dev, R16)
        print(f"longest interval between feeds: {g} ticks = {g * 0.032:.3f} ms"
              f"{' (saturated)' if g == 255 else ''}")

    elif a.command == "drill":
        if not before["profiling"]:
            sys.exit("the fire drill exists only in the profiling build (make PROFILE=1)")
        if a.mode is None:
            sys.exit("drill needs a mode: 1 interrupts off, 2 spin in 1 ms callback, 3 overrun, 4 spin in handler")
        last_pos = None
        if a.jog_us:
            start_jog(dev, a.motor, a.jog_us, a.current)
            time.sleep(a.jog_s)
            t_read = time.perf_counter()
            last_pos = [int(v) for v in dev.read(sd.AccumulatedSteps).payload.payload_array][a.motor]
        t0 = time.perf_counter()
        raw_write(dev, RESERVED16, 0x01, bytes([a.mode]))
        time.sleep(0.02)
        dev.close()
        dev, _ = connect(a.port, timeout_s=20.0)
        dt = time.perf_counter() - t0
        s = status(dev); show(s, "after:  ")
        want = 3 if a.mode == 3 else 2
        check(dt <= 10.0, f"answered {dt * 1e3:.0f} ms after the hang (limit 10 s: the bootloader waits ~5.5 s)", failures)
        check(s["cause"] == want, f"cause {want} ({CAUSES[want]})", failures)
        check(s["count"] == min(before["count"] + 1, 255), f"fault count {before['count']} -> {s['count']}", failures)
        if a.mode in (2, 4):
            want_stage = 4 if a.mode == 2 else 6
            check(s["stage"] == want_stage, f"breadcrumb stage {s['stage']} (expected {want_stage} {STAGES[want_stage]})", failures)
        if a.mode in (1, 4):
            check(s["reg"] == RESERVED16, f"breadcrumb register {s['reg']} (expected {RESERVED16})", failures)
        en = rd(dev, sd.EnableDriver)
        check(en == 0, f"EnableDriver {en:#x} right after the reset (expected 0)", failures)
        time.sleep(0.5)
        en = rd(dev, sd.EnableDriver)
        check(en == 0, f"EnableDriver {en:#x} 500 ms later, past the 250 ms debounce (expected 0)", failures)
        if a.jog_us:
            print(f"  motor {a.motor} driver should be off now: it turns freely by hand")
        if a.jog_us and a.coast:
            host_us = (t0 - t_read) * 1e6
            worst_ms = WD_PERIOD_MS * WD_TOLERANCE + 1
            allowed = int((worst_ms * 1e3 + host_us) / a.jog_us) + 10
            coast(dev, a.motor, last_pos, allowed, failures)
        dev, _ = requested_reset(dev, a.port, boot_mode_flag(dev), "requested reset after the drill")
        s2 = status(dev); show(s2, "after:  ")
        check(s2["cause"] == 1, "cause 1 (requested)", failures)
        check(s2["count"] == s["count"], "fault count left alone", failures)

    dev.close()
    if failures:
        print(f"\n{len(failures)} check(s) failed")
        sys.exit(1)
    print("\nall checks passed" if a.command != "status" else "")


if __name__ == "__main__":
    main()

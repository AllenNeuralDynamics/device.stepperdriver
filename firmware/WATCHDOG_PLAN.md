# StepperDriver watchdog: plan

2026-12-11, consolidated after review (original draft, Codex comments, and a check of both against the
source and the core library's disassembly). This version replaces the earlier ones.

A firmware hang must stop every motor within milliseconds, whatever caused it. This plan enables the
XMEGA watchdog, fed by the 1 ms planner callback, so a hang resets the MCU and the pulse timers stop.
It also adds the tests that prove it keeps working. Work starts in a new session on a new branch.

Write "issue 5" or "finding 7" in commit messages, PR text and comments, never a pound sign followed by
a number: GitHub turns that into a link to an issue or PR.

## Why

On 2026-12-11 the release build of f7a5936 hung during 200 four-axis StepRelative reversals at 29 µs.
Motor 0 kept stepping into its end stop until the board was power-cycled, and the board stopped
answering. This is issue 5 in the
[outstanding-issues doc](https://claude.ai/artifact/HoMpM8DfEzNw3ae5L9iKdA).

- Each motor's timer drives STEP in hardware (single-slope PWM on CCA, `stepper_control.c:47`).
  Software only counts pulses (MED-level overflow interrupt) and stops the timer.
- Travel limits are enforced in software: the step interrupt stops the timer when the pulse count runs
  out, and the 1 ms planner trims that count to the limit. A jog's count is capped at the limit when it
  launches, so a running step interrupt would have stopped motor 0: MED-level interrupts were not
  being serviced.
- No watchdog is enabled. The core calls `wdt_disable` first thing in `core_func_start_core` and uses
  the watchdog only for its own reset.

## Facts checked for this plan

The core is a binary (`core/libATxmega128A1U-1.15.a`). These come from its disassembly
(`avr-objdump -dr`) and the app source. Rely on them; re-check only if the core version changes.

1. **Everything runs in one LOW-level interrupt.** The core's TCC1 compare/overflow interrupt runs
   `before_exec`, the host command handlers, `t_1ms` (even slots) and `after_exec`. `main` is an empty
   loop. So a feed at the end of `core_callback_t_1ms` stops for any wedge at LOW level or above, and
   for interrupts globally off.
2. **Every requested reset is a watchdog reset.** `wdt_reset_device` writes `WDT.CTRL = 0x03` (8 ms,
   enabled) and spins. The slot interrupt calls it when the core's `shutdown_counter` (set to 3 by
   RESET_APP and by every EEPROM write path) reaches 0. So RESET_APP and a hang both set `WDRF`; a
   RESET_APP never reads as "software reset". The original step 2 checkpoint was wrong on this.
3. **The halt path already ends in the app.** A slot overrun (TCC1 `CCAIF` set after `after_exec`,
   `shutdown_counter` 0) calls `core_callback_catastrophic_error_detected` (`app.c`), which stops the
   timers, switches the drivers off and blinks forever inside the interrupt. It never feeds, so with the
   watchdog on, a halt becomes a reset one period later. No disassembly check is left to do.
4. **EEPROM saves block the slot interrupt for seconds.** `eeprom_wr_byte` busy-waits for the previous
   byte, and RESET_APP's save writes the whole application bank (about 400 bytes) in one handler call,
   as do the device-name and other common-register saves (fewer bytes). At the usual several ms a byte
   that is seconds without a feed. A watchdog reset in the middle leaves the EEPROM half old, half new,
   with a valid marker byte. Every runtime EEPROM write path sets `shutdown_counter = 3`, so each one
   ends in a reset three slots after the next slot. The app itself never writes EEPROM.
   **Corrected on the bench (2026-12-11):** the writes overrun the slot, TCC1 passes its next compare,
   and the next slot waits for TCC1 to wrap: up to 1 s after the handler returns, with no feed. The
   same happens at start-up (the core starts TCC1 before the app's 500 ms of hardware init). So the
   save period and the period from `main` to the first slot are both 2 s, and the first
   `core_callback_t_1ms` sets the running period.
5. **The core's calls are wrappable.** It reaches `wdt_reset_device` and `eeprom_wr_byte` through
   external symbols, so `-Wl,--wrap=wdt_reset_device -Wl,--wrap=eeprom_wr_byte` lets the app run code
   at both points without touching the library.
6. **`core_callback_registers_were_reinitialized` runs only at boot**, inside `core_func_start_core`,
   and the core may write EEPROM after it (first boot). Enabling the watchdog there risks a reset loop.
7. **A saved EnableDriver mask switches the drivers back on after any reset.** Boot restores the saved
   registers and calls `app_write_REG_ENABLE_DRIVER`; 250 ms later the interlock debounce turns those
   drivers on (`enable_motors`, `interrupts.c`).
8. **No external pull-up on the enable lines.** In `hardware/PCB/stepper driver/stepper driver.kicad_pcb`
   each `DRV_ENN` net joins only the MCU pin and the TMC2210. While the pins float during reset the
   drivers depend on the TMC2210's internal pull-up (Codex cites datasheet p. 12; not re-read here).
   Confirm on the bench (step 3).
9. **Reserved registers.** 113–120 are in use. The profiling build uses 121–129 for slot timing; in the
   release build 121–129 are free. A write to Reserved16 (129) is a plain store in both builds.

## Guarantee

If the planner stops running for any reason, all STEP output stops within one watchdog timeout and the
drivers end up off and stay off until the host enables them again. The host can read afterwards why the
board reset.

## What "overtravel" means here

It is not a positioning error. Normal moves, jogs and limits are untouched by this change. It is how
far a motor that is already moving can keep going between the moment the firmware hangs and the
moment the watchdog resets the chip. Today that distance has no bound: on 2026-12-11 motor 0 ran into
its end stop and kept pushing. It scales with speed, and after any such reset the axis must be re-homed
anyway.

Worst case is the real timeout (nominal plus oscillator tolerance, taken here as +30 %: check the XMEGA
A1U datasheet) plus a 1 ms feed gap. 8 ms is the shortest period the chip offers. At 1.27 µm a pulse on
motor 0:

| Nominal period | Worst timeout | At 10 µs (fastest, 1 or 2 motors) | At 29 µs (4 motors) | At 100 µs |
| --- | --- | --- | --- | --- |
| 8 ms | 11.4 ms | 1,140 pulses, 1.45 mm | 393 pulses, 0.50 mm | 114 pulses, 0.14 mm |
| 16 ms | 21.8 ms | 2,180 pulses, 2.8 mm | 752 pulses, 0.95 mm | 218 pulses, 0.28 mm |

Use 8 ms. Fall back to 16 ms only if step 5 measures a feed gap longer than 1.4 ms in normal use (8 ms
less 30 %, divided by 4), and only with the owner's agreement.

## Owner decisions (made 2026-12-11)

- All of this is built and bench-tested on the branch; nothing merges until step 7 passes.
- No hang command in the release build. The fire drill exists only in the profiling build.
- No firmware version bump.
- Shortest possible coast after a hang: 8 ms, as above.

## Not in this change

- **A check for a lost step interrupt** (a timer that keeps pulsing while the planner runs normally
  and feeds the watchdog). Codex raised it. Nothing suggests it has happened: on 2026-12-11 the whole
  board stopped answering, which the watchdog covers. Revisit if a breadcrumb ever points that way.
- **A monthly drill, and a drill on the release binary.** The release build is covered by the CI check
  that the enable and feed are in the image, plus the drill on the profiling build of the same commit.

## Design

- **Retained record.** One `.noinit` struct with a magic value: cause, fault count, reset intent,
  breadcrumbs. Evaluate it at the top of `hwbp_app_initialize`, before `core_func_start_core`, so the
  result is ready when the registers are restored:
  - Read `RST.STATUS`, then clear it. Power-on or brown-out flag, or a bad magic: initialise the
    record, cause = power-on.
  - Watchdog flag with intent set: cause is what the intent says (requested reset or halt). Fault count
    goes up for a halt, not for a requested reset.
  - Watchdog flag with no intent: cause = watchdog timeout (a hang). Fault count up.
  - Always clear the intent.

  Causes: 0 power-on or external, 1 requested reset, 2 watchdog timeout, 3 slot-overrun halt. Two
  things to verify in step 1 because the bootloader runs before the app: that `RST.STATUS` still shows
  the flags, and that the `.noinit` bytes survive. If the bootloader clears the flags, rely on the
  record alone (bad magic means power-on). If it tramples the bytes, move the section to a fixed
  address higher in RAM.
- **Intent.** `__wrap_wdt_reset_device` sets intent = requested, then calls the real function.
  `core_callback_catastrophic_error_detected` sets intent = halt after it has stopped the timers and
  drivers. Add the two `--wrap` flags to the Makefile and to `StepperDriver.cproj`.
- **Reporting.** Append one read-only register to `device.yml`, `ResetStatus` (U8[4]: cause, fault
  count, breadcrumb stage, last register address), and regenerate the firmware headers and both
  interfaces (CI verifies generated code). The Reserved registers will not do: the profiling build
  already uses all of 121–129.
- **Enable.** Call `wdt_enable(PER_WDT_xx)` in `main`, after `hwbp_app_initialize()` returns and before
  interrupts are enabled. Both builds enable it. Never set the watchdog-lock fuse: the core and the
  bootloader need to reprogram the watchdog.
- **Feed.** One `wdr`, the last statement of `core_callback_t_1ms`. No feed in any loop or other
  interrupt.
- **EEPROM saves.** `__wrap_eeprom_wr_byte`, once the watchdog is armed: on the first call stop the four
  step timers, switch the drivers off and reprogram the watchdog to a long period (125 ms or more);
  then `wdr` before every byte. This is the one extra feed point, and it is reached only after motion
  has been made safe, on a path that always ends in a reset. Calls made during start-up, before the
  watchdog is armed, pass straight through.
- **After a fault reset the drivers stay off.** When the cause is 2 or 3, zero
  `app_regs.REG_ENABLE_DRIVER` in `core_callback_registers_were_reinitialized` before it is applied.
  The host must write EnableDriver again, and re-home: positions and homing state are lost in any reset.
- **Breadcrumbs.** In both builds (issue 5 happened on the release build): a stage byte written at
  `before_exec`, `t_1ms` entry, homing tick, planner tick and `after_exec`, and the address of the last
  app register written or read. A few cycles a slot. The record keeps the values from before the reset.
- **Halt path.** The fast-blinking LED lasts one period, then the board resets with cause 3. Cause and
  breadcrumb replace the blink as the diagnostic.

## Steps

Branch `fix/watchdog` from `fix/axis-cancel` (f7a5936), which has the profiling build
(`-DMOTION_PROFILE_1MS`). Host tests run in WSL (`make -C firmware/tests test`). Do not change
`fwH`/`fwL` or `firmwareVersion`.

Bench rules: someone is at the rig for every bench step. Home every axis before any motion. Until
step 3 passes, run nothing faster than 100 µs and keep run currents at the 0.2 A minimum: pass the
current explicitly (`stepper.py`'s `setup` defaults to 0.5 A, and `11_home_rig.py` uses it) and pass
`--fast-us` as well as `--reversal-us` to `15_slot_margins.py` (its other phases default to 29 µs).
Space raw frames at least 1.5 ms apart and check replies.

1. **Reset record, no watchdog yet.** Add the retained record, the cause logic, the two wraps (the
   EEPROM wrapper passes through for now) and the `ResetStatus` register. Checkpoint, one flash:
   power-cycle reads power-on, count 0. RESET_APP reads requested, count 0. A RESET_APP register save
   reads requested, and the saved values read back correctly after the reset. `flash.py` and Harp
   Toolkit still flash. Note whether `RST.STATUS` and the `.noinit` bytes survived the bootloader.
2. **Enable and feed at 32 ms.** Add `wdt_enable(PER_WDT_32ms)`, the feed, the EEPROM wrapper's safing
   and the drivers-off rule. Checkpoint: 10 minutes idle with count 0. RESET_APP, then a full register
   save started while motor 0 jogs at 1000 µs: the motor stops at once, the save completes, the values
   read back, cause reads requested. `flash.py --probe` still finds the bootloader after a reset, and
   flashing works.
3. **Fire drill (profiling build only).** Commands through Reserved16 (129): interrupts off and spin;
   spin inside the 1 ms callback with interrupts on; overrun one slot and return (drives the core's
   halt path). Save a nonzero EnableDriver mask to EEPROM first. With motor 0 jogging at 100 µs,
   minimum current, mid-travel from a known position, trigger each mode. Checkpoint, per mode:
   - the board answers within 1 s; cause is 2 (3 for the overrun mode); fault count up by 1;
   - the driver is off and stays off past the 250 ms interlock debounce, until the host writes
     EnableDriver (the motor turns freely by hand; a scope on the enable line if one is to hand);
   - after re-homing, the travel back to the end stop shows the stage coasted no more than the worst
     timeout's worth of pulses past where the host last read it (allow for the host's own delay);
   - a RESET_APP straight after reads requested and leaves the count alone.
4. **Breadcrumbs.** Checkpoint: the 1 ms-callback mode reports the planner stage, and a hang injected
   from the register handler reports register 129.
5. **Measure the feed gap, set the period.** Profiling build: record the longest interval between
   feeds from `TCC1.CNT` (32 µs ticks, modulo 31250; the profiler's TCF1 clock wraps every 16.4 ms and
   would hide a long stall) and report it. Now the fast runs are allowed, since the watchdog protects
   them: `11_home_rig.py`, `15_slot_margins.py` with its defaults, `10_planner_timing.py`,
   MaximumRunCurrent writes while moving, RESET_APP. Any watchdog reset here is a finding: read the
   breadcrumb. Set the period to 8 ms (see the overtravel section), then repeat step 3 at that period.
6. **Find the issue 1 wedge.** At the rig, profiling build: 200 four-jog reversals at 60, then 45, then
   29 µs, stopping at the first reset. Read cause and breadcrumb, fix, and repeat until 200 reversals
   at 29 µs pass three times. If it only reproduces on the release build, use that: the breadcrumbs are
   there too.
7. **Release build and soak.** Flash the release build, re-home, check the reset causes (power-up,
   RESET_APP) and run the bench suite below. Update the outstanding-issues doc (issues 1 and 5), add
   the `ResetStatus` register and the re-enable/re-home rule to the docs, and open the PR.

## Tests that stay

The watchdog fails silently: nothing looks wrong until the day it is needed.

| When | What | Where | Pass |
| --- | --- | --- | --- |
| Every push | Host tests, both firmware builds, and a check of the release `.lss`: `wdt_enable` is called from `main`, and `wdr` appears exactly twice, in `core_callback_t_1ms` and `__wrap_eeprom_wr_byte` | CI | All green |
| Every flash of a new build | Power-up reads power-on; RESET_APP reads requested; count 0 | Bench, attended | All correct |
| Every release | Fire drill on the profiling build of the same commit, motor 0 at minimum current, mid-travel | Bench, attended | As step 3 |
| Every release | Bench suite on the release build: `09_issue_checks.py` (both pairs), `12_axis_cancel.py` and `13_jog_and_followon.py` (motors 0 and 3), `14_interlock.py --step polarity` ×5, 200 four-jog reversals at 29 µs | Bench, attended | All pass; fault count 0 |
| During any long bench run | A monitor in `stepper.py` reads WhoAmI and the fault count every second and aborts the run on a missed reply or a changed count. It shares the port with the script: one lock, frames 1.5 ms apart | The run's own script | No missed replies, count unchanged |

The long-run monitor matters most. On 2026-12-11 the soak script kept going after the board stopped
answering, and nothing flagged it except the noise.

## Bench results so far (2026-12-11)

- The bootloader keeps both the `RST.STATUS` flags and the `.noinit` record (still open 2: settled).
- A reset takes about 5.5 s to answer again (the bootloader waits after a watchdog reset); a
  register save about 10.7 s. "Answers within 1 s" in step 3 cannot hold: use 10 s.
- Power-up reads power-on with PORF; ResetDevice (both boot modes) and a register save read
  requested, count unchanged.
- Step 7, release build at 8 ms with the motion check, 0.5 A: `09_issue_checks.py` 7/7 on motors 0,1
  and 7/7 on 2,3; `12_axis_cancel.py` 0/12 bad on motors 0 and 3; `13_jog_and_followon.py` all pass
  (0 of 160 follow-ons lost on motors 0 and 3; admission once, it is not per motor);
  `14_interlock.py --step polarity` 5/5. Fault count 0 throughout; RESET_APP afterwards reads requested.
- The 29 µs four-jog reversals are dropped from the suite (owner, 2026-12-11: shaking the stages is not
  a real use). Instead, 10-minute travel soaks (`19_travel_soak.py`, 1 to 27 mm and back): all four at
  50/150/50/20 mm/s, 210 cycles; motors 1 and 2 at 150 mm/s and 8000 mm/s², 814 cycles; motors 0-2 at
  50/150/50, 378 cycles. Endstop checks within 2 pulses, no reset.
- The boot right after a flash reads cause 0 with WDRF set: most likely the bootloader overwrote
  the record while writing the image, so the firmware treats it as a power-on. Harmless (no false fault).

## Still open

1. **Enable lines during reset.** Fact 8 says the board has no pull-up, so the drivers rely on the
   TMC2210's own. Step 3's driver-off check covers it (a scope on the line during reset is better if one
   is to hand). If the driver comes on during reset, say so in the docs and consider a
   resistor on the next board revision.
2. **Bootloader and retained data.** Step 1 shows whether `RST.STATUS` and `.noinit` survive the
   bootloader; the design has a fallback for each.
3. **Reset loop.** If the app hangs right after start-up, the board resets every few hundred ms. Check
   in step 2 that the bootloader can still be caught (`flash.py --probe`, `--force`).
4. **EEPROM byte time.** Measure it in step 2. It sets the long period used during a save and how long
   a save holds the board (about 400 bytes).
5. **Watchdog oscillator tolerance.** The +30 % in the overtravel table is an assumption. Take the
   figure from the datasheet and correct the table and the drill's pass limit.

# Harp StepperDriver firmware

Firmware for the Harp Stepper Driver (ATxmega128A1U, four TMC2210 step/dir drivers).
The Microchip Studio project is `StepperDriver/StepperDriver.cproj`; this README covers
the command-line workflow with `make`, which works on Windows (Git Bash), macOS and Linux.

## One-time setup

**Windows.** Install [Git for Windows](https://gitforwindows.org/) (for Git Bash), GNU Make, and
the [Microchip AVR 8-bit toolchain](https://www.microchip.com/en-us/tools-resources/develop/microchip-studio/gcc-compilers),
which Microchip Studio also installs. CI builds with version 3.6.2. Put its `bin` folder on
`PATH`.

**macOS.**

```sh
brew install avr-gcc@15 avr-binutils uv       # compiler + objcopy/size (avr-gcc@15 is keg-only); uv runs the Python tests
```

The Makefile uses Homebrew's keg-only `/opt/homebrew/opt/avr-gcc@15/bin` when it exists,
and otherwise `avr-gcc` from `PATH`. To pick another compiler: `make AVR_BIN=/path/to/bin`.

**All platforms.** From the repository root, `dotnet tool restore` installs the pinned
`harp.toolkit`, which flashes .hex files and regenerates code from `device.yml`. To flash
from anywhere, also `dotnet tool install -g Harp.Toolkit` and add `~/.dotnet/tools` to
`PATH`.

## Build

```sh
cd firmware/StepperDriver
make            # -> build/StepperDriver.hex plus the Harp-named release copy
                #    build/StepperDriver-fw1.0-harp1.15-hw1.0-ass0.hex
make HW=1.1     # same, for the revision 1.1 boards (enable-line/USB-C protection); the
                # device then reports hardware 1.1 and the file is named ...-hw1.1-...
make clean
```

The last line of the build reports SRAM. The chip has 8 KB; the Harp core library's
UART buffer uses most of it, so the build fails on purpose if less than 300 bytes are
left for the stack.

## Flash (Harp Toolkit over USB; no programmer needed)

1. Connect the board over USB and power it.
2. Find the serial port: `ls /dev/tty.usbserial-*` (Windows: a COM port).
3. `make flash PORT=/dev/tty.usbserial-XXXX`
   (this runs `harp.toolkit update build/StepperDriver-fw<...>.hex --port <port>` with
   `DOTNET_ROLL_FORWARD=Major`, because the toolkit targets .NET 8 and newer SDKs only
   ship their own runtime). `harp.toolkit list` prints the serial ports it can see.
4. Power-cycle the board. Reading its WhoAmI should return 1130 and the firmware
   version printed in `app.c`.

If a board has never had the Harp bootloader, the 2x3 header `PDI1` on the PCB accepts an
Atmel-ICE / AVRISP mkII in PDI mode:
`avrdude -c atmelice_pdi -p x128a1u -U application:w:build/StepperDriver.hex:i`
(`application:` writes only the application section and leaves a bootloader intact).

## Motion engine (firmware 1.0)

Every move is a trapezoid: `Motor{n}MaximumStepInterval` sets the start/stop speed,
`Motor{n}StepInterval` the cruise speed and `Motor{n}Acceleration` (steps/s², new in 1.0)
the ramp. The old `Motor{n}StepAccelerationInterval` register still works and is converted
to an equivalent acceleration, written to `Motor{n}Acceleration` about 0.5 ms after the write. `StepRelative` (constant-speed jog) and the Quick* registers
use the same engine. Things worth knowing:

- Stops (end of move, `StopMotors`, inputs, emergency) take effect at the next pulse, so
  the pulse count is always exact; at the slowest configured speed that is up to 16 ms.
  An input stop is requested about 300 µs after the edge (3 pulses past it at 100 µs
  between pulses, the next pulse from about 400 µs). Every stop (`StopMotors`,
  `DisableDriver`, inputs, driver faults, the interlock) also cancels a move queued
  behind the current one.
- `StepRelative` intervals above 16000 µs are refused; 1-9 µs stops like 0. The array
  write checks all four values, and admits the motors that start as one set.
- The interlock (`InterlockEnabled`) is a firmware switch, not a safety function. Losing
  permission, by the connector or by a write to `InterlockEnabled`, switches every
  driver off at once and clears the homed bits; the enabled drivers come back after
  250 ms of permission. `EnableDriver` is refused without permission or for a driver
  with a latched fault. `DeviceState` reads `Enabled` only when drivers may be on.
- A move, jog or homing request is refused (error reply) if it would overload the CPU.
  The Harp core runs its callbacks in a timer interrupt with a 480-512 µs deadline per
  slot, and overrunning it hangs the device; the 1 ms planner runs there (~30 µs per
  ramping motor), stretched by the step interrupts (~2.6 µs per pulse) of all moving
  motors. So the more motors move, the lower the pulse rate they may share, and the
  fastest motor's pulse interrupt must never wait longer than its period. Fastest
  admitted speeds: one or two motors at 10 µs between pulses, three at 17 µs, four at
  29 µs; while an axis homes (each leg start or end changes a profile in that slot),
  one at 10 µs, two at 15 µs, three at 30 µs, four at 66 µs. On the board, at each non-homing
  limit with events, the tightest slot ends at least 140 µs before its deadline; with
  profile writes during the moves too, at least 84 µs (two motors at 10 µs; the step
  interrupts then take half the CPU); with axes homing over and over next to motors at the
  fastest speed admitted, at least 67 µs. Jogs (`StepRelative`) once converted their
  speed to a timer period with two float divides when they launched, about 75 µs per
  motor in that tick: four jogs started together at 29 µs left 4 µs of margin on the
  board, and reversing them overran the slot. The period now comes with the request,
  and launching four jogs costs about 105 µs in simavr, like starting four moves (not
  yet re-measured on the board). The model and its constants are in `StepperDriver/motion.h`; slot timing is
  measured on the board with `tests/hw/10_planner_timing.py` (needs a
  `-DMOTION_PROFILE_1MS` build) and planner cycles in simavr with `tests/cycles/run.sh`.
- Encoder and AccumulatedSteps events are sent in the core's slots that do not run the
  planner, which keeps them out of the busiest slot.
- Motors started by one write to an array register (`MoveRelative`, `MoveAbsolute`,
  `TriggerQuickMovement`) are admitted together: the write is refused if they would not
  fit side by side (previously each was only checked against the motors already
  moving).
- A speed write (`Motor{n}StepInterval` / `MaximumStepInterval`) to a moving motor is
  refused if the motor would no longer fit at the new speed.
- Speed-profile writes and Quick moves take effect about 5 ms later: the profile is
  recomputed in small steps across the next command slots, so a write never overruns a
  slot next to fast motors. A move requested in the meantime waits for the new profile;
  the Quick registers of a motor refuse writes until its triggered Quick move has its
  profile.
- Travel limits (`Motor{n}MaxPosition` / `MinPosition`) clamp the target, so a move
  decelerates into the limit instead of stopping abruptly.
- Step intervals range from 10 to 16000 µs (0.9 allowed 100 to 20000). The pulse timer
  counts in 0.25 µs to keep fast speeds accurate, and its 16-bit period ends at 16.38 ms;
  writes above 16000 are refused.
- The engine is `StepperDriver/motion.c` (no AVR code) + `stepper_control.c` (timers,
  interrupts). The architecture is summarized at the top of `StepperDriver/motion.h`.

## Homing (firmware 1.0)

Set the per-motor arrays once, then write a motor mask to `HomeMotors`:

| Register | Address | Per motor | Default |
|---|---|---|---|
| `HomeMotors` | 145 | mask of motors to home | |
| `HomingState` | 146 | event: homed (bits 0-3), homing (bits 4-7) | |
| `HomingConfig` | 147 | input (bits 0-1), endstop at the positive end (0x10), active low (0x20) | input n, negative end, active high |
| `HomingStepInterval` | 148 | µs between pulses, search and backoff | 100 |
| `HomingSlowStepInterval` | 149 | µs between pulses, final approach | 500 |
| `HomingSearchDistance` | 150 | maximum pulses searched | 0 (refuses homing until set) |
| `HomingBackoff` | 151 | pulses backed off before the final approach | 800 |

Each motor homes on its own: move off the sensor if it is already triggered, search fast,
back off, approach slowly; the sensor edge (caught in the input interrupt, the motor stops
at the next pulse) becomes position 0. Writing `HomeMotors` again while some motors are
homing starts the new ones and leaves the others alone. A motor that is moving is stopped
first. While homing, a motor ignores its travel limits (the registers are not changed),
refuses moves, is not stopped by `Input{n}OpMode`, and sends no `MotorStopped` events
(`DisableDigitalInputs` is refused for an endstop input in use);
`HomingState` reports the result. `StopMotors` cancels homing; disabling the driver, a
driver error or the emergency input clear the homed bit.

Failure mode to know about: an unplugged input reads low, which an active-high endstop
reports as "not triggered". Homing then searches the whole `HomingSearchDistance` and
pushes against the hard stop for the part beyond the travel (seen on the bench: ~27 mm
of stalling at 12.5 mm/s, 0.5 A). Keep the search distance only a little above the
travel (32 mm for the 30 mm stages) and the current low. An active-low sensor would fail
safe instead: unplugged it reads "triggered", and homing gives up after moving
4 x `HomingBackoff` away from the endstop. The logic is
`StepperDriver/homing.c` (no AVR code, covered by `make test`).

## Tests

```sh
make test       # host-side unit tests of the motion engine, built with clang/gcc
tests/cycles/run.sh   # planner CPU cycles per tick, in simavr (needs avr-gcc and simavr)
```

`StepperDriver/motion_tables.h` (lookup tables of the planner's fast period and square
root) is generated: `python3 StepperDriver/gen_motion_tables.py > StepperDriver/motion_tables.h`;
`make test` checks every entry.

Hardware test scripts live in `tests/hw/` and run with uv, which installs the `harp`
package (https://github.com/harp-tech/python) on first use:

```sh
cd tests/hw && uv run 01_identify.py
```

## Regenerating code after a `device.yml` or `ios.yml` change

The firmware headers (`app.h`, `app_funcs.h`, `app_ios_and_regs.h`) and the .NET and
Python interfaces are generated. CI regenerates them and fails if the committed files
differ. From the repository root:

```sh
dotnet tool restore
dotnet harp.toolkit generate firmware atxmega --ios firmware/StepperDriver/ios.yml -o firmware/StepperDriver
dotnet harp.toolkit generate interface csharp -o software/dotnet/Harp.StepperDriver
dotnet harp.toolkit generate interface python --package -o software/python/src/harp/device/stepperdriver
```

Don't edit the generated headers by hand. Pin definitions live in `StepperDriver/ios.yml`.
The register handlers in `app_funcs.c` and the pin setup in `app_ios_and_regs.c` stay
hand-written.

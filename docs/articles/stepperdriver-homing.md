# Homing

Firmware 1.0 can home each motor against an endstop wired to one of the digital inputs. After a successful homing, the position where the endstop triggered is position 0.

> [!WARNING]
> An unplugged input reads low. With the default active-high endstop, homing then sees "not triggered", searches the whole `HomingSearchDistance`, and pushes the load against the hard stop for any distance beyond the travel. Set `HomingSearchDistance` only a little above the travel (for example 32 mm worth of pulses for a 30 mm stage) and keep the motor current low while testing. An active-low sensor fails safe instead: unplugged, it reads "triggered", and homing gives up after moving away from it by 4 × `HomingBackoff` pulses.

## Prerequisites

- Firmware 1.0 or later and `Harp.StepperDriver` 1.0 or later.
- An endstop (for example an optical or mechanical switch) connected to a digital input. By default motor *n* uses input *n*.
- The motor driver enabled, as in the [configuration](./stepperdriver-configuration.md) guide.

## Registers

The homing settings are arrays with one value per motor. Set them once, then write a motor mask to [`HomeMotors`].

| Register | Per motor | Default |
|---|---|---|
| [`HomeMotors`] | Mask of the motors to home. | |
| [`HomingState`] | Event. Bits 0-3: motors homed. Bits 4-7: motors homing now. | |
| [`HomingConfig`] | Bits 0-1: digital input of the endstop. `0x10`: endstop at the positive end of travel. `0x20`: the sensor pulls the line low when triggered. | Input *n*, negative end, active high |
| [`HomingStepInterval`] | Microseconds between pulses during the search and the backoff. | 100 |
| [`HomingSlowStepInterval`] | Microseconds between pulses during the final approach. Keep it at 400 or more for a stop within one pulse of the edge. | 500 |
| [`HomingSearchDistance`] | Maximum pulses searched for the endstop. | 0 (homing is refused until this is set) |
| [`HomingBackoff`] | Pulses moved away from the endstop before the final approach. | 800 |

The acceleration and the starting speed of each homing move come from `Motor{n}Acceleration` and `Motor{n}MaximumStepInterval`, as in the [control motor](./stepperdriver-controlmotor.md) guide.

## The homing sequence

Each motor homes on its own:

1. If the endstop is already triggered, move away until it releases.
2. Search toward the endstop at `HomingStepInterval`.
3. Back off by `HomingBackoff` pulses.
4. Approach again at `HomingSlowStepInterval`. The input interrupt catches the endstop edge, the motor stops about 300 µs later, and that point becomes position 0. At the default 500 µs that is the next pulse; at 100 µs it is 3 pulses past the edge, the same every time.

Writing `HomeMotors` again while some motors are homing starts the new ones and leaves the others alone. A motor that is moving is stopped first.

While a motor is homing:

- its travel limits are ignored (the limit registers are not changed),
- moves written to it are refused,
- `Input{n}OpMode` stops do not apply to it, and it sends no `MotorStopped` events,
- `DisableDigitalInputs` is refused for an endstop input in use.

[`StopMotors`] cancels homing. Disabling the driver, a driver error or the emergency input clears the motor's homed bit.

## Home a motor from Bonsai

- Insert a [`CreateMessage`] operator and set `Payload` to [`HomingSearchDistancePayload`]. Set the search distance of the motor to a little more than its travel in pulses.
- If the endstop is not on the motor's own input, or is at the positive end, or is active low, also send a [`HomingConfigPayload`].
- Insert a [`CreateMessage`] operator and set `Payload` to [`HomeMotorsPayload`], selecting the motor (e.g. `Motor1`).
- Send the messages to the device through the `StepperDriver Commands` subject used in the other guides.
- Filter the device output with a [`Parse`] operator set to `HomingState` to watch the result: the motor's bit in `Homing` is set while it homes, and its bit in `Homed` is set when it succeeds.

<!-- Reference Style Links -->
[`CreateMessage`]: xref:Harp.StepperDriver.CreateMessage
[`Parse`]: xref:Harp.StepperDriver.Parse
[`HomeMotors`]: xref:Harp.StepperDriver.HomeMotors
[`HomingState`]: xref:Harp.StepperDriver.HomingState
[`HomingConfig`]: xref:Harp.StepperDriver.HomingConfig
[`HomingStepInterval`]: xref:Harp.StepperDriver.HomingStepInterval
[`HomingSlowStepInterval`]: xref:Harp.StepperDriver.HomingSlowStepInterval
[`HomingSearchDistance`]: xref:Harp.StepperDriver.HomingSearchDistance
[`HomingBackoff`]: xref:Harp.StepperDriver.HomingBackoff
[`StopMotors`]: xref:Harp.StepperDriver.StopMotors
[`HomeMotorsPayload`]: xref:Harp.StepperDriver.HomeMotors
[`HomingConfigPayload`]: xref:Harp.StepperDriver.HomingConfig
[`HomingSearchDistancePayload`]: xref:Harp.StepperDriver.HomingSearchDistance

[!INCLUDE [](../includes/version-footer.md)]

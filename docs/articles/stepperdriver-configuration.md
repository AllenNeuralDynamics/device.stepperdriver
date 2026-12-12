# Configure Driver

Configuration parameters must be set for the [Harp StepperDriver](https://github.com/harp-tech/device.stepperdriver) before it can be used to drive stepper motors.

> [!WARNING]
> When adding these operators to the workflow, make sure to use the device-specific versions, e.g. `Device (Harp.StepperDriver)` instead of `Device (Harp)`. If correctly selected, the names of these operators in the workflow panel will change to reflect either the name of the device or the selected register/payload.

## Prerequisites

- Install the `Bonsai.Windows.Input` package from the Bonsai [package manager](https://bonsai-rx.org/docs/articles/packages.html).
- The steps listed below demonstrate driver configuration for a single stepper motor (`Motor1`) connected to the `Stepper 1` output on the `StepperDriver`. Adjust the relevant properties for your specific configuration.

## Device pattern

Set up the standard Harp [device pattern](https://harp-tech.org/articles/operators.html#device-pattern) to initialize the device, broadcast events, and send commands to the `StepperDriver`.

:::workflow
![StepperDriver Device Pattern](../workflows/stepperdriver-configuration-devicepattern.bonsai)
:::

- Insert a [`Device`] operator, set the `PortName` property to the communications port for the device.
- Insert a [`DeviceDataWriter`] sink and set the `Path` property (e.g. `StepperDriver.harp`). 
   - This will save the data in the standard Harp logging format, which can be loaded with [`harp-python`](https://harp-tech.org/articles/python.html).
- Insert a [`PublishSubject`] operator and name it `StepperDriver Events`.
- Right-click the [`Device`] operator, select "Create Source (Bonsai.Harp.HarpMessage)" > "BehaviorSubject". 
   - Name the generated [``BehaviorSubject`1``] [source subject](https://bonsai-rx.org/docs/articles/subjects.html#source-subjects) `StepperDriver Commands`. 
   - Connect it as input to the [`Device`] operator.

## Configure interlock state

The `StepperDriver` includes an external interlock terminal (labelled `Enable` on the device) for a switch that turns the motors off. The interlock setting must be configured to enable the device.

> [!IMPORTANT]
> The interlock is handled by the firmware: it is a convenient way to turn the motors off, not a safety function. Whenever the connector stops matching [`InterlockEnabled`](xref:Harp.StepperDriver.InterlockEnabled), including straight after writing that register, every driver switches off at once, all motion and queued moves are cancelled, and the motors lose their homed state. The drivers that were enabled switch back on once the connector has matched again for 250 ms; [`DeviceState`](xref:Harp.StepperDriver.DeviceState) reports `Enabled` from then on. Configure `InterlockEnabled` before enabling the drivers.

:::workflow
![StepperDriver Interlock](../workflows/stepperdriver-configuration-interlock.bonsai)
:::

- Insert a [`SubscribeSubject`] operator and configure the `Name` property to `StepperDriver Events`.
- Insert a [`Take`] combinator and set the `Count` property to 1.
- Insert a [`CreateMessage`] operator to construct a [`HarpMessage`] command to send to the device and configure these properties: 
   - `Payload` - Select [`InterlockEnabledPayload`] from the property drop down menu.
   - `InterlockEnabled` - Select `Open` to enable the device if the interlock is not in use, or `Closed` to enable the device with a connected interlock switch.
- Insert a [`MulticastSubject`] operator to send [`HarpMessage`] commands to named subjects, and configure the `Name` property to `StepperDriver Commands`.

> [!TIP]
> The `StepperDriver Events` > `Take(1)` ensures that configuration commands are sent only after the `StepperDriver` has initialized. It requires the `DumpRegisters` property to be set to `True` in the [`Device`] operator.

## Configure microstep resolution

The microstep resolution determines the size of each step, and directly affects the speed and distance of movement commands. It must be set individually for each motor driver. Values range from `Microstep8` (coarsest) to `Microstep64` (finest).

:::workflow
![StepperDriver Microstep Resolution](../workflows/stepperdriver-configuration-microstepresolution.bonsai)
:::

- Insert a [`SubscribeSubject`] operator named `StepperDriver Events`.
- Insert a [`Take`] combinator and set the `Count` property to 1.
- Insert a [`CreateMessage`] operator and configure these properties: 
   - `Payload` - Select [`Motor1MicrostepResolutionPayload`].
   - `Motor1MicrostepResolution` - Select the desired microstep resolution (e.g. `Microstep8`).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

## Configure operation parameters

Other operation parameters to be set include the operation mode of the motor driver, maximum run current, as well as the hold current.

:::workflow
![StepperDriver Operation Parameters](../workflows/stepperdriver-configuration-operationparameters.bonsai)
:::

- Insert a [`SubscribeSubject`] operator named `StepperDriver Events`.
- Insert a [`Take`] combinator and set the `Count` property to 1.
- Insert a [`CreateMessage`] operator and configure these properties: 
   - `Payload` - Select [`Motor1OperationModePayload`].
   - `Motor1OperationMode` - Set `QuietMode` for regular operation and `DynamicMovements` for quick movements.
- Insert a [`CreateMessage`] operator on another branch, and configure these properties:
   - `Payload` - Select [`Motor1MaximumRunCurrentPayload`].
   - `Motor1MaximumRunCurrent` - Set the motor's rated phase current in amps (e.g. 1).
- Insert a [`CreateMessage`] operator on another branch, and configure these properties:
   - `Payload` - Select [`Motor1HoldCurrentReductionPayload`].
   - `Motor1HoldCurrentReduction` - Set to minimize heat generation and adjust the holding torque of the motor at rest (e.g. `ReductionTo25Percent` for low holding torque with light external loads). 
- Insert a [`Merge`] operator to combine all three commands into one [`HarpMessage`] stream.
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

> [!TIP]
> All configuration commands can be combined using [`Merge`] and sent into a single `StepperDriver Commands` pipeline.

## Enable and disable motor drivers

Motor drivers have to be enabled before use and can be disabled at any time.

:::workflow
![StepperDriver Toggle Motor](../workflows/stepperdriver-configuration-togglemotor.bonsai)
:::

- Insert a [`KeyDown`] source and set the `Filter` property to `1`. 
- Insert a [`CreateMessage`] operator and configure these properties:
    - `Payload` - Select [`EnableDriverPayload`].
    - `EnableDriver` - Select motor driver to enable (e.g. `Motor1`).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

To disable the driver, set up a separate pipeline:

- Insert a [`KeyDown`] source and set the `Filter` property to `2`. 
- Insert a [`CreateMessage`] operator and configure these properties:
    - `Payload` - Select [`DisableDriverPayload`].
    - `DisableDriver` - Select the motor driver to disable (e.g. `Motor1`).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

Run the workflow and press <kbd>1</kbd> to enable the driver and <kbd>2</kbd> to disable the driver. When the driver is enabled, the LED above the driver connection on the device will blink red.

`EnableDriver` is refused while the interlock does not permit the device, and for a driver with a latched fault (see `MotorRaisedError`). Disabling a driver also stops its motor, cancels any queued move and clears its homed state.

> [!TIP]
> To target multiple drivers, enter their names, separated by a comma, for the `EnableDriver` and `DisableDriver` properties (e.g. `Motor0`, `Motor1`).

## Check why the device reset

The firmware runs a watchdog. If the firmware stops running, or a motor keeps stepping while the firmware no longer controls its pulse count, the device resets within about 8 ms, which stops all step output. A reset takes about 5.5 s before the device answers again, and about 11 s when it follows a register save. Saving the registers also stops every motor first.

After connecting, read [`ResetStatus`] to see why the device last reset:

| Field | Meaning |
|---|---|
| `Cause` | 0: power-on or external reset. 1: requested (`ResetDevice`, or after a register save). 2: watchdog timeout, the firmware stopped running. 3: halt, a core time slot overran. 4: motion check, a step timer was no longer controlled by its pulse count. |
| `FaultCount` | Resets with cause 2, 3 or 4 since power-on (stops at 255). |
| `Stage` | Where the firmware last was before the reset; for cause 4, 16 × check + motor. The register description lists the codes. |
| `Register` | The last register the firmware handled before the reset. |

> [!IMPORTANT]
> After a reset with cause 2, 3 or 4 the drivers stay off, even if an `EnableDriver` mask was saved, until `EnableDriver` is written again. Every reset loses the homed state, and after a fault the positions no longer match the stage: re-home the motors before moving them.

<!--Reference Style Links -->
[``BehaviorSubject`1``]: xref:Bonsai.Reactive.BehaviorSubject
[`CreateMessage`]: xref:Harp.StepperDriver.CreateMessage
[`Device`]: xref:Harp.StepperDriver.Device
[`DeviceDataWriter`]: xref:Harp.StepperDriver.DeviceDataWriter
[`DisableDriverPayload`]: xref:Harp.StepperDriver.DisableDriver
[`EnableDriverPayload`]: xref:Harp.StepperDriver.EnableDriver
[`HarpMessage`]: xref:Bonsai.Harp.HarpMessage
[`InterlockEnabledPayload`]: xref:Harp.StepperDriver.InterlockEnabled
[`KeyDown`]: xref:Bonsai.Windows.Input.KeyDown
[`Merge`]: xref:Bonsai.Reactive.Merge
[`Motor1MaximumRunCurrentPayload`]: xref:Harp.StepperDriver.Motor1MaximumRunCurrent
[`Motor1HoldCurrentReductionPayload`]: xref:Harp.StepperDriver.Motor1HoldCurrentReduction
[`Motor1MicrostepResolutionPayload`]: xref:Harp.StepperDriver.Motor1MicrostepResolution
[`Motor1OperationModePayload`]: xref:Harp.StepperDriver.Motor1OperationMode
[`MulticastSubject`]: xref:Bonsai.Expressions.MulticastSubject
[`PublishSubject`]: xref:Bonsai.Reactive.PublishSubject
[`SubscribeSubject`]: xref:Bonsai.Expressions.SubscribeSubject
[`Take`]: xref:Bonsai.Reactive.Take
[`ResetStatus`]: xref:Harp.StepperDriver.ResetStatus
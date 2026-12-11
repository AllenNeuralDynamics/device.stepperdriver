# Control Motor

The following exercises demonstrate how to control motor speed and rotational position with the [Harp StepperDriver](https://github.com/harp-tech/device.stepperdriver).

> [!WARNING]
> Ensure that you are familiar with the operation of the `StepperDriver` and motors before connecting external loads. Consider using end-of-travel switches in conjunction with a [digital input](xref:Harp.StepperDriver.EnableDigitalInputs) [configuration](xref:Harp.StepperDriver.Input0OpMode). Improper use of the `StepperDriver` and motors may result in damage to equipment.

## Prerequisites

- Install the `Bonsai.Windows.Input` package from the Bonsai [package manager](https://bonsai-rx.org/docs/articles/packages.html).
- Connect a stepper motor to the `Stepper 1` output on the `StepperDriver`, set up the [device pattern](./stepperdriver-configuration.md#device-pattern), [configure](./stepperdriver-configuration.md) the device, and [enable](./stepperdriver-configuration.md#enable-and-disable-motor-drivers) the `Motor1` stepper driver.

## Visualize position

For these exercises, it helps to track the rotational position of the motor. The `StepperDriver` can broadcast a stream of [`AccumulatedSteps`] events, which can be displayed in a visualizer for this purpose.

:::workflow
![StepperDriver Position Visualizer](../workflows/stepperdriver-controlmotor-visualizer.bonsai)
:::

Enable the [`AccumulatedSteps`] event register and configure the dispatch rate:

- Insert a [`SubscribeSubject`] operator named `StepperDriver Events`.
- Insert a [`Take`] combinator and set the `Count` property to 1.
- Insert a [`CreateMessage`] operator and configure these properties: 
   - `Payload` - Select [`AccumulatedStepsSamplingRatePayload`].
   - `AccumulatedStepsSamplingRate` - Set the desired sampling rate (e.g. `Rate10Hz` for coarse movements).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

Extract the [`AccumulatedSteps`] events and format them for display in the visualizer:

- Insert a [`SubscribeSubject`] operator named `StepperDriver Events`.
- Insert a [`Parse`] operator and set the `Register` property to [`AccumulatedSteps`].
- Right-click on the [`Parse`] operator, select "Output (Harp.StepperDriver.AccumulatedStepsPayload)" > "Motor1" from the context menu.
- Insert a [`VisualizerWindow`] node.

## Exercise 1: Set acceleration profile

Motor motion is driven by a series of step pulses, and speed is set by the interval between steps (in μs, from 10 to 16000). Every move follows a trapezoidal profile defined by three parameters:

- the initial/final step interval, where the move starts and ends
- the target step interval at nominal speed
- the acceleration, in steps per second squared, used to ramp between them

:::workflow
![StepperDriver Acceleration Profile](../workflows/stepperdriver-controlmotor-acceleration.bonsai)
:::

- Insert a [`KeyDown`] source and set the `Filter` property to `3`. 
- Insert a [`CreateMessage`] operator and configure these properties:
   - `Payload` - Select [`Motor1MaximumStepIntervalPayload`].
   - `Motor1MaximumStepInterval` - Set the initial/final step interval (e.g. 2000).
- Insert a [`CreateMessage`] operator on a new branch and configure these properties:
   - `Payload` - Select [`Motor1StepIntervalPayload`].
   - `Motor1StepInterval` - Set the target step interval (e.g. 250).
- Insert a [`CreateMessage`] operator on a new branch and configure these properties:
   - `Payload` - Select [`Motor1AccelerationPayload`].
   - `Motor1Acceleration` - Set the acceleration in steps/s² (e.g. 17778, the default).

> [!NOTE]
> Firmware 1.0 replaces `Motor1StepAccelerationInterval` with `Motor1Acceleration`. The old register is still accepted: a write is converted to the constant acceleration that gives the same ramp duration as before.
- Combine the three messages with a [`Merge`] combinator.
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

Run the workflow and press <kbd>3</kbd> to set the acceleration profile. 

While the workflow is running, you can also adjust the properties, and press <kbd>3</kbd> to update the acceleration profile and test different settings.

## Exercise 2: Move relative steps

The [`MoveRelative`] register moves the motor by a specified number of steps from its current position.

:::workflow
![StepperDriver Move Relative](../workflows/stepperdriver-controlmotor-moverelative.bonsai)
:::

To move the motor in the positive direction:

- Insert a [`KeyDown`] source and set the `Filter` property to `A`.
- Insert a [`CreateMessage`] operator and configure these properties:
   - `Payload` - Select [`Motor1MoveRelativePayload`].
   - `Motor1MoveRelative` - Set the number of steps to move (e.g. 3000).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

To move the motor in the negative direction, set up a separate pipeline:

- Insert a [`KeyDown`] source and set the `Filter` property to `S`.
- Insert a [`CreateMessage`] operator and configure these properties:
   - `Payload` - Select [`Motor1MoveRelativePayload`].
   - `Motor1MoveRelative` - Set to a negative value (e.g. -3000).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

Run the workflow and press <kbd>A</kbd> to move the motor forward and <kbd>S</kbd> to move it back. Observe the accumulated steps in the visualizer to track the motor's position.

> [!TIP]
> To move multiple motors simultaneously, use the [`MoveRelativePayload`].

## Exercise 3: Move to absolute step position

The [`MoveAbsolute`] register moves the motor to an absolute step position based on the [`AccumulatedSteps`] counter.

:::workflow
![StepperDriver Move Absolute](../workflows/stepperdriver-controlmotor-moveabsolute.bonsai)
:::

- Insert a [`KeyDown`] source and set the `Filter` property to `D`.
- Insert a [`CreateMessage`] operator and configure these properties:
   - `Payload` - Select [`Motor1MoveAbsolutePayload`].
   - `Motor1MoveAbsolute` - Set the target step position (e.g. 2000).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

Run the workflow and press <kbd>D</kbd> to move the motor to the target position. Observe the accumulated steps in the visualizer to confirm the motor reaches the specified position.

> [!TIP]
> To move multiple motors simultaneously, use the [`MoveAbsolutePayload`].

## Exercise 4: Set position limits

Position limits restrict the range of motion by defining a minimum and maximum step position based on the [`AccumulatedSteps`] counter. The motor will stop automatically if it reaches either limit.

:::workflow
![StepperDriver Position Limit](../workflows/stepperdriver-controlmotor-positionlimit.bonsai)
:::

Set the minimum position limit:

- Insert a [`KeyDown`] source and set the `Filter` property to `4`.
- Insert a [`CreateMessage`] operator and configure these properties:
   - `Payload` - Select [`Motor1MinPositionPayload`].
   - `Motor1MinPosition` - Set the minimum step position (e.g. 1000).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

Set the maximum position limit in a separate pipeline:

- Insert a [`KeyDown`] source and set the `Filter` property to `5`.
- Insert a [`CreateMessage`] operator and configure these properties:
   - `Payload` - Select [`Motor1MaxPositionPayload`].
   - `Motor1MaxPosition` - Set the maximum step position (e.g. 4000).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

Run the workflow and press <kbd>4</kbd> to set the minimum limit and <kbd>5</kbd> to set the maximum limit. Use the move commands from the previous exercises to verify that the motor stops at each limit.

While the workflow is running, you can also adjust the properties and press <kbd>4</kbd> or <kbd>5</kbd> to update the position limits.

> [!TIP]
> To set position limits for all motors, use the [`MinPositionPayload`] and [`MaxPositionPayload`].

## Exercise 5: Stop motors

The [`StopMotors`] register halts motors at the next pulse regardless of any current move command, and cancels homing and any move queued behind the current one. It is a software stop; it can't replace a hardware emergency stop.

:::workflow
![StepperDriver Stop Motors](../workflows/stepperdriver-controlmotor-stopmotors.bonsai)
:::

- Insert a [`KeyDown`] source and set the `Filter` property to `F`.
- Insert a [`CreateMessage`] operator and configure these properties:
   - `Payload` - Select [`StopMotorsPayload`].
   - `StopMotors` - Select the motor to stop (e.g. `Motor1`).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

Run the workflow and use the move commands from the previous exercises to set the motor in motion. Press <kbd>F</kbd> to immediately stop the motor.

> [!TIP]
> To target multiple motors, enter their names, separated by a comma, for the `StopMotors` property (e.g. `Motor0`, `Motor1`).

## Exercise 6: Move continuously

The [`StepRelative`] register ignores the acceleration profile and moves the motor continuously at a fixed speed determined by the step interval and a direction indicated by the sign of the value. The interval can be 10 to 16000 µs; larger values are refused, and 0 (or 1 to 9) stops the motor. A write is also refused if the motors moving at once would exceed the pulse rate the device can generate.

> [!WARNING]
> Ensure that position limits or the stop command are in place before trying this exercise.

:::workflow
![StepperDriver Move Continuously](../workflows/stepperdriver-controlmotor-movecontinuous.bonsai)
:::

- Insert a [`KeyDown`] source and set the `Filter` property to `G`.
- Insert a [`CreateMessage`] operator and configure these properties:
   - `Payload` - Select [`Motor1StepRelativePayload`].
   - `Motor1` - Set the step interval and direction (e.g. 1000 for forward).
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

Run the workflow and press <kbd>G</kbd> to start continuous motor motion. Press <kbd>F</kbd> from the previous exercise to stop the motor.

> [!TIP]
> To move multiple motors simultaneously, use the [`StepRelativePayload`].

## Exercise 7: Reset position

Writing new values to the [`AccumulatedSteps`] register resets the position tracking to a new origin.

:::workflow
![StepperDriver Reset Position](../workflows/stepperdriver-controlmotor-resetposition.bonsai)
:::

- Insert a [`KeyDown`] source and set the `Filter` property to `6`.
- Insert a [`CreateMessage`] operator and configure these properties:
   - `Payload` - Select [`AccumulatedStepsPayload`].
   - `Motor1` - Set to 0.
- Insert a [`MulticastSubject`] operator named `StepperDriver Commands`.

Run the workflow and press <kbd>6</kbd> to reset the accumulated steps. Observe the accumulated steps in the visualizer to verify that the position has been reset.

> [!WARNING]
> Note that any absolute position moves and position limits set in the previous exercises will now refer to a different physical location.

<!--Reference Style Links -->
[`AccumulatedSteps`]: xref:Harp.StepperDriver.AccumulatedSteps
[`AccumulatedStepsPayload`]: xref:Harp.StepperDriver.AccumulatedSteps
[`AccumulatedStepsSamplingRatePayload`]: xref:Harp.StepperDriver.AccumulatedStepsSamplingRate
[`CreateMessage`]: xref:Harp.StepperDriver.CreateMessage
[`KeyDown`]: xref:Bonsai.Windows.Input.KeyDown
[`Merge`]: xref:Bonsai.Reactive.Merge
[`MoveRelative`]: xref:Harp.StepperDriver.MoveRelative
[`MoveRelativePayload`]: xref:Harp.StepperDriver.MoveRelative
[`MoveAbsolute`]: xref:Harp.StepperDriver.MoveAbsolute
[`MoveAbsolutePayload`]: xref:Harp.StepperDriver.MoveAbsolute
[`MaxPositionPayload`]: xref:Harp.StepperDriver.MaxPosition
[`StopMotors`]: xref:Harp.StepperDriver.StopMotors
[`StopMotorsPayload`]: xref:Harp.StepperDriver.StopMotors
[`MinPositionPayload`]: xref:Harp.StepperDriver.MinPosition
[`Motor1MaxPositionPayload`]: xref:Harp.StepperDriver.Motor1MaxPosition
[`Motor1MinPositionPayload`]: xref:Harp.StepperDriver.Motor1MinPosition
[`Motor1MoveAbsolutePayload`]: xref:Harp.StepperDriver.Motor1MoveAbsolute
[`Motor1MoveRelativePayload`]: xref:Harp.StepperDriver.Motor1MoveRelative
[`Motor1AccelerationPayload`]: xref:Harp.StepperDriver.Motor1Acceleration
[`Motor1StepRelativePayload`]: xref:Harp.StepperDriver.Motor1StepRelative
[`Motor1MaximumStepIntervalPayload`]: xref:Harp.StepperDriver.Motor1MaximumStepInterval
[`Motor1StepIntervalPayload`]: xref:Harp.StepperDriver.Motor1StepInterval
[`MulticastSubject`]: xref:Bonsai.Expressions.MulticastSubject
[`Parse`]: xref:Harp.StepperDriver.Parse
[`StepRelative`]: xref:Harp.StepperDriver.StepRelative
[`StepRelativePayload`]: xref:Harp.StepperDriver.StepRelative
[`SubscribeSubject`]: xref:Bonsai.Expressions.SubscribeSubject
[`Take`]: xref:Bonsai.Reactive.Take
[`VisualizerWindow`]: xref:Bonsai.Design.VisualizerWindow
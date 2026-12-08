# Overview

[!INCLUDE [](includes/fork-notice.md)]

The Harp StepperDriver is a stepper motor controller for four motors, each with its own quadrature encoder input and digital input.

![Harp StepperDriver PCB](./images/pcb.png)

With the StepperDriver you get:

- Four TMC2210 drivers for 4-lead bipolar stepper motors, up to 2 A per phase, with the run and hold current set per motor.
- Trapezoidal motion on every axis: absolute, relative and continuous moves accelerate and decelerate at a set acceleration.
- Homing run by the firmware against an endstop on the motor's digital input.
- Travel limits, input stops and an emergency input.
- Hardware timestamping and synchronization with other [Harp](https://harp-tech.org/articles/about.html) devices.
- [Bonsai](https://bonsai-rx.org/) integration through the `Harp.StepperDriver` package, and a Python interface in `harp-stepperdriver`.

## Getting started

Follow the [setup guide](./articles/stepperdriver-setup.md) to connect motors and power, then the examples to [configure](./articles/stepperdriver-configuration.md) and [move](./articles/stepperdriver-controlmotor.md) a motor.

## Acknowledgments

Hardware, original firmware and the Bonsai interface by [harp-tech](https://github.com/harp-tech/device.stepperdriver). Firmware 1.0 motion engine and homing by the [Allen Institute for Neural Dynamics](https://www.allenneuraldynamics.org/). Tutorials by Shawn Tan, from [harp-tech/device.stepperdriver#41](https://github.com/harp-tech/device.stepperdriver/pull/41).

[!INCLUDE [](includes/version-footer.md)]

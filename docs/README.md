# Harp StepperDriver

The Harp StepperDriver is a stepper motor controller for four motors, each with its own quadrature encoder input and digital input. This is the Allen Neural Dynamics fork of [harp-tech/device.stepperdriver](https://github.com/harp-tech/device.stepperdriver), with firmware 1.0 (trapezoidal motion and firmware homing).

## Documentation

The [device documentation](https://allenneuraldynamics.github.io/device.stepperdriver) covers setting up the device, examples for each feature, and the register reference.

## Software

The device can be used from [Bonsai](https://bonsai-rx.org/) through the `Harp.StepperDriver` package, and from Python through the `harp-stepperdriver` package in `software/python`.

## Repository layout

- `device.yml` describes the registers of the device. The firmware headers and the .NET and Python interfaces are generated from it.
- `firmware` holds the firmware of the device and its host and hardware tests.
- `hardware` holds the PCB and mechanical design files.
- `software` holds the .NET package for Bonsai and the Python package.
- `docs` holds the documentation site.

## Licensing

Each part of this repository is released under its own license. Each folder contains the license that applies to it.

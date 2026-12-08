---
uid: Harp.StepperDriver.Device
title: Registers
---

# StepperDriver device

<div class="text-secondary d-flex flex-wrap column-gap-4">
  <dl><div><dt>WhoAmI</dt><dd>1130</dd></div></dl>
  <dl><div><dt>Log files</dt><dd><code>StepperDriver_&lt;address&gt;.bin</code></dd></div></dl>
</div>

Use the [Harp device pattern](https://harp-tech.org/articles/operators.html#device-pattern) to initialize the device, log data, and send commands to and receive messages from the StepperDriver device.

:::workflow
![Harp device pattern](../workflows/stepperdriver-configuration-devicepattern.bonsai)
:::

Check out the following guides to learn how to access the device functionality with the `Harp.StepperDriver` package:

- [Configuration](../articles/stepperdriver-configuration.md)
- [Control motor](../articles/stepperdriver-controlmotor.md)
- [Homing](../articles/stepperdriver-homing.md)
- [Quick movement](../articles/stepperdriver-quickmovement.md)

## Registers

The core registers implemented by every Harp device, such as `WhoAmI` and `OperationControl`, are described in the [Device Registers and Operation specification](https://harp-tech.org/protocol/Device.html).

[!INCLUDE [](../../artifacts/docs/registers/registers.md)]

# harp-stepperdriver

The Python interface for the [Harp StepperDriver](https://allenneuraldynamics.github.io/device.stepperdriver) device. It carries the register classes for the device, the payload and enumeration types those registers use, and a `REGISTER_MAP` pairing every address with its register.

## Installation

The package is not on PyPI yet. Install it from this repository:

```text
uv add "harp-stepperdriver @ git+https://github.com/AllenNeuralDynamics/device.stepperdriver#subdirectory=software/python"
```

## Reading and writing registers

Register classes are passed to `read` and `write` on an open device transport, such as the serial transport in [Harp Python](https://harp-tech.org/python/).

```python
from harp import serial
from harp.device import stepperdriver, client

SERIAL_PORT = "/dev/ttyUSB0"  # or "COMx" in Windows, where "x" is the serial port number

with serial.open_device(client.Device, port=SERIAL_PORT) as device:
    print("device:", stepperdriver.DEVICE_NAME, "WhoAmI:", stepperdriver.WHO_AM_I)
    print("motor 0 position:", device.read(stepperdriver.Motor0AccumulatedSteps).payload)
```

`open_dataset` in `harp.data` takes this module as its second argument, and decodes recorded data through the same register classes.

## Feedback and contributing

`harp-stepperdriver` is released as open source under the MIT license. Bug reports and contributions are welcome at [the GitHub repository](https://github.com/AllenNeuralDynamics/device.stepperdriver).

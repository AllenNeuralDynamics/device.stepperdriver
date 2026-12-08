from harp.device import stepperdriver, core


def test_device_identity_matches_the_metadata():
    assert stepperdriver.DEVICE_NAME == "StepperDriver"
    assert stepperdriver.WHO_AM_I == 1130


def test_register_map_covers_the_core_and_application_registers():
    # Application registers start at address 32, so the map is only complete if
    # the core registers were merged into it as well.
    assert stepperdriver.REGISTER_MAP
    assert all(address in stepperdriver.REGISTER_MAP for address in core.REGISTER_MAP)
    assert any(address >= 32 for address in stepperdriver.REGISTER_MAP)

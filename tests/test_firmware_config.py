"""Basic source checks for the December 2 CapPad firmware. Not hardware tests."""
import pathlib
import re
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
MOUSE = (ROOT / "firmware/CapPad_C3_BLE_Mouse/CapPad_C3_BLE_Mouse.ino").read_text(encoding="utf-8")
DIAG = (ROOT / "firmware/CapPad_C3_Diagnostics/CapPad_C3_Diagnostics.ino").read_text(encoding="utf-8")


class FirmwareConfigTests(unittest.TestCase):
    def test_sensor_wiring(self):
        for name, pin in (("SDA_PIN", 3), ("SCL_PIN", 2), ("ALERT_PIN", 4)):
            self.assertRegex(MOUSE, rf"\b{name}\s*=\s*{pin}\s*;")
        self.assertRegex(MOUSE, r"\bCAP_ADDR\s*=\s*0x28\s*;")

    def test_input_mapping(self):
        for name, index in {
            "CS_LEFT_CLICK": 0, "CS_LEFT": 1, "CS_DOWN": 2,
            "CS_UP": 3, "CS_RIGHT": 4, "CS_RIGHT_CLICK": 5,
        }.items():
            self.assertRegex(MOUSE, rf"\b{name}\s*=\s*{index}\s*;")

    def test_original_automatic_operation(self):
        # Automatic arming is necessary because BLE HID does not expose a serial console.
        self.assertIn("movementArmed = true;", MOUSE)
        self.assertIn("bleMouse.isPaired()", MOUSE)
        self.assertIn("startCalibration();", MOUSE)
        self.assertNotIn("bool controlsEnabled", MOUSE)
        self.assertNotRegex(MOUSE, r"cmd == '[gGxX]'")

    def test_interrupt_handler_is_short(self):
        match = re.search(r"void IRAM_ATTR onCAPAlert\(\)\s*\{([^}]*)\}", MOUSE, re.S)
        self.assertIsNotNone(match)
        self.assertNotIn("Wire.", match.group(1))
        self.assertIn("FALLING", MOUSE)

    def test_diagnostic_wiring(self):
        for name, pin in (("PIN_SDA", 3), ("PIN_SCL", 2), ("PIN_ALERT", 4)):
            self.assertRegex(DIAG, rf"\b{name}\s*=\s*{pin}\s*;")
        self.assertRegex(DIAG, r"\bCAP1206_ADDR\s*=\s*0x28\s*;")


if __name__ == "__main__":
    unittest.main()

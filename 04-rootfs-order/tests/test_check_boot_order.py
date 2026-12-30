import json
from pathlib import Path
import unittest

from src.check_boot_order import check


def load(name):
    return json.loads(Path("fixtures", name + ".json").read_text(encoding="utf-8"))


class BootTests(unittest.TestCase):
    def test_complete(self):
        self.assertEqual(check(load("complete")), [])

    def test_early_request(self):
        self.assertEqual(check(load("early")), ["firmware requested before mount"])

    def test_builtin_can_request_after_mount(self):
        data = load("early")
        data["boot"] = ["enumerate", "probe", "mount", "request"]
        self.assertEqual(check(data), [])

    def test_missing_module(self):
        self.assertEqual(check(load("missing_module")), [
            "module must be built before assembly",
            "module missing from image",
            "expected enumeration, probe and request in order",
        ])

    def test_copied_only(self):
        self.assertEqual(check(load("copied_only")), [
            "firmware package copied but never installed",
            "firmware missing from image",
        ])

    def test_inventory_overrules_successful_recipe(self):
        data = load("complete")
        data["files"].remove("radio_module")
        self.assertEqual(check(data), ["module missing from image"])

    def test_late_retry_does_not_erase_first_request(self):
        data = load("early")
        data["boot"].append("request")
        self.assertIn("firmware requested before mount", check(data))

    def test_missing_mount(self):
        data = load("complete")
        data["boot"].remove("mount")
        self.assertIn("root never mounted", check(data))

    def test_package_installed_too_late(self):
        data = load("complete")
        data["build"][-2:] = ["seal", "install_package"]
        self.assertTrue(any("sealing" in e for e in check(data)))

    def test_retry_after_probe_cannot_hide_premature_first_request(self):
        data = load("complete")
        data["boot"] = ["enumerate", "mount", "request", "probe", "request"]
        self.assertIn("expected enumeration, probe and request in order", check(data))

    def test_another_module_does_not_satisfy_the_endpoint(self):
        data = load("complete")
        data["files"] = ["audio_module", "radio_firmware"]
        self.assertEqual(check(data), ["module missing from image"])

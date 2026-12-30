import json
import unittest
from pathlib import Path

from src.compare_release import compare


def read(name):
    return json.loads(Path("fixtures", name + ".json").read_text())


class ReleaseTests(unittest.TestCase):
    def setUp(self):
        self.base = read("base")
        self.control = read("control")
        self.add = read("add")

    def test_header_time_is_optional_noise(self):
        self.assertTrue(compare(self.base, self.control, self.add))
        self.assertFalse(compare(self.base, self.base, self.add))

    def test_reject_each_drift(self):
        for name, reason in [("upgrade", "only ruler"), ("unheld", "held"),
                             ("mixed", "overlay"), ("mismatch", "embedded")]:
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, reason):
                compare(self.base, self.control, read(name))

    def test_no_addition(self):
        with self.assertRaisesRegex(ValueError, "only ruler"):
            compare(self.base, self.control, self.control)

    def test_non_neutral_control(self):
        with self.assertRaisesRegex(ValueError, "control changed"):
            compare(self.base, self.add, self.add)

    def test_unknown_header(self):
        self.add["package"]["extra"] = True
        with self.assertRaisesRegex(ValueError, "envelope"):
            compare(self.base, self.control, self.add)

    def test_removal(self):
        manifest = json.loads(self.add["standalone"])
        del manifest["packages"]["brush"]
        self.add["standalone"] = self.add["package"]["payload"] = json.dumps(manifest)
        with self.assertRaisesRegex(ValueError, "only ruler"):
            compare(self.base, self.control, self.add)

import json
import unittest
from pathlib import Path

from src.check_properties import check


def fixture(name):
    path = Path(__file__).resolve().parents[1] / "fixtures" / (name + ".json")
    return json.loads(path.read_text(encoding="utf-8"))


class EvidenceTests(unittest.TestCase):
    def test_skip_only_the_gap(self):
        result = check(fixture("mixed"))
        self.assertIn("[['tone', 0], ['scale', 2]]", result)
        self.assertIn("skipped=1, package=guarded", result)

    def test_empty_array(self):
        data = fixture("mixed")
        data["properties"][1]["values"] = []
        self.assertIn("scale", check(data))

    def test_consecutive_gaps(self):
        data = fixture("mixed")
        data["properties"][1:1] = [{"name": "empty", "values": []}]
        self.assertIn("skipped=2", check(data))

    def test_empty_input(self):
        data = {**fixture("mixed"), "properties": [], "expected": []}
        self.assertIn("collected=[], skipped=0", check(data))

    def test_invalid_shape(self):
        data = fixture("mixed")
        data["properties"][1]["values"] = "bad"
        with self.assertRaisesRegex(ValueError, "array or null"):
            check(data)

    def test_missing_later_item(self):
        with self.assertRaisesRegex(ValueError, "output mismatch"):
            check(fixture("truncated"))

    def test_installed_package(self):
        with self.assertRaisesRegex(ValueError, "expected guarded, found baseline"):
            check(fixture("stale"))

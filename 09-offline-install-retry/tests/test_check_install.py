import json
import unittest
from pathlib import Path

from src.check_install import check


def fixture(name):
    path = Path(__file__).resolve().parents[1] / "fixtures" / (name + ".json")
    return json.loads(path.read_text(encoding="utf-8"))


class EvidenceTests(unittest.TestCase):
    def test_install_then_skip(self):
        self.assertIn("first=1, retry=0", check(fixture("normal")))

    def test_already_complete(self):
        self.assertIn("first=0, retry=0", check(fixture("repeat_only")))

    def test_failures(self):
        for case, reason in (("corrupt", "bundle verification"),
                             ("partial", "after: sample-view incomplete"),
                             ("duplicate", "retry: expected actions"),
                             ("unsynced", "packages complete.*clock pending"),
                             ("flag_only", "packages complete.*clock pending")):
            with self.subTest(case=case), self.assertRaisesRegex(ValueError, reason):
                check(fixture(case))

    def test_preconditions_and_audit(self):
        for field, value, reason in (
            ("target_ok", False, "wrong installation target"),
            ("applied", ["sample-view", "sample-clock"], "expected actions"),
            ("applied", ["sample-view"] * 2, "expected actions"),
            ("retry", {}, "retry: incomplete"),
            ("holds_after", [], "after: package holds"),
            ("holds_retry", [], "retry: package holds"),
            ("explicit_save", False, "explicit save missing"),
            ("synchronized", False, "unsafe explicit save"),
            ("server_selected", False, "unsafe explicit save"),
        ):
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, reason):
                check({**fixture("normal"), field: value})

    def test_partial_before_needs_review(self):
        data = fixture("normal")
        data["before"]["sample-view"] = "partial"
        with self.assertRaisesRegex(ValueError, "unresolved initial state"):
            check(data)

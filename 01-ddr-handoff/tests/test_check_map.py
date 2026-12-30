import json
from pathlib import Path
import unittest

from src.check_map import check, covered


def load(name):
    return json.loads(Path("fixtures", name + ".json").read_text(encoding="utf-8"))


class HandoffTests(unittest.TestCase):
    def test_exact_end(self):
        self.assertEqual(check(load("handoff")), [])

    def test_first_excluded_block(self):
        self.assertEqual(check(load("overrun")), [
            "request [19, 21) outside declared map",
            "request [19, 21) outside accessible map",
        ])

    def test_phantom_bank(self):
        errors = check(load("phantom"))
        self.assertIn("request [20, 22) outside accessible map", errors)
        self.assertTrue(any("inaccessible blocks" in e for e in errors))

    def test_loss_even_when_requests_fit(self):
        self.assertEqual(check(load("excluded")), [
            "usable bank [12, 20) partly or fully excluded"
        ])

    def test_changing_only_writer(self):
        for name in ("handoff", "phantom"):
            data = load(name)
            before = check(data)
            data["writer_loader"] = "replacement"
            self.assertEqual(check(data), before)

    def test_union_and_gap(self):
        self.assertTrue(covered([1, 6], [[4, 6], [0, 3], [2, 4]]))
        self.assertFalse(covered([1, 6], [[0, 3], [4, 6]]))

    def test_invalid_request(self):
        for requests in ([], [[2, 2]], [[4, 2]], [[-1, 1]]):
            with self.assertRaises(ValueError):
                check(dict(load("handoff"), requests=requests))

    def test_removing_one_phantom_moves_the_failure(self):
        data = load("two_phantoms")
        for top in (36, 28):
            data["requests"] = [[top - 1, top]]
            self.assertIn(f"request [{top - 1}, {top}) outside accessible map", check(data))
            data["declared"].pop()
        data["requests"] = [[19, 20]]
        self.assertEqual(check(data), [])

from pathlib import Path
import unittest

from src.check_route import check, read_inputs


def load(wiring="wiring", tree="tree"):
    return read_inputs(Path("fixtures", wiring + ".csv"), Path("fixtures", tree + ".json"))


class RoutingTests(unittest.TestCase):
    def test_crossed_numbers(self):
        routes, errors = check(*load())
        self.assertEqual(errors, [])
        self.assertEqual(routes, [
            "wired -> lane-2 -> north -> port-1 (reset amber)",
            "radio -> lane-1 -> south -> port-2 (reset teal)",
        ])

    def test_matching_numbers_misroute_reset(self):
        _, errors = check(*load(tree="same_numbers"))
        self.assertIn("wired on lane-2: port-2 reset teal, expected amber", errors)
        self.assertEqual(len(errors), 2)

    def test_exclusive_lane(self):
        _, errors = check(*load(wiring="shared"))
        self.assertIn("lane-2 shared by wired and radio", errors)

    def test_disabled_path(self):
        wiring, tree = load()
        tree["controllers"]["port-1"]["enabled"] = False
        self.assertEqual(check(wiring, tree)[1], ["wired on lane-2: 0 active paths"])

    def test_multiple_active_paths(self):
        wiring, tree = load()
        tree["controllers"]["other"] = dict(tree["controllers"]["port-1"])
        self.assertEqual(check(wiring, tree)[1], ["wired on lane-2: 2 active paths"])

    def test_missing_phy(self):
        wiring, tree = load()
        del tree["phys"]["north"]
        self.assertIn("port-1 references unknown PHY north", check(wiring, tree)[1])

    def test_empty_wiring(self):
        self.assertEqual(check([], {})[1], ["no endpoints"])

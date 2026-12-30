import unittest
from pathlib import Path

from src.check_samples import summarize


def read(name):
    return Path("fixtures", name + ".csv").read_text().splitlines()


class SampleTests(unittest.TestCase):
    def test_repeats_transition_zero_gap_partial(self):
        self.assertEqual(summarize(read("samples")), (12, 6, 15, 50, 1, 1, 1))

    def test_observed_zero_counts(self):
        self.assertEqual(summarize(read("complete")), (9, 2, 20, 20, 0, 0, 0))

    def test_independent_read_schedules(self):
        rows = read("samples")
        other = rows[:2] + rows[3:] + rows[-1:] * 2
        self.assertEqual(summarize(other)[:4], summarize(rows)[:4])
        self.assertEqual(summarize(other)[4], 2)

    def test_missing_time_is_unknown(self):
        rows = read("complete")[:2] + ["3,20,30,10,0,0,0"]
        self.assertEqual(summarize(rows)[:4], (9, 2, 20, 30))

    def test_refusal_reasons(self):
        for name, reason in [("conflict", "conflicting"), ("empty", "no valid"),
                             ("overlap", "overlap")]:
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, reason):
                summarize(read(name))

    def test_malformed_or_missing_window(self):
        for row in ["2,10,20,11,0,0,1", "2,10,10,0,0,0,1", "2,10,20,1,0,-1,0",
                    "3,10,20,10,0,0,1", "0,10,20,10,0,0,1", "2,10,20,1,2,0,0"]:
            with self.subTest(row=row), self.assertRaises(ValueError):
                summarize(read("complete")[:2] + [row])

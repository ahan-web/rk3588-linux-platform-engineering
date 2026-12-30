import json
import unittest
from pathlib import Path

from src.select_capture import select


def read(name):
    return json.loads(Path("fixtures", name + ".json").read_text())


class CaptureTests(unittest.TestCase):
    def setUp(self):
        self.graph = read("graph")
        self.frame = read("frame")

    def test_node_can_move(self):
        self.assertEqual(select(self.graph, self.frame), 41)
        self.assertEqual(select(read("renumbered"), self.frame), 53)

    def test_refusal_reasons(self):
        for name, reason in [("broken", "sensor link"), ("duplicate", "ambiguous"),
                             ("unsupported", "output format"), ("conflict", "profile")]:
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, reason):
                select(read(name), self.frame)

    def test_disconnected_main(self):
        self.graph["links"][1][2] = False
        with self.assertRaisesRegex(ValueError, "main link"):
            select(self.graph, self.frame)

    def test_filter_before_counting(self):
        graph = read("duplicate")
        graph["outputs"][1]["format"] = "RGB"
        self.assertEqual(select(graph, self.frame), 41)

    def test_exact_stride_and_invalid_layout(self):
        self.assertEqual(select(self.graph, dict(self.frame, width=4)), 41)
        for key, value in [("width", 5), ("height", 0), ("stride", 5),
                           ("format", "RGB"), ("release", "early"), ("range", "limited"),
                           ("clock", "other"), ("id", -1), ("timestamp", -1)]:
            with self.subTest(key=key), self.assertRaises(ValueError):
                select(self.graph, dict(self.frame, **{key: value}))

    def test_byte_boundary(self):
        self.frame["grid"][0][0] = 256
        with self.assertRaisesRegex(ValueError, "byte"):
            select(self.graph, self.frame)

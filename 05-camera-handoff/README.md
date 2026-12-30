# Which Video Node Feeds the Detector?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

The SDK supplied the camera driver, input and image processing support, and tuning assets. Integration involved checking power settings against the device tree, tracing links and configuring the display path. This new host exercise turns those manual checks into a proposed selection rule.

## Reading order

1. Trace the enabled triples in [the graph](fixtures/graph.json) and inspect [the frame](fixtures/frame.json).
2. Read [the decision](ADR.md), then follow [the selector](src/select_capture.py) and [tests](tests/test_capture.py).

The two-hop model requires sensor to ISP and ISP to output links. Exactly one linked main output must match the requested Y8 format. The sole tuning profile must be grid-day in the overlay. Profile labels stand in for file contents.

In frame.json, id identifies the frame and timestamp uses the clock named in clock (monotonic microseconds). Width and height count visible pixels. Each row of grid contains stride bytes, including right padding. Format Y8 means one byte per pixel here, with full range from 0 to 255. The release rule after-last-read means the producer may reuse the buffer only after the final reader is done.

## Build and run

Use Python 3.8 or later from this directory. Only the standard library is required. No build step is needed. All inputs are synthetic.

```sh
python3 -B src/select_capture.py fixtures/graph.json fixtures/frame.json
python3 -B src/select_capture.py fixtures/renumbered.json fixtures/frame.json
python3 -B -m unittest discover -s tests -v
```

Run these negative cases individually. Each should exit with a nonzero status.

```sh
python3 -B src/select_capture.py fixtures/broken.json fixtures/frame.json
python3 -B src/select_capture.py fixtures/duplicate.json fixtures/frame.json
python3 -B src/select_capture.py fixtures/unsupported.json fixtures/frame.json
python3 -B src/select_capture.py fixtures/conflict.json fixtures/frame.json
```

## Expected results

Both positive commands exit 0 and select main, first node 41 and then 53, for frame 7. Broken lacks the sensor link. Duplicate has two compatible main outputs. Unsupported advertises RGB on the main path. Conflict adds a second, different tuning copy. Tests also exercise exact stride and padded rows.

## Where the analogy ends

The selector assumes unique node labels and a fixed topology. The frame describes a proposed handoff. No buffer changes hands here. Real continuity, exposure, color and tuning effectiveness need live checks. Model input conversion and coordinate mapping belong downstream.

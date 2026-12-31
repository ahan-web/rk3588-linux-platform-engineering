# Which Video Node Feeds the Detector?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## C11 host exercise

The C selector follows enabled links and filters main outputs by format before counting matches. It checks the overlay and the frame contract before returning a node. Each Y8 row has an independent sample count, so the checker can reject short rows and values outside 0–255, including padding.

[Source](src/select_capture.c) · [Types](src/select_capture.h) · [Tests](tests/test_capture.c)

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. This lab requires exact-width 64-bit integers. C uses typed records for the synthetic inputs. Python reads the fixture files directly.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-05-camera-handoff.XXXXXX")
  trap 'rm -f "$out/demo" "$out/tests" && rmdir "$out"' EXIT
  trap 'exit 1' HUP INT TERM
  cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/demo"
  "$out/demo"
  status=0
  "$out/demo" --fault || status=$?
  test "$status" -eq 1
  cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/tests"
  "$out/tests"
)
```

The demo and tests exit 0. The block checks that `--fault` exits 1.

Expect `main node=41 frame=7 release=after-last-read`. The fault disables the sensor link. The tests cover all six Python graphs with the same frame, including the move to node 53. C also rejects negative node numbers. Python assumes valid node labels. Rows are borrowed only during the call. A release label cannot prove that live readers have finished. C returns 1 on rejection where the Python CLI returns 2.

---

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

# When the NIC Says the Checksum Is Good

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## C11 host exercise

A recovered retry can coexist with a bad first receive. The C classifier keeps the verdicts, both byte comparisons and the retry separate. It combines issue flags across rows so a later clean receive cannot clear a failure.

[Source](src/classify_rx.c) · [Types](src/classify_rx.h) · [Tests](tests/test_rx.c)

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. C uses typed records for the synthetic inputs. Python reads the fixture files directly.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-03-rx-integrity.XXXXXX")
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

Expect clean checks for alpha. The fault reports a NIC/recheck mismatch for beta alongside `retry=recovered`. The tests cover the five Python CSV cases and missing or unknown fields. These are supplied observations. The host neither opens a network interface nor computes packet checksums.

## Reading order

Read [events.csv](fixtures/events.csv) as one synthetic record per initial receive attempt. Compare the NIC verdict with an independent check of the original bytes. Then inspect original versus immediate copy and copy versus later buffer. A retry has its own outcome.

Hold board, session, transfer script, payload, direction, driver and observation points fixed in a controlled comparison. Change only receive checksum offload. Separate instrumented runs from the ordinary driver comparison.

Follow [the checker](src/classify_rx.py), then [the tests](tests/test_classify_rx.py). [The decision record](ADR.md) explains the board work behind this new synthetic exercise.

## Build and run

Use Python 3.8 or later from this folder. The standard library is sufficient. Run each line separately. The first fixture command should exit 0 and each subsequent fixture command should exit 1. The last command runs the test suite and should exit 0.

```sh
python3 -B src/classify_rx.py fixtures/events.csv
python3 -B src/classify_rx.py fixtures/disagree.csv
python3 -B src/classify_rx.py fixtures/changed.csv
python3 -B src/classify_rx.py fixtures/incomplete.csv
python3 -B src/classify_rx.py fixtures/unmarked.csv
python3 -B -m unittest discover -s tests -v
```

## Expected results

| Input | Verdict | Reason |
| --- | --- | --- |
| events | Accept | Both verdicts are good and both comparisons match. |
| disagree | Reject | NIC good, recheck bad, even with a recovered retry. |
| changed | Reject | Bytes changed after the copy and the retry failed. |
| incomplete | Reject | Missing recheck leaves insufficient evidence. |
| unmarked | Reject | Clean bytes cannot test a NIC verdict that was never reported. |

Each check uses good or bad, each byte comparison uses same or different, and retry uses none, recovered or failed. Missing or unrecognized observation values cannot clear a row. A failed retry is an additional issue. A later clean row cannot clear an earlier issue.

## Where the analogy ends

The CSV supplies verdicts without packet contents. This classifier cannot calculate packet checksums, establish DMA timing, estimate failure rates or measure CPU cost. On the target, confirm the live policy separately from full payload integrity after restart and power cycling.

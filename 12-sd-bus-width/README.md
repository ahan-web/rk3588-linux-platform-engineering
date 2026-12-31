# When SD Bus Width Changes CRC Errors

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## C11 lab · Audit a transfer matrix

[Source](src/matrix.c) · [Types](src/matrix.h) · [Tests](tests/test_matrix.c)

A cell needs a row even if the card was never tested. Follow the four observations in order. Once a stage fails or has no observation, all later stages must be empty.

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. Python reads the fixture files directly. C uses equivalent records in memory and needs no interpreter.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-12-sd-bus-width.XXXXXX")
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

The demo accepts the record with `passed=2, failed=4, untested=2, incomplete=0` (exit 0). A write after a read CRC error produces `row 0: write recorded after stop` (exit 1). The tests cover the counts and both rejection reasons from all three Python fixtures. C models two card labels, two widths and two clocks. It performs no device I/O. The test binary exits 0 silently when all checks pass.

## Reading order

Read the rows for one fictional card in `matrix.json` before comparing cards. Both clock labels occur at each width. A row records command, read, write and hash in order. Null means no observation. Stop at the first failure or gap. A missing first stage means untested, while a missing later stage after success means incomplete. Every cell must have a row, including untested cells.

Read [the decision](ADR.md), then compare [the checker](src/check_sd_matrix.py) with [the tests](tests/test_check_sd_matrix.py).

## Build and run

Use Python 3.8 or later from this directory. No build or extra packages are needed. Run each command separately. All inputs are synthetic.

```sh
python3 -B src/check_sd_matrix.py fixtures/matrix.json
python3 -B src/check_sd_matrix.py fixtures/unsafe_write.json
python3 -B src/check_sd_matrix.py fixtures/false_pass.json
python3 -B -m unittest discover -s tests -v
```

## Expected results

| Fixture | Exit | Evidence |
| --- | --- | --- |
| [matrix](fixtures/matrix.json) | 0 | The record is consistent. Two passed, four failed, two untested and none incomplete. |
| [unsafe_write](fixtures/unsafe_write.json) | 1 | The amber wide lower row records a write after a read CRC failure. |
| [false_pass](fixtures/false_pass.json) | 1 | The amber narrow higher row claims success without observations. |

The test suite should exit with zero. A nonzero fixture result includes the reason on standard error.

## Where the analogy ends

The existing host driver and device tree exposed the bus settings. On the board, command responses and read integrity diverged. Narrower operation provided a workaround. A faster narrow condition remained open.

The newly constructed table checks the consistency of evidence. It cannot perform I/O, verify negotiated settings, measure signal quality or locate a physical fault. A zero exit applies to the record, even when some transfers failed.

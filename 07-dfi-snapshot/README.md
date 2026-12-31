# Measuring DDR Activity on RK3588

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## C11 lab · Count each snapshot once

[Source](src/intervals.c) · [Types](src/intervals.h) · [Tests](tests/test_intervals.c)

A reread must agree on every field. A transition or an observation with no valid ticks adds no coverage. Inspect the last row to see why its raw counts need no rescaling.

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. This lab requires exact-width 64-bit integers. Python reads the fixture files directly. C uses equivalent records in memory and needs no interpreter.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-07-dfi-snapshot.XXXXXX")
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

The demo exits 0 with `A=12 B=6`, `coverage=15/50 (30.0%)` and `unknown=35`. Changing A on the reread gives `conflicting reread` and exit 1. The tests compare totals and rejection reasons for typed equivalents of all five Python CSV cases. C uses signed 64-bit input fields and checks unsigned 64-bit sums for overflow. The Python CLI uses exit 2 for invalid traces. Neither exercise measures bandwidth. The test binary exits 0 silently when all checks pass.

---

An existing DMC policy used DFI counters for memory frequency decisions. The integration copied per-channel readings at the existing collection point and exposed a read-only snapshot. This new host example checks accounting on a fictional two-channel trace.

## Reading order

1. Inspect [the sample timeline](fixtures/samples.csv) and [the sampling decision](ADR.md).
2. Follow [the aggregator](src/check_samples.py) and [the accounting tests](tests/test_samples.py).

Each row describes a producer sequence number, start tick inclusive, end tick exclusive, valid duration in ticks, a transition flag and two raw counts. Counts on a stable row already cover just its valid portion. These are interval counts, never cumulative registers.

Count an increasing sequence once. Ignore identical rereads. Reject a changed reread or overlapping windows. A skipped sequence needs a visible gap. Exclude transition rows entirely, then exclude zero-duration observations even when their counters are positive. A stable observation with positive duration and zero counts still contributes time. Coverage divides accepted ticks by elapsed ticks from the first start through the last end. All uncovered time remains unknown.

## Build and run

Use Python 3.8 or later from this directory. Only the standard library is required. No build step is needed. All inputs are synthetic.

```sh
python3 -B src/check_samples.py fixtures/samples.csv
python3 -B src/check_samples.py fixtures/complete.csv
python3 -B -m unittest discover -s tests -v
```

Run these negative cases individually. Each should exit with a nonzero status.

```sh
python3 -B src/check_samples.py fixtures/conflict.csv
python3 -B src/check_samples.py fixtures/overlap.csv
python3 -B src/check_samples.py fixtures/empty.csv
```

## Expected results

Both positive runs exit 0. Samples reports raw A=12 B=6 coverage=15/50 (30.0%) unknown=35 repeats=1 transitions=1 zero=1. Complete gives A=9 B=2 with 20/20 ticks covered. Conflict changes a reread, overlap reuses part of a previous interval and empty has no valid observation.

## Where the analogy ends

The tests replay different reread schedules on the same synthetic trace. They cannot verify consistency between concurrent kernel readers. The trace assumes one producer epoch and comparable ticks. Coverage applies only inside the supplied span. This exercise cannot test hardware interference, counter semantics or timing accuracy. Raw counts describe system activity. Neither these counts nor a busiest-channel ratio supplies a calibrated bandwidth or device attribution.

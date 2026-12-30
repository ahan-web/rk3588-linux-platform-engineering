# Measuring DDR Activity on RK3588

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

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

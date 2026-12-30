# Measuring DDR Activity on RK3588

## Context

The existing load query could restart counters used by the memory controller policy. A second reader needed per-channel evidence while camera and inference work overlapped. The busiest channel alone lost information.

## Decision Drivers

Preserve collection ownership, let readers identify the same snapshot and quantify how much elapsed time has trustworthy observations.

## Considered Options

- Use the standard performance counter interface. The kernel in use did not expose this block through it.
- Polling the counters directly is simple but can divide a measurement window unexpectedly.
- Copying at the existing read point shares one observation between readers but can leave them with stale records.
- Adding a timer offers another cadence but introduces work and needs its own interference study.

## Decision and rationale

Use the existing producer and publish its sequence, validity, transition state and raw readings together. Reconcile independent readers by sequence. Treat a timer experiment separately because it changes collection conditions. The host model uses explicit intervals to demonstrate coverage.

## Consequences

Readers can detect duplicates without restarting the hardware. They must track missed intervals, and matching totals can still cover little time. Revisit validity and aggregation if frequency policy, counter layout or memory configuration changes.

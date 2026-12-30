# When SD Bus Width Changes CRC Errors

## Context

A card could respond to commands on an RK3588 system yet fail the first data read with a CRC error. A usable temporary storage path was needed while the physical cause remained uncertain. Writes had to stop when read integrity was in doubt.

## Decision Drivers

Separate detection from useful transfer. Compare width at a common clock and clock at a common width. Preserve missing evidence and keep the cost of a narrower path visible.

## Considered Options

- Lower the clock at the original width. This retains the data lanes but left read failures in the tested conditions.
- Reduce the width at a lower clock. This recovered verified transfers on the cards tried. It reduces potential throughput and leaves the wider mode unresolved.
- Suspend storage use until electrical checks finish. This avoids reliance on a workaround but delays all work requiring the card. It is a retrospective option.

## Decision and rationale

Use the narrower configuration provisionally. Compare cards. Reading the driver suggested that width could also change the voltage negotiation, so inspect the selected voltage and timing at both widths. They matched, which left width as the known difference. Require successful reads before writes and check the resulting data. Leave the higher clock at the narrower width open. The pattern weakens a voltage negotiation explanation without identifying a faulty line.

In the synthetic table a failed transfer can be reported correctly. Reject rows that contradict their observations or imply work after a stop.

## Consequences

Storage is usable under limited conditions, with less bandwidth headroom. Complete the missing comparison and check continuity and waveforms on the additional lines before deciding whether to return to the wider bus. Retest integrity at the intended settings.

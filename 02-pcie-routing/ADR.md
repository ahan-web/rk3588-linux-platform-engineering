# Which PCIe Controller Owns This Lane?

## Context

The RK3588 SDK supplied PCIe drivers and a reference device tree. On a custom layout, a known reset signal still left the controller path uncertain. The goal was to establish which link the experiment exercised.

## Decision Drivers

Use independent evidence for wiring and software selection. Avoid treating repeated observations on the wrong path as evidence against a component.

## Considered Options

- Continue with electrical measurements. This was the plan when the wired investigation was paused. It could expose power, clock or reset faults, but a quiet signal on an unintended path would be ambiguous.
- Trace the route before probing. Comparing the physical mux, controller documentation, PHY reference and pin control costs time and requires matching revisions. It narrows the target for measurements.

## Decision and rationale

Work on the wireless endpoint showed that it belonged to the controller used in the wired trials. The project corrected the enabled controller after reconciling the route. Link establishment and basic wired communication followed. The wireless endpoint was enumerated separately. The table join here is a new review exercise, independent of the device tree changes.

## Consequences

Earlier attempts on another route lose their value as component tests. Some trials also used a reset assignment from a schematic revision that did not match the board. Restoring the correct reset pin alone left the symptom unchanged because the wrong controller was still active. Keep a mapping review with each layout change and confirm the running configuration. If the intended path still fails to train, return to electrical measurement on that path.

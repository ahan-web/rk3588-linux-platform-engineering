# Which Video Node Feeds the Detector?

## Context

The sensor could respond while the graph still lacked a link. The camera had been attached after startup, and rebinding its driver restored identification without completing the graph. A later boot with the camera connected before power up exposed a working main path. A node number can depend on which video devices a configuration registers, so it cannot identify an output by itself. A demo needed a known path and a future selector would need to handle ambiguity.

## Decision Drivers

Keep the demo understandable, avoid arbitrary selection when nodes move and make the point of buffer reuse explicit.

## Considered Options

- A verified node number keeps setup simple but needs another manual check on each configuration.
- Picking the first compatible format handles renumbering cheaply but a preview could have the same format.
- Filtering by active route, role and format explains the choice but needs an accurate topology description.

## Decision and rationale

The integration used a manually verified node. For the synthetic exercise choose the third option and stop unless one candidate remains. Check tuning placement separately because a correct route cannot identify which copy was packaged. The integration kept one editable copy in the image overlay after an earlier source copy proved to have no path into the root filesystem.

## Consequences

The exercise tolerates renumbering and rejects ambiguous paths. Maintaining the graph model and the frame contract costs work. Revisit the rules when sensors, processing stages, pixel formats or output roles change.

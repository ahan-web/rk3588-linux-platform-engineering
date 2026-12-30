# Testing a Modified Linux Kernel Without Replacing the Installed Image

## Context

A temporary kernel carrying instrumentation had to run while keeping the installed image and persistent boot settings intact. Transfer could stop before the target received the image. A normal boot afterwards would leave execution uncertain.

## Decision Drivers

Minimize persistent changes, distinguish boot source from kernel identity and verify service recovery independently of stored image equality.

## Considered Options

- Replacing the installed image simplifies repeated starts but increases recovery work if the candidate fails.
- A one-time RAM boot preserves the installed boot path but requires a working transfer route and independent runtime evidence.
- A host-only record replay catches mistakes in verdict logic cheaply but cannot exercise the kernel.

## Decision and rationale

The board trial used existing RAM boot support. Require evidence of the running trial as well as a separate comparison after returning to the installed path. Use record replay here to test how those two conclusions can diverge.

## Consequences

A failed transfer stays visible even after successful recovery. Each trial requires a baseline inventory, console evidence and a post-run comparison. Reassess feasibility when memory placement, image layout or boot policy changes.

# Why Did the Kernel Panic After a Successful Flash?

## Context

An RK3588 object detection system needed to boot with its usable memory available. The SDK supplied initialization binaries, a flashing tool and U-Boot. Its defaults could not establish which artifact ran after reset or which memory population it covered.

## Decision Drivers

Preserve recoverability during diagnosis and reclaim usable capacity without carrying a permanent change to bank reporting.

## Considered Options

- Temporarily suppress the suspect bank. This helped isolate startup on an earlier board but could also hide healthy memory.
- Select an initialization loader per memory configuration. This keeps normal bank reporting and adds a packaging obligation for every image.
- In retrospect, a conservative fixed map would simplify boot qualification for one layout. It would need a new review for every population and could silently strand memory.

## Decision and rationale

Use a dedicated loader configuration with the selected SDK binary and the scan option disabled. The earlier work included reversing a temporary exclusion after checking the new bank. A later board already had ordinary U-Boot behavior. Replacing the stored loader there addressed the handoff at its source. The interval checker is a new teaching example.

## Consequences

Capacity could be checked with stock bank reporting. The cost is tracking the loader actually stored alongside the one used during flashing. Repeat both identity checks and compare maps after a memory layout or SDK change. Require sustained access testing before claiming broader stability.

# Why Did the Kernel Panic After a Successful Flash?

## Context

An RK3588 object detection system needed to boot with its usable memory available. The SDK supplied initialization binaries, a flashing tool and U-Boot. Its defaults could not establish which artifact ran after reset or which memory population it covered.

## Decision Drivers

Preserve recoverability during diagnosis and reclaim usable capacity without carrying a permanent change to bank reporting.

## Considered Options

- Filter suspect banks in the bootloader. On an earlier board, a fixed address threshold would have removed valid memory from a fuller configuration. Removing one bank moved the panic to the next. Removing every upper bank let Linux boot, but the filter would hide usable memory once a loader described it correctly.
- Select an initialization loader per memory configuration. The parameter listings of the supplied binaries looked alike while their code differed, so the choice needed a board test. This keeps normal bank reporting and adds a packaging obligation for every image.
- Limit Linux to the lower memory range. This served as a diagnostic and showed that the kernel and root filesystem worked there. As a lasting setting it would strand memory and need a review for every population.

## Decision and rationale

Use a dedicated loader configuration with the selected SDK binary and the scan option disabled. With the filter installed, a successful boot could not qualify a new binary. The bank list was therefore read at the bootloader prompt before the filter ran. The earlier work then reversed the filter after checking the new bank. A later board already had ordinary U-Boot behavior. Replacing the stored loader there addressed the handoff at its source. The interval checker is a new teaching example.

## Consequences

Capacity could be checked with stock bank reporting. The cost is tracking the loader actually stored alongside the one used during flashing. A later image still carried the default loader until the selection moved into the build configuration. Repeat both identity checks and compare maps after a memory layout or SDK change. Require sustained access testing before claiming broader stability.

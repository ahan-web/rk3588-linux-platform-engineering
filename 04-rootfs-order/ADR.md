# Why Was the Firmware Missing from a Complete Image?

## Context

An RK3588 object detection application needed a different user space while existing kernel and device tree integration remained useful. The SDK provided a root filesystem builder and existing wireless driver and firmware mechanisms. Enumeration could succeed even when the driver or its firmware was unavailable.

## Decision Drivers

Limit board requalification while making the assembled image independently bootable. Check that each artifact ships and is readable when first needed.

## Considered Options

- Adopt a whole distribution image. Its package set could reduce user space assembly work. A kernel change would reopen board validation.
- Replace the root filesystem while retaining the validated kernel and device tree. This narrows the change and puts module packaging and firmware availability under project control.
- Keep the wireless driver built in and make its firmware available before the root mount. Embedding the firmware would require a kernel rebuild for every update. An early filesystem would change the boot flow and add another copy to maintain. Both were considered alongside the modular driver.

## Decision and rationale

Keep the kernel and device tree, change user space and manage assembly explicitly. On the earlier board the driver had been built in to avoid managing its place in the module loading sequence, and that made its firmware request too early. Modular loading moved the request late enough. On a later board the module step had not run, and assembly warned about it and continued. A manual recovery confirmed the diagnosis. The build now creates modules before assembly and stops on that warning. The JSON checker is a new illustration of these dependencies.

## Consequences

The narrower change preserved board integration but added inventory and boot checks. Manual recovery alone cannot qualify an image. A later build completed without the warning, but checking the image for the required module remains a separate step. Revisit early firmware delivery if the device becomes a prerequisite for mounting root. Recheck automatic loading and traffic after kernel or package changes.

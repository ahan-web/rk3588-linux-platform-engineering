# Why Was the Firmware Missing from a Complete Image?

## Context

An RK3588 object detection application needed a different user space while existing kernel and device tree integration remained useful. The SDK provided a root filesystem builder and existing wireless driver and firmware mechanisms. Enumeration could succeed even when the driver or its firmware was unavailable.

## Decision Drivers

Limit board requalification while making the assembled image independently bootable. Check that each artifact ships and is readable when first needed.

## Considered Options

- Adopt a whole distribution image. Its package set could reduce user space assembly work. A kernel change would reopen board validation.
- Replace the root filesystem while retaining the validated kernel and device tree. This narrows the change and puts module packaging and firmware availability under project control.
- In retrospect, include firmware in an early filesystem. It could serve a pre-mount consumer at the cost of maintaining an additional copy and update path.

## Decision and rationale

Keep the kernel and device tree, change user space and manage assembly explicitly. On the earlier board modular loading moved the request late enough. A later missing module required a manual recovery. Separate build logic put module creation before assembly and treated missing module warnings as failures. The JSON checker is a new illustration of these dependencies.

## Consequences

The narrower change preserved board integration but added inventory and boot checks. Manual recovery alone cannot qualify an image or establish which builds inherited automation. Revisit early firmware delivery if the device becomes a prerequisite for mounting root. Recheck automatic loading and traffic after kernel or package changes.

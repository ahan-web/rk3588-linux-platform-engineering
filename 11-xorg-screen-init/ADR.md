# Debugging an Xorg Initialization Conflict

## Context

Xorg exited during screen initialization on an RK3588 system intended to display object detection output. The failure reproduced with a distribution build. A debugger pointed to an access through an unavailable property array. The fix also needed to survive the next image build.

## Decision Drivers

Keep usable output properties available. Limit the local patch and check whether the image builder actually installs it with its required libraries.

## Considered Options

- Disable acceleration. This reversible change was meant to isolate a variable, but it was left in place during the first comparison of the two builds. The vendor build failed again after the original setting was restored.
- Skip the individual entry with unavailable storage. This protects the observed access and preserves subsequent entries. A local patch needs maintenance, and a skipped property could matter to a display.
- Reject the entire list on the first gap. The policy is simple and exposes missing information. It also discards later usable entries. This is a design alternative only.

## Decision and rationale

Guard the affected user space access. Rebuild the package and correct dependency handling during image assembly. The first image rebuilt after the fix still contained the stock package because the guarded one could not be installed before a library that a later stage supplied. Install both in one step. Compare the build record with the installed package in the final image. Separately verify startup, display and input after reboot.

The synthetic regression puts a valid zero before the gap and another usable entry after it. This catches both filtering by value and accidentally ending the loop early.

## Consequences

The focused change recovered startup while keeping the existing display stack. Maintaining a local build adds review work at distribution upgrades. If a new upstream build handles the case, repeat the failing input and image checks without the patch. Revisit skipping if the missing property proves mandatory.

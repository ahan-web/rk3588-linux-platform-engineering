# Designing a Restartable Offline Linux Installer

## Context

An already deployed RK3588 object detection system needs a small offline update. A retry must preserve unrelated package holds. Network time can remain unavailable after the requested software is present.

## Decision Drivers

The operator needs to know whether another invocation will change the machine. A partially configured package needs attention, and saving an unverified clock reading could preserve a poor starting point.

## Considered Options

- Rebuild and rewrite the image. A known baseline simplifies comparison. This was ruled out at the start because rewriting an installed system would take far longer than the small addition justified. It would also require a migration of local state.
- Add the step to the existing deployment tool. This keeps one run per device but changes a working tool and requires testing it again.
- Apply only verified missing packages. The change is small and an ordinary retry can skip completed work. This requires a trustworthy package inventory on every invocation.
- Reapply every package on each invocation. This simplifies selection but can repeat package script side effects even when the installed set is correct.

## Decision and rationale

Use the restricted update in a separate tool. Each device needs one more run, and either job can be retried without repeating the other. Check the target and bundle before acting. Accept only complete installed states for skips, verify holds afterward and revisit unresolved states separately. Redirect the first time save made by the package script. If no saved value exists before synchronization, store the build time of the verified image as a floor and mark the explicit save as pending. Require both the system flag and a selected time server before that save. The package's regular saves after installation remain unconditional.

The host exercise models two successive action lists. It reports incomplete service readiness separately in the error text so a deferred save cannot be mistaken for an installation failure.

## Consequences

Retries avoid unnecessary writes at the cost of collecting fresh state. Escalate an inconsistent database or a partial package for recovery review. Reconsider a full image when the required changes extend beyond the approved set. Completing the pending save on a synchronized clock has not been confirmed on the board. A power interruption during installation needs a dedicated recovery test before promising automatic resumption.

# Designing a Restartable Offline Linux Installer

## Context

An already deployed RK3588 object detection system needs a small offline update. A retry must preserve unrelated package holds. Network time can remain unavailable after the requested software is present.

## Decision Drivers

The operator needs to know whether another invocation will change the machine. A partially configured package needs attention, and saving an unverified clock reading could preserve a poor starting point.

## Considered Options

- Rebuild and rewrite the image. A known baseline simplifies comparison. Preserving local state would require a migration and a wider verification pass. This was a retrospective alternative.
- Apply only verified missing packages. The change is small and an ordinary retry can skip completed work. This requires a trustworthy package inventory on every invocation.
- Reapply every package on each invocation. This simplifies selection but can repeat package script side effects even when the installed set is correct.

## Decision and rationale

Use the restricted update. Check the target and bundle before acting. Accept only complete installed states for skips, verify holds afterward and revisit unresolved states separately. Defer the installer's own time save until synchronization is observed. Package scripts can independently save time.

The host exercise models two successive action lists. It reports incomplete service readiness separately in the error text so a deferred save cannot be mistaken for an installation failure.

## Consequences

Retries avoid unnecessary writes at the cost of collecting fresh state. Escalate an inconsistent database or a partial package for recovery review. Reconsider a full image when the required changes extend beyond the approved set. A power interruption during installation needs a dedicated recovery test before promising automatic resumption.

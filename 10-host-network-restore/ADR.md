# Restoring the Host Network After Device Provisioning

## Context

Provisioning an RK3588 object detection device can leave the workstation with a temporary network configuration. A successful device installation says little about whether the operator can resume work. A separate recovery path may encounter state left by another job.

## Decision Drivers

Preserve the unrelated adapter. Restore the intended address policy while allowing DHCP to renew the lease. Prevent two cleanup paths from applying the same saved state or interrupting a running job.

## Considered Options

- Never change the host network. This was the first rule after a temporary address disabled DHCP on a development workstation. It leaves every operator to make and undo the change by hand.
- Use an exit handler alone. Local state is easy to manage during normal completion. If the process disappears, the next invocation lacks the context to repair the change.
- Share a recovery record and a lock. A later invocation can inspect ownership and coordinate cleanup. It must distinguish stale records from active work and validate the adapter.
- Restore a fixed address snapshot. Straight comparison makes drift obvious on a fixed network. A previously leased address may no longer belong to the host.

## Decision and rationale

Let a provisioning tool change one dedicated adapter, provided that another default route remains, and record the original state first. Integrate the installer with the existing shared recovery path. Use ownership checks and serialization to protect cleanup, then compare the resulting policies and the untouched adapter. Require a lease for the dynamic adapter in this scenario. Report device completion independently.

The exercise narrows this design to one cleanup history with a stopped owner. It accepts a first lease when none was present initially. An active owner blocks recovery even when the visible settings look healthy.

## Consequences

Recovery can outlive a normal exit, with added work to maintain records and resolve ambiguous ownership. Revisit the matching rule when adapter identity or the required connectivity policy changes. A related deployment tool restored the host after a real failure while connecting. An interrupted transfer has only been simulated. Test concurrent tools and abrupt termination on an isolated host before relying on either recovery path under those conditions.

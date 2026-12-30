# When is an integrated BSP ready for release?

*Proposed acceptance rule for a hypothetical Linux integration. The example describes evidence a review would require. No target qualification is claimed.*

## Context

Suppose a board support package (BSP) includes a loader, a kernel and a reference hardware description. The integration team has a verified installation, a successful boot and a working capture demonstration. The demonstration used a temporary kernel. Can these results jointly qualify the installed image for capture after a cold boot?

### Requirements and specification

- Define the supported hardware configuration, installed image, boot path and required behaviors before testing. In this example the application must receive a fresh frame from the intended input after a cold boot without operator intervention.
- Each required behavior needs an observable pass condition at its consumer. Reviewers must be able to tie the observation to the candidate that actually ran and distinguish a failed check from a missing one.
- A component may be available only as a binary. Assume the team can identify the installed components and observe the active boot path independently of the installation tool.

## Decision Drivers

A reference demonstration can save investigation time. A release decision also needs to survive a change in the boot configuration or a replacement binary. The team needs to know which observations still apply and how much target testing each candidate will require.

## Considered Options

| Acceptance rule | Evidence of the installed configuration | Evidence at the consumer | Cost of a revision |
| --- | --- | --- | --- |
| Accept component sign-offs and a verified installation | Identifies the files written, leaves boot selection open | Separate demonstrations may come from different systems | Review the changed component and its packaging |
| Run an application smoke test after installation | Exercises a working boot path but can miss a fallback image | Shows visible output, which may come from a preview or cached input | Repeat a short scenario for each candidate |
| Require a matched boot and consumer observation for every release claim | Checks the running selection against the approved inventory | Tests the specified behavior on that boot with an independent stimulus | Repeat the required scenarios and retain their observations for each candidate |

## Decision and rationale

**Accept a candidate only when every required claim passes on its declared configuration.** For each claim, keep the following observations together. Different claims may require separate boots.

| Review question | Evidence for the capture claim |
| --- | --- |
| What was installed? | Compare the installed boot components, hardware description and filesystem with the candidate inventory for this hardware configuration. |
| What ran? | Observe the cold boot source and selected components, then check the running kernel and active configuration against that inventory. Associate the application result with this boot. |
| What reached the application? | Change a known pattern at the intended input after startup. Check that the application observes the change on the expected route and interprets the rows correctly. |

If a trial kernel supplies the only frame, mark the installed candidate’s capture check **unverified**. If the normal boot selects a fallback unexpectedly, mark the boot check **failed** even if the pattern arrives. Withhold release in either case. Preserve failed attempts when repeating a check and require an explanation and a passing rerun before closing a failure.

## Consequences

**Gain.** Reviewers can locate the first unsupported claim and request a specific observation. The temporary demonstration remains useful for debugging.

**Cost.** A changed binary or boot configuration creates a new candidate and requires the agreed scenarios again. The team needs access to boot observations and a controllable input. A passing capture check establishes neither sustained throughput nor long-term stability.

**Revisit when** the active components cannot be distinguished, new hardware variants appear or the release requires continuous operation. Define additional instrumentation or coverage before extending the claim.

## Related decisions

The [image comparison](../06-image-diff/ADR.md) bounds what changed in the package. The [temporary boot decision](../08-ram-boot-verification/ADR.md) separates trial execution from recovery. The [capture handoff](../05-camera-handoff/ADR.md) explains how the exercise selects a unique output by active route, role and format.

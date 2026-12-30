# What Changed Inside the Release Image?

## Context

A narrow package request met a much wider set of potential upgrades during a fresh build. The project had a preserved baseline, SDK packaging tools and a limited regression scope. Overlay selection could change independently of package versions.

## Decision Drivers

Constrain unintended changes, account for differences introduced by packaging and leave enough evidence to review the result later.

## Considered Options

- A fresh build can incorporate maintenance fixes but expands the set of changes that need qualification.
- A bounded offline edit of a copy limits regression scope but depends on preserving the base and compatible inputs.
- Deferring the addition avoids a new release now but leaves the requested capability unavailable.

## Decision and rationale

The release owner chose the bounded edit. A control repack established which differences could arise from packaging alone. Compare the standalone payload with the copy inside the candidate as a separate check on assembly. The public exercise adds an explicit overlay rule.

## Consequences

Reviewers can isolate an unexpected upgrade or misplaced overlay. The derived image was later booted on a board, where its packages and holds were as intended. Application behavior remains unverified. Retaining inputs and maintaining a separate update policy take effort. Reopen the decision for security fixes, baseline replacement or dependency changes outside the allowed set and plan full qualification.

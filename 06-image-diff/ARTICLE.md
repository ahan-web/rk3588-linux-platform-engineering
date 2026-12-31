# What Changed Inside the Release Image?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Comparing the prepared payload with its packaged copy after a control repack](cover.png)

*A small package request turned into a question about what the build would change without being asked.*

If you asked me to review an image with one extra package, I would probably start by looking for that package. The more useful place to start on one RK3588 release was the list of packages that were already there.

The proposed build was going to touch a much wider part of that list than the request suggested. We caught the difference while looking at upgrade candidates. The release owner stopped the full rebuild and chose a narrower path using a copy of the existing image. That choice gave me a different job. I needed a defensible account of what happened between the preserved input and the package we could hand over for testing.

## How much work was hiding in the request?

The SDK could still be the same one that had produced an earlier release. The package repository it consulted could have moved on in the meantime. Put those two facts together and a familiar build command could offer to update existing packages while resolving a small addition.

An upgrade candidate is a useful early warning because I can still change course. I try to be precise about the word candidate. The wider set came from an attempt that was stopped. Counting those proposed upgrades as changes shipped to a board would tell a different story from the one the evidence supports.

There are good reasons to take a wider update. If the point of a release is to move the baseline forward, I want to understand what the current packages fix and plan the corresponding tests. In this case the request was narrow enough that accepting the wider set would have changed the review itself. We would have needed to justify changes that had little to do with the requested addition.

We had something especially valuable for answering that question. The project had kept its baseline image. The SDK supplied the packaging tools. With the original preserved, the chosen approach was to install the selected additions offline into a working copy and package that copy again.

I like to pause at the word copy. Once I have used a baseline as a workspace, any uncertainty about the work also affects my reference point. An untouched input gives me a way to start over and a way to build a control.

## What happens when I ask for no change at all?

Imagine taking the preserved image through the packaging process without making the requested edit. If the result differs from the original, how should a reviewer interpret the same difference in the actual release candidate?

That was the purpose of the control repack. It made the behavior of the tools part of the comparison. A packaging time could move even when the payload was unchanged. A check value derived from bytes that include that time could move with it. Those differences have an explanation that I can investigate independently of the package installation.

I would be cautious about turning that observation into a general instruction to ignore the header. A field whose meaning I understand is a much smaller exception than a region whose contents happen to change on every run. I want to be able to explain what generates the field and what information it covers. Otherwise a control run can accidentally give me permission to overlook a real change.

The comparison also has to work in the other direction. If the control alters data that I expected to stay fixed, I have a question about the packaging path before I even start looking at the requested addition. In that situation I would keep the candidate out of the comparison until I understood the control.

## There are several ways for a file to arrive

One difficulty in reconstructing this kind of work later is that a build tree can contain more than one perfectly credible account of how software gets into an image. A full build might have a script that adds packages. A configuration can select a common overlay and another overlay specific to the target. A release can also be made by working on a copy of an existing image.

All of those paths mattered when I tried to describe the integration work accurately. The presence of a package in a current build script tells me where a future full build might get it. It does very little to establish the exact route an earlier artifact took. For the bounded change, the offline installation into the copy is the step I need to record.

The overlay choice is easy to miss in a package review. Think of two root filesystems whose installed package lists agree down to the last entry. One contains the target settings you intended. The other picked up a configuration for a different target during assembly. A comparison that only sees package names and versions will quite reasonably report equality.

That observation led me to include an overlay comparison in the public exercise. It is a proposed guard for the example. I have no incident to report of an incorrect overlay being delivered in this release. I wanted a way to make the limitation of the package comparison obvious to someone reviewing the code. The rule is based on how the project already managed its overlays. The shared overlay had been separated from the target-specific ones, and the resulting trees were compared file by file.

## Drawing the boundary around allowed changes

On the working copy, the questions were fairly specific. Did the requested packages arrive? Did any existing package get upgraded? Were packages that were meant to stay on hold still on hold? The comparison showed the requested additions without upgrades to existing packages, and the held lists agreed.

I keep the last question separate because it reaches beyond the current contents of the filesystem. A hold could disappear today while the installed version stayed exactly the same. The next package operation would then take place under different conditions. A list of installed versions alone would miss that change in policy.

Another comparison looked at the root filesystem outside the final package and the corresponding bytes inside it. This is a particularly useful check when there is a gap between preparing a filesystem and assembling the deliverable. It is possible to inspect exactly the right intermediate file and still have no evidence that the packager consumed it.

For a concrete thought experiment, leave two candidate files beside a packaging job. Give both a plausible name and prepare a correct manifest from the newer one. If the job selects the older file, every check performed solely on the newer file can still pass. Extracting the relevant portion of the finished package and comparing it with the intended input asks the question at the point where that mistake becomes visible.

## A comparison small enough to review by eye

I built a host exercise around three JSON files. The first represents a preserved baseline. The second represents its control repack. The third carries the proposed addition. Each file has standalone text and a second copy inside a small package envelope. The text itself describes fictional packages and the settings that go with them.

In the baseline, canvas and brush have color labels standing in for versions. Canvas is held. The shared overlay is followed by a target overlay called tile. The allowed edit introduces a ruler with the label lime. I chose names far removed from an actual package feed so that you can work through the policy without knowing anything about a distribution.

The control changes the time label. Run the comparator and it reports that difference separately from the addition. The example leaves out derived check values so the only header exception you need to reason about is the time field. Adding an unfamiliar header field causes a refusal.

There are two kinds of equality in the code. When comparing the candidate with the baseline, I care about the meaning of the manifest after the permitted addition. A different indentation style could still describe the same package state. When checking what the packager actually took from the workspace, I care about the exact text it was meant to carry.

Try the fixture with a space appended to the embedded payload. A JSON reader would happily give you the same objects from both copies. The comparator rejects the file because the standalone text and the embedded text differ. That tiny example is my favorite way to explain why I keep both checks.

The remaining negative cases each have an independent reason to fail. An upgrade changes the label on brush while adding the requested ruler. A second case drops the hold. The mixed configuration preserves the intended package result and changes the target overlay. It helps to run these individually and read the reason printed for each. A generic failure would make it too easy for a broken control file to masquerade as a successful test of every policy.

## Where the boot test belongs

At this point I can describe the change and explain how I checked the packaged contents. I still need a target to answer the next set of questions. Will the installation procedure accept this artifact? Will the system boot into the intended configuration? Can the application use the newly available capability under its normal service account?

Some of those answers came after the packaging work had ended. The derived image was installed on a board and booted. The package list, the holds and the package database audit were as intended there. The object detection application was installed but not run, so its use of the new capability remains open. For that check I would run the application under its normal service account, confirm that it uses the new capability and follow a frame far enough to see a result come back. I would also want to exercise recovery with the preserved baseline available. Neither has been reported here.

There is a cost to keeping the change this narrow. Someone has to keep the inputs usable and make a separate decision about maintenance updates. If a security fix requires a new baseline, I would reopen the scope and qualify the wider change. The fact that an offline edit was appropriate once gives me little guidance about the urgency of the next update.

The record I would most like to find a year later includes the input image, the exact additions and a description of the transformation alongside the finished artifact. I would keep the control result with them. A version string can help me find that record. The control tells me why I was willing to accept the differences I found.

## Explore the example

[Source](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/06-image-diff/src/compare_release.py) | [Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/06-image-diff/tests/test_release.py) | [Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/06-image-diff/ADR.md) | [Control](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/06-image-diff/fixtures/control.json) | [Mixed overlay](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/06-image-diff/fixtures/mixed.json) | [Payload mismatch](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/06-image-diff/fixtures/mismatch.json)

## Source Code & Tests

[C11 Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/06-image-diff/src/compare_release.c)

[C11 Unit Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/06-image-diff/tests/test_release.c)

[Python Reference Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/06-image-diff/src/compare_release.py)

[Build & Run Instructions](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/06-image-diff/README.md#c11-host-exercise)

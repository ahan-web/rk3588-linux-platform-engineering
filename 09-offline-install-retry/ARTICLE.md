# Designing a Restartable Offline Linux Installer

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![A retry skips both packages while the clock still awaits synchronization](cover.png)

*Running the same installer twice told me which work I could safely skip. The clock still had a question to answer.*

The result I wanted from my second installation was an empty list. I ran the offline tool again on the same RK3588 board and checked what it had installed this time. It had added nothing. An installer that exits immediately could have produced the same result. I wanted to see which decisions had led to that empty list.

I could account for the packages by comparing their state before and after each run. I had a harder time answering a much more ordinary question. If I switched the board off and came back later, would it know what time it was? The work of installing the software had finished. I still needed evidence from a power cycle.

Those two results belong together in an installation report. Someone taking over a Linux system for object detection needs to know what will happen if they issue the same command again. They also need to know whether leaving the board alone will resolve the outstanding issue. In this case another pass through the package list would have told them very little about the clock.

## Starting from a machine with a history

When I assemble a fresh image I can choose the package set before the board boots. An offline update starts with a machine that has already been used. Even if the bundle in my hand is exactly the one I prepared, I still have to establish which of its contents belong on that machine today.

I used the distribution's package manager for the actual installations. Linux also had services available for saving a time value and for synchronizing the clock over a network. The integration work outside the SDK was deciding how much authority the installer should have over an existing system. I wanted the answer to be narrow enough to check after each invocation.

Replacing the image was the familiar option, and it was ruled out at the start. Rewriting an installed system would have taken far longer than a few small additions justified, and it would have made me responsible for deciding which parts of the previous installation to carry across. The next question was where the new step should live. Adding it to the existing deployment tool would keep a single run per device, at the cost of changing and retesting something that already worked. I chose a separate tool. Each device needs one more run, and either job can be retried without repeating the other. The price was a fresh inspection of the machine every time the tool ran.

The first checks concerned the target and the integrity of the offline bundle. I exercised the rejection paths with a wrong target and a damaged copy. Both stopped the procedure. I particularly wanted these checks on a repeat run. A machine that happens to have the requested packages already installed can otherwise make an unsuitable bundle appear to work perfectly.

## What qualifies for a skip

I find it useful to read a package list as a set of questions. Is this package one of the intended changes? Does the package manager consider its installation complete? If I leave it alone, what evidence will the next person have that I checked it? A file on disk can answer a much narrower question about the presence of that file.

For the board work I restricted the operation to the designated packages and compared package state on either side of the installation. I also checked the list of packages held against changes. That list gave me a way to look beyond the immediate result of the update. A tool can deliver the requested software and still alter what a future maintenance operation is allowed to do.

Consider an invented bundle with a display component and a clock component. The clock component is already installed. If I apply both packages and compare only the final inventory, everything looks right. If I record which packages I applied, the unnecessary second operation becomes visible. It is the difference between checking where I arrived and checking what I did to get there.

This matters when installation runs scripts. Repeating the operation gives those scripts another opportunity to act on the machine. Two identical package inventories can hide different histories of service activity. Even if the extra work takes very little time, I would want a specific reason to request it.

There is also an awkward middle state. Suppose the package manager knows a package by name but reports that configuration is incomplete. Counting that package as installed makes the summary optimistic. Treating it like a clean absence assumes that a fresh application is an appropriate repair. I would stop there and examine the package database before choosing a recovery procedure.

## The second run has a different starting point

The most useful comparison in the exercise is between the end of the first run and the beginning of the next. The later decision must follow from what is actually present. If I kept a private flag saying that the installer had run, I could easily lose track of changes made through the package manager between visits.

On the board I confirmed the ordinary sequence of a first installation followed by another invocation of the same tool. The later invocation had no new installations to make. I also had the state comparisons around those operations. Together they gave me a practical definition of a clean retry under the conditions I had exercised.

There is a limit to the word restartable in the title. I did not cut power in the middle of a package operation and demonstrate automatic recovery. That experiment could leave the package manager and the installer with different views of the last completed step. It deserves its own test with a way to inspect and recover the target.

If I were reviewing such a test, I would ask to see the first package state read after power returned. A successful launch of the installer would be interesting, but the important decision happens when it encounters the interrupted work. Can it identify what needs review before making another change? My ordinary repeat run leaves that question open.

## A package can save time before the installer does

The clock made the boundary between installation and operation unusually clear. The package's setup script saves a time without asking whether the clock is right. The tool therefore redirects that first save to a temporary file. If the machine has no saved value and the clock has not been synchronized, the tool stores the build time of the verified image as a floor and marks the explicit save of the current time as pending. A later run on a synchronized clock is designed to perform that save. I have not confirmed this last step on the board.

Before the explicit save the tool asks for two signs of synchronization. One is the system's own flag. The other is a time server that the service has actually selected. On the board the flag was set while no server had been selected. Checking the flag alone would have allowed the save without a time source to point to. The protection covers installation only. Afterward the package saves the time on its own schedule without this check.

Imagine saving a perfectly accurate reading just before shutting down a board. When the board starts up again, restoring that reading gives it a point in the past. To know the current time it also needs some way to account for the interval while it was off. The longer the interval, the easier it is to see why those are different checks.

I saw a saved time restored through reboot. The restored value was the floor, so this showed that restoration worked in that run and said nothing about a synchronized clock. The power loss check still fell short of establishing that the board had recovered the actual time. I would keep both observations in the handover. The restore behavior is useful information when investigating startup, and the unresolved accuracy check matters to anyone trying to place a detection event on a timeline.

An operator encountering this result needs a useful next action. I would have them look for evidence of synchronization, then check whether the explicit save took place under that condition. Reapplying a package to see whether its installation script writes a newer value would make the history harder to interpret.

## A small way to test the report

I wrote a separate Python exercise to make those distinctions visible without running an installer. Its inputs are invented records. The normal case lists a component already present and one that needs installation. The checker calculates the missing set, compares it with the actions and checks the resulting inventory. It uses the first result as the starting point for the retry.

Try the duplicate fixture with the normal one open beside it. The final package states agree. The retry record adds an action for a component that is already there. The checker can name the discrepancy because it calculates what the second run should do independently of the supplied action list. Comparing sorted lists also keeps two applications of the same item visible.

The unsynchronized fixture has a different purpose. Its package checks succeed and its explicit save has correctly been deferred. I made the overall command return a nonzero status because this particular exercise asks for a complete handover including the clock. The diagnostic preserves the package result and identifies the outstanding condition. An acceptance test limited to packages could stop earlier.

A companion fixture sets the system flag and leaves the time server unselected. Its explicit save must stay deferred as well. A checker that read only the flag would conclude that the current time was ready to be saved.

The record also has a limit worth keeping in mind. The flags tell me whether synchronization and an explicit save were reported. To prove which came first I would need a sequence of events from the target.

The exercise takes the reported bundle check on trust. It has no access to the machine that produced the record and cannot tell whether a package script wrote a time value. That keeps the test small enough to change one fact at a time. It also makes clear what I would have to observe on the target to support a real handover.

One useful variation is to remove the hold on the fictional base package in the first result and put it back in the retry result. The last snapshot now looks exactly as it did before the edit. The first comparison still catches the change. That is why I keep the intermediate snapshot even when the final comparison is the one someone has asked me for.

## What I would leave for the next invocation

At handover I picture another operator sitting down at the machine without me. For the package work, I want them to have the intended set and a fresh account of anything still incomplete. For the clock, I want them to know why a save was deferred and what observation would release it.

An empty action list on the second run was a satisfying result because I could explain every omission. The unfinished clock check was just as useful. It identified the point where repeating the command stopped being a sensible way to make progress.

## Explore the example

[Python checker](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/09-offline-install-retry/src/check_install.py)

[Synthetic input](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/09-offline-install-retry/fixtures/duplicate.json)

[System flag without a selected server](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/09-offline-install-retry/fixtures/flag_only.json)

[Regression tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/09-offline-install-retry/tests/test_check_install.py)

[Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/09-offline-install-retry/ADR.md)

## Source Code & Tests

[C11 Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/09-offline-install-retry/src/retry.c)

[C11 Unit Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/09-offline-install-retry/tests/test_retry.c)

[Python Reference Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/09-offline-install-retry/src/check_install.py)

[Build & Run Instructions](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/09-offline-install-retry/README.md#c11-lab--audit-two-installation-attempts)

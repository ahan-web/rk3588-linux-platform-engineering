# Restoring the Host Network After Device Provisioning

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![A temporary wireless setting is removed while the wired profile is preserved](cover.png)

*A new DHCP lease looked like a difference in my before and after comparison. Understanding why it belonged there helped me define recovery.*

At the end of an offline installation on an RK3588 board, I still had a network change to account for on the computer I had used to do the work. Its wireless adapter had acquired a lease. Before the installation it had no connection. If I had asked for an exact match between the two snapshots, my recovery check would have failed.

The next time I ran the tool, the states before and after agreed. That was the easier result to read. I could lay the snapshots alongside each other and see that the temporary setting had gone away. It was the first run, with its visible difference, that made me think carefully about what I meant by restoring a workstation.

For a person using the tool, the distinction is quite practical. The device can be ready to run an object detection application while the computer used to set it up still needs attention. An installation report that ends with the package result leaves that person to discover the second problem when they try to get back to work.

## The network change belonged to the host

My starting point was a provisioning workflow that temporarily changed the host network so the computer could talk to a device. This is easy to lose sight of when most of the engineering work concerns the board. The setting I needed to undo lived on the computer running the tool. I could investigate that setting without changing anything in the Linux network driver on the target.

An earlier board setup tool had already shown what this could cost. Adding a temporary address to an adapter on a development workstation switched off DHCP there. The workstation lost its network until the setting was put back by hand. The first rule that came out of it was simple. The tool should leave the host network alone.

The device work still needed that address. One idea was to add it only to the temporary configuration store, in the hope that DHCP would survive. A test showed that it did not, and a guard in the script put the setting back. The rule was then reversed. The tool would make the change itself, on one dedicated adapter, after recording the original state, and it would restore and check that state before finishing. The rule for choosing that adapter also had to be revised. Refusing any adapter with a default route sounded safe, but the dedicated adapter had one too, so the tool always refused. The useful question was whether the workstation would still have another default route after the change.

The host operating system already knew how to manage adapters and obtain a lease through DHCP. An existing deployment tool also had a recovery procedure. My work on the offline installer involved connecting it to the recovery state and locking arrangements that the tools could share. I wanted a later recovery attempt to understand the change made by the earlier operation, even when a different tool started recovery.

I started by separating the adapter the procedure could change from the one it had to leave alone. In the board checks I could look for the removal of the temporary address and examine the wireless lease. I also compared the wired settings. That last comparison mattered because getting a working connection on one adapter can hide a change to another.

## When a difference is acceptable

I think of the wireless snapshot as carrying two kinds of information. One describes how the adapter should get an address. The other describes the assignment it happens to have when I inspect it. Restoring a dynamic policy puts the choice of address back in the hands of the service that supplies leases.

In the first installation check, the initial lack of a wireless connection was an observation about the starting state. The recovery objective allowed the adapter to obtain a lease. Seeing a new assignment afterward was compatible with that objective. The temporary address was gone and the existing wired configuration was preserved. Those observations gave me a much better explanation of the result than a single equality check.

On a different workstation, a disconnected adapter might reflect a deliberate choice to keep it offline. I would want that choice captured explicitly before authorizing any change. A missing lease alone cannot tell me what the operator intended. The recovery rule in my example is deliberately specific to a workflow that expects a working dynamic assignment afterward.

The same address can also hide a mistake. Imagine the address label looks familiar after the operation, but the tool has left the adapter configured manually. A comparison of the address alone might pass. The difference becomes important when the computer next moves to another network or the original assignment needs renewal. Checking the policy gives me a chance to catch that mistake immediately.

Even the right policy and an observed lease leave something open. I might need to reach a particular service to do my next piece of work. In an operational check I would test that connection separately and record the result with the adapter state. A lease by itself is a limited piece of evidence about connectivity.

## Who can undo the change

A cleanup function in an exit handler is attractive because the code that made the change still has the original settings in memory. During an ordinary run it can put them back on the way out. The weakness appears when that process disappears before it reaches the handler. The next process starts without the same knowledge.

The shared recovery record gives the next invocation something to inspect. It also creates a new question. What if the work described by that record is still in progress? A second tool could see a temporary setting, decide that something had gone wrong and remove the connection being used for an active transfer.

I wanted the recovery decision to depend on the job that owned the record and the adapter it described. If either belongs to different work, a perfectly plausible saved configuration can still be the wrong one to apply. If the owner is active, the existence of a record is exactly what I would expect during a healthy operation.

The normal exit path and a separate recovery path can also arrive at the same point close together. Consider a hypothetical sequence in which each reads an outstanding record before either changes the host. The first restores the adapter. The other still has its earlier view of the world and could perform another restore after the operator has already resumed work.

That is why serialization belongs alongside the ownership check. In a review I would look closely at when the decision is made relative to acquiring the lock. A decision based on an old observation needs to be checked again while access is exclusive. Holding a lock only for the final write would leave room for the assumptions behind that write to change.

## A device result can survive a host failure

For the person reading a completion message, the most expensive ambiguity may be which part of the work needs repeating. Suppose the device installation finishes and cleanup leaves a temporary address behind. A generic failure message invites a second installation. The useful detail is that the device work completed and the host recovery still needs attention.

The reverse combination is possible too. If a transfer stops and the host settings are restored successfully, the operator can return to ordinary network use while investigating what reached the board. A clean workstation gives me very little evidence about the state of the interrupted installation. I want both outcomes to survive whichever operation happens to finish last.

I exercised the first installation and the repeat run with the actual board and host. For this installer, my evidence for transfer interruption, permission errors and failed recovery came from simulations. A related deployment tool ran into a real failure. The wireless link dropped while the tool was connecting. The retry stopped when it found that traffic would leave through the wired adapter, and the temporary address was removed and DHCP came back. A second run completed. That covers a failure while connecting. I have not tested a link lost halfway through a transfer on real hardware.

In particular, I did not establish immediate recovery after a forced exit. I also did not verify simultaneous operation with another tool on the live setup. Those are the cases I would prioritize before giving anyone a timing guarantee about recovery. A record left for the next invocation can be valuable even if nobody starts that invocation for some time.

## Reading the synthetic journal

To make the comparison easy to run elsewhere, I built a small checker around fictional adapters named radio and cable. In the renewal example the wireless lease label changes from old to new. The cable retains its fixed profile. The record names the owner and the target, and the history shows a single restore between lock acquisition and release.

The residual example keeps the successful device result and changes one piece of recovery evidence. The temporary setting is still there. Running the checker prints a completed device result alongside a failed host result. I find that combination a useful test of any interface that tries to condense a long provisioning operation into a short message.

A quieter failure removes the temporary setting and leaves the radio on a fixed policy with its old address label. Checking only for the temporary address, or comparing only the labels, would miss it. The checker still reports a failed host recovery because the dynamic policy never came back. That was the side effect that had cut off the workstation.

The active owner example asks an earlier question. Should recovery proceed at all? The record is still in use and the history is empty. The checker reports that recovery is blocked. Calling this a failed attempt to restore the adapter would imply that someone had already tried to change it. The distinction affects what I would investigate next.

The tests also try a first lease and an unchanged lease against the same rule. Changing the cable profile breaks the comparison even when the radio looks fine. The synthetic history is intentionally small. It lets me reject a duplicate restore in a record, but I cannot learn from it whether a real lock would exclude a competing process.

For a quick experiment, change only the owner in the renewal input. Leave the adapter snapshots intact. The checker will now refuse the recovery record even though the end state looks fine. That is a useful reminder of what those snapshots leave out. They describe the settings a job found, while the ownership record helps establish whether that job was entitled to change them.

## The last check I want to see

For a live handover I would keep the workstation comparison close to the installation result. I would identify the setting that was temporary and show what took its place. I would preserve the evidence for the adapter that should have been untouched, especially when the operator depends on that connection for other work.

The first run taught me more than the second because I had to explain a difference. Once I could say why a new lease belonged there, I could write a recovery check that accepted both runs for the right reasons. I could also describe precisely when the installation had finished and the workstation still needed help.

## Explore the example

[Python checker](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/10-host-network-restore/src/check_host_restore.py)

[Synthetic input](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/10-host-network-restore/fixtures/residual.json)

[Lost address policy](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/10-host-network-restore/fixtures/policy_lost.json)

[Regression tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/10-host-network-restore/tests/test_check_host_restore.py)

[Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/10-host-network-restore/ADR.md)

## Source Code & Tests

[C11 Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/10-host-network-restore/src/recovery.c)

[C11 Unit Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/10-host-network-restore/tests/test_recovery.c)

[Python Reference Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/10-host-network-restore/src/check_host_restore.py)

[Build & Run Instructions](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/10-host-network-restore/README.md#c11-lab--verify-a-cleanup-journal)

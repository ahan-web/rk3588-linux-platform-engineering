# Testing a Modified Linux Kernel Without Replacing the Installed Image

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Trial kernel execution and return to the installed system are checked separately](cover.png)

*My first attempt ended with the original kernel running again. The trouble was that the test image had never reached the board.*

I could have written a very reassuring last line for my first attempt at a temporary kernel boot. The board was back on the installed kernel. If you had read only that line, you might reasonably have asked what I learned from the modified kernel while it was running.

I learned nothing about its behavior on that attempt. The host had trouble recognizing the transfer device, and the attempt stopped before the image went across. Getting back to the original kernel answered a question I cared about. It also made clear how little the final state could tell me about the middle of an experiment.

## Why I wanted one temporary boot

I had been working on memory activity measurements on RK3588. The change involved collecting a copy of channel counters at an existing read point in the kernel. To look at that instrumentation on the target I needed to run the kernel that contained it. I also wanted the installed image available as my starting point for subsequent work.

The system already had U-Boot support for image transfer and booting from RAM. There was a working installed image and a serial console. My contribution was to package the instrumented kernel for the trial and work out how to check the states on either side of it. The existing bootloader provided the mechanism for the temporary start.

That distinction matters when thinking about where in bring-up this procedure is useful. I was already far enough along to rely on working memory and a running bootloader. If a platform is failing during early memory initialization, the assumptions behind this particular experiment have yet to be established.

An alternative would have been to replace the installed image. I can see the attraction when the goal is to boot the same candidate repeatedly. The next restart would naturally exercise that candidate again. For this investigation it would have put recovery work directly in the path of getting back to a known setup. I wanted the temporary image to have a much shorter life.

The approach we used left the installed boot image in place and avoided changing persistent boot settings. That still left some work to do. Asking a bootloader to use an image in memory is an intention. A later observation has to establish which kernel actually started.

## Writing down the starting state

Before a trial, the phrase “back to normal” needs a definition. For this work I cared about the identity of the installed boot image and bootloader, the kernel that was actually running and the services that were active. Each describes a different part of the system.

Think about the difference between looking at a file in storage and looking at the kernel in execution. During a successful temporary boot I expect the installed file to stay exactly where it was while the running kernel changes. If I used the file as my only witness, a successful trial and a failed transfer could look identical.

A service inventory adds a different kind of memory to the experiment. Suppose a display service is active before the trial and missing afterwards. The boot image could be byte for byte identical and the machine could still be a poor starting point for the next camera test. A simple inventory gives me a reason to investigate that difference before I collect another set of results.

Existing failures need a place in the record as well. If a component was already in a failed state, finding it there afterwards gives me little basis for blaming the trial. I still want that condition visible. Whether it affects the work I plan to do next is a separate judgment.

## The attempt that stopped on the host

When the transfer device was not recognized as needed on the host, the first attempt ended before there was an image transfer to evaluate. The baseline kernel came back. That was the extent of the useful recovery claim I could make from that attempt.

There is a surprisingly easy mistake to make when collecting evidence for a later report. Keep the clearest line showing the original kernel from one attempt, take a successful transfer from another and put them together in chronological order. The resulting story can read smoothly even though no single trial has that sequence of evidence.

I prefer to give each attempt its own record, including the ones that end early. The first attempt has a very specific stopping point. If someone later asks whether the instrumented kernel failed during initialization, the answer for that attempt is straightforward. It never got the opportunity to initialize.

There was also state on the host to account for. A device driver left on the host was recorded separately. A comparison of the board before and after a trial cannot establish that the computer used for transfer has returned to its original configuration. That distinction is particularly useful when someone else will use the same setup later.

## Finding the running image in the middle

On a subsequent attempt the serial record showed the RAM trial image being used and the modified kernel starting. That was the evidence I needed to connect the temporary boot path with the kernel I intended to exercise.

I think of the transfer result as locating the image and the startup evidence as locating execution. If a transfer succeeds and the system subsequently takes the installed boot path, the file may have arrived exactly as intended. The observation I wanted to make about the modified kernel is still missing.

The reverse ambiguity is worth considering too. Suppose a kernel reports the expected identity but I cannot establish where it came from. I might have learned something about that kernel, but my account of a temporary RAM boot would still be incomplete. Keeping the boot source alongside the running identity makes that difference easy to see.

For memory instrumentation there is a practical consequence. Any observations I associate with the trial need to fall inside the period when I can identify the modified kernel. A sample gathered after an unexpected return to the installed system belongs to a different execution context. Putting both into one table under the trial label could undermine every later comparison.

## Checking the return in its own right

After rebooting, the original kernel was running from the installed path again. We checked the before and after hashes of the installed boot image and bootloader and confirmed the return of services that had been active. Existing failures remained a separate part of the account.

Matching hashes are valuable here because the question about those particular stored artifacts is narrow. I would hesitate to extend the result to every write that could have happened during startup. An operating system can update ordinary working state while the boot image stays untouched. The scope of the comparison should travel with the result.

Service status has a similar boundary. A running service gives me a useful check on recovery. To establish that a camera is delivering good frames again, I would want to inspect the output of that service or its consumer. For an object detection workload I might also check that an input can make its way through to a result. Those are examples of additional functional evidence a future test could require.

## A small exercise with two answers

I turned the reasoning into a host program that reads fictional boot records. The records have a before section, a transfer result, a description of the running trial and an after section. The image and loader fields use fruit names as stand-ins for equality checks. No real boot artifacts are involved.

Run the complete record and the program confirms both execution and return. Then give it the interrupted record. The starting and ending states still agree, but the evidence for execution is missing. The program reports the failed execution check separately and exits with an error even though it confirms the return.

A second negative case describes a completed transfer followed by a start of the baseline kernel. I included this one because a test suite with only an interrupted transfer could accidentally give too much weight to transfer completion. The case forces the checker to pay attention to the middle of the record.

Now take the record with the missing display service. Execution is confirmed and both stored digest labels still agree. The return check fails because the active set has lost a member. Another file gives the same pair of verdicts for a different reason. The checker prints “changed digests”. Comparing the before and after sections shows that only the loader label changed.

The tests also keep an existing failure in the otherwise successful example. A rule that required an empty failure list would reject a faithful return to that baseline. The checker flags new failures and checks for missing services, leaving the significance of any older problem to whoever knows the next workload.

This is a deliberately small model. It trusts the observations supplied to it and assumes each file describes one attempt. It cannot establish that a real image fits in memory, that a transfer route works or that a peripheral recovered. The point of running the example is to catch mistakes in how I combine evidence I already have.

## Deciding when the next test can start

I would revisit the temporary boot procedure if the memory layout or boot policy changed. A method that depended on the previous placement of an image needs another review when those assumptions move. Even a familiar transfer path deserves a fresh check if the host environment has changed.

For a later experiment with the object detector, I would carry forward the habit of keeping the kernel identity with the results and checking the starting state again before the next run. Otherwise a comparison intended to isolate an application change might quietly include a kernel change as well.

The first attempt is still the one I would show someone learning this procedure. It finished with a fact that sounded like success and told me almost nothing about the kernel I had set out to test. Giving execution and return separate lines in the record made both the useful result and the missing one impossible to overlook.

## Explore the example

[Source](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/08-ram-boot-verification/src/check_boot_evidence.py) | [Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/08-ram-boot-verification/tests/test_boot.py) | [Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/08-ram-boot-verification/ADR.md) | [Restored record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/08-ram-boot-verification/fixtures/restored.json) | [Interrupted record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/08-ram-boot-verification/fixtures/interrupted.json) | [Missing service](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/08-ram-boot-verification/fixtures/missing.json)

## Source Code & Tests

[C11 Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/08-ram-boot-verification/src/boot.c)

[C11 Unit Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/08-ram-boot-verification/tests/test_boot.c)

[Python Reference Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/08-ram-boot-verification/src/check_boot_evidence.py)

[Build & Run Instructions](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/08-ram-boot-verification/README.md#c11-lab--check-execution-and-return-separately)

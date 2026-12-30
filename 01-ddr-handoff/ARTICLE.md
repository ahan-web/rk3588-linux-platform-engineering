# Why Did the Kernel Panic After a Successful Flash?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Verified flash followed by a stored loader declaring more memory than is usable](cover.png)

*The write passed verification. The next boot had its own idea of how much memory Linux could use.*

The flashing tool showed a successful write and a successful integrity check. I would ordinarily keep that result as evidence that the image had reached storage intact. On this RK3588 bring-up, the next useful piece of evidence was a kernel panic.

There was an uncomfortable gap between those observations. If the tool could write and verify the image, the board had already done a fair amount of work. It had run code and used memory. Why would memory become a problem when Linux started?

I had been thinking of the flash and the boot as one continuous test. Looking back, the most useful line I could have drawn in my notes was a vertical one at reset. I needed to know which program set up memory on either side of that line.

## Working back from the exception

The failure surfaced as a system error during kernel startup. An SError on its own gave me little reason to blame a particular line of kernel code. Even locating an instruction near the report would have left a question about the memory the kernel had been told it could use.

The investigation followed an allocation back to the bank description available at boot. The address fell inside an area described as memory. Comparing that description with what was actually present exposed the problem. Part of the advertised area had no usable memory behind it.

That comparison changed how I read the failure. Suppose an allocator has a list of available intervals and returns a block entirely inside one of them. A review of the arithmetic might confirm that the allocator did exactly what it was supposed to do. The first access can still fail if the list was wrong when the allocator received it.

For an object detection system, I would eventually care about the space available for frames and intermediate buffers. At this point I could set the application aside. Linux already had a reason to touch the disputed area during startup. The useful question was how that area got onto the list in the first place.

## Two ways to arrive at a running board

The SDK included a flashing utility and several candidates for early memory initialization. During programming, a loader could run for the purpose of getting the image onto the device. The ordinary boot path would later use the loader stored for that purpose. The two selections could differ, and they did.

That distinction is easy to lose in a build directory. An engineer can point to a newly selected loader in the tool and quite reasonably say that the board just ran it. The statement still needs a time attached. Did the board run it during programming, or did it run it when starting on its own?

I now want a separate entry for each selection in a bring-up record. For the programming side I want to know what the tool actually used. For the ordinary boot I want evidence from the image and the startup banner after reset. A filename in the build tree is useful for finding the candidate. The banner helps connect that candidate to the execution I am trying to explain.

This also puts the successful write back in its proper place. I still want the integrity check. If it fails, a comparison of boot behavior across supposedly identical images has a serious problem. When it passes, I can proceed to the separate question of whether the image contains the intended initialization choice.

## What changed in the image

The integration work involved choosing an alternative initialization binary supplied in the same SDK for the memory configuration and disabling a scan option in the loader configuration. My work included the configuration for that selection. The memory initialization implementation came from the SDK.

I would be careful about turning that choice into a recommendation for another RK3588 layout. Having several binaries at hand says very little about the combinations that have been qualified. A change that produces a sensible map on one population still needs evidence on another. Even the question of which choices were tested together matters if someone wants to attribute the improvement to just one of them.

On the board with the panic, replacing the stored loader was the relevant correction. The next startup gave us a chance to check the loader banner and the bank information before following the boot through to login. Each observation answered a different part of the original question.

If the banner had stayed the same, I would have gone back to image assembly and selection. If the banner had changed but the map still described an impossible bank, I would have kept the investigation in early initialization. Reaching login with the intended map gave us a useful point from which to continue validation.

## A small map I can check by hand

I wrote a separate Python exercise for this article. The inputs use invented block numbers. They have no correspondence to physical addresses. I kept the writer and the next boot loader as separate labels, then gave the next boot two maps and a list of requests.

One map represents what the consumer was told. The other represents an independently supplied set of usable blocks. In this exercise, any intentional reservations have already been removed. That last assumption matters because a real system may have excellent reasons to keep perfectly functional memory away from a general-purpose allocator.

Take a bank beginning at block twelve and ending just before block twenty. I write that interval as [12, 20). A request for [19, 20) takes the last block. Extending the end by one makes the request include block twenty. The start of the request is unchanged and still looks entirely reasonable.

That is the boundary test I like to run first. A check that considers only the starting block accepts both requests. A check that treats the upper endpoint as inclusive can make a different mistake at the same boundary. Stating the convention next to the input makes it possible to catch either error in review.

There is another trap when a map contains multiple entries. Two adjacent banks can cover a request together in this simplified model. A gap between entries must stop the check even if the last block belongs to a later bank. The example advances through covered blocks and stops at the first hole. Looking only at the two ends would miss a hole in the middle.

## Why a passing request list can still worry me

The most interesting fixture in the exercise contains only requests that fit. It still fails. The declared map leaves out a usable bank, so the consumer never gets a chance to ask for that memory.

This was worth giving its own test because a startup workload can be a poor way to discover lost capacity. Imagine checking that every allocation observed during boot was legal. If the allocator never heard about the missing bank, all of its decisions might satisfy that check. An application that needs a larger working set would inherit a smaller machine.

I therefore compare the maps in both directions. A declaration that extends beyond the supplied usable set raises a different message from usable space disappearing out of the declaration. The first suggests a dangerous access. The second points to a capacity decision that deserves an explanation.

The exercise also changes the writer label while keeping the next boot inputs fixed. The result stays the same for both a healthy map and a defective one. That test is deliberately modest. It catches a future change that accidentally uses the writer label to excuse a bad handoff. It cannot predict the memory map a particular binary will produce.

A reader might reasonably ask where the independent usable map comes from on a board. That is the expensive part of the investigation. A host script can take it as input. An engineer has to reconcile the actual memory configuration with boot observations and access tests, then decide how much confidence those tests justify.

## The patch I wanted to retire

An earlier board in the same line of work helps explain why the missing bank test matters to me. The project had tried a temporary change that removed a suspect upper bank. It offered a way to get further through startup while the memory description was under investigation.

I can see the appeal of leaving that change in place once a system becomes usable. A working console makes the rest of bring-up easier, and each subsequent successful boot makes the workaround feel a little safer. Yet the exclusion has a cost even on a board whose initialization has since been corrected. It can keep hiding good memory.

On that earlier board, reads near the beginning, middle and end of the newly available bank succeeded. With the temporary exclusion reversed, the ordinary U-Boot path reported the expected capacity. Those observations supported restoring the normal reporting behavior. On the later board the exclusion was already gone, so there was no second patch removal to credit for the recovery.

I keep the limits of those reads in mind. They sampled locations. They left questions about other locations, repeated load and operation across temperature. A boot to login gives me a convenient environment for further work. I would still want a separate qualification effort before relying on the entire memory population under sustained use.

The next time a memory layout or a supplied loader changes, I would start with the identities on either side of reset and compare the resulting bank descriptions again. The panic showed where a bad input became visible. Following that input back to the stored loader gave us a place to correct it. Once we had checked the bank, the best reason to remove the temporary patch was simple. It had served its diagnostic purpose, and keeping it would have taken usable memory away from the application.

## Explore the example

[Source](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/01-ddr-handoff/src/check_map.py)

[Boundary tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/01-ddr-handoff/tests/test_check_map.py#L13)

[Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/01-ddr-handoff/ADR.md)

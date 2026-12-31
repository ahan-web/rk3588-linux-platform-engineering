# Debugging an Xorg Initialization Conflict

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Two Xorg builds stop at the same access to an unavailable property array](cover.png)

*The distribution build stopped at the same property access. Once I had a fix, I needed to follow the package into the finished image.*

When Xorg exited during screen initialization on an RK3588 board, one of my first questions was what the vendor build had changed. I had a display stack with local differences and a failure early enough to keep me from using the screen. Trying a distribution build on the same board seemed like a useful way to find out how much those differences mattered.

There was another variable close at hand. I could change the acceleration setting and see whether the server got further. That kind of switch appeals to me during bring-up because I can put it back quickly. If it changes the outcome, I have somewhere more specific to look before I start rebuilding packages.

In this case the failure survived the change. It also appeared with the distribution build and with the original acceleration setting. The useful result was where the server stopped. I could follow the different attempts back to an access made while handling an output property.

## What the debugger let me ask

A screen that never reaches a usable desktop gives me a very broad symptom. For an object detection system I might normally be interested in how a frame gets presented or whether an overlay appears in the right place. Here I had to get the server through its own initialization before either observation would mean much.

I used a debugger to inspect the failure. The code handling a property was trying to access an array that was unavailable at that point. That gave me a smaller question to carry into each comparison. Could I get a different build through this particular access with the same board underneath it?

The kernel already provided the display interface through DRM. I was also working with an existing X server and display driver. Seeing the failure in user space gave me a concrete place to examine what the code expected from its input. It left open why the property had reached that code in a state it could not use.

I find that distinction important when discussing a crash across a driver boundary. I can establish that a particular access is unsafe with the data in front of me. Explaining how that data came to be present may involve a much longer investigation. In the meantime I still need a defensible rule for what the consumer should do when it encounters the entry.

## Giving the original build a fair comparison

The first comparison was not a fair one. While looking for a way around the crash we had turned acceleration off, and that setting was still in place when the vendor build was compared with the distribution build. Only afterward did we notice that acceleration had been disabled in both tests. We restored the original setting and ran the vendor build again. It stopped at the same place, so on this board the setting had neither caused the crash nor avoided it.

The distribution build was useful because it gave me another route to the same failure on the same hardware. A theory that depended on a change unique to the vendor build now had to explain why the other build reached that access too.

That comparison still has limits. Two builds can share a great deal of code and both were using the same board. A common failure does not establish that every distribution package will behave this way or that every display configuration will supply the same properties. I had a repeatable case for the combination in front of me.

At this point I could have spent more time looking for a configuration that avoided the path altogether. The appeal of the debugger result was that it suggested a change small enough to review against one specific obligation. Before reading an element, the code needed usable storage for that element.

## Choosing the scope of the guard

We changed the user space code to skip the affected entry when its property array was unavailable. We rebuilt the package with that guard. The choice to skip a single entry carries a little more meaning than it first appears to. It says the rest of the list still deserves to be examined.

Imagine a list where the first property is usable, the middle one has no values and the last one is usable again. A function that returns as soon as it reaches the middle can avoid the crash. It also leaves the final property unprocessed. If my only success condition is that the process stays alive, I may have a hard time spotting that loss.

There is a second subtlety in a simplified example. An array containing a single zero offers a perfectly accessible first element. An empty array offers none. A shortcut that asks whether the first value looks useful can conflate those two cases, or even perform the very access the guard was supposed to protect.

The choice also depends on what the missing property means to the consumer. If a later operation requires it, silent omission could move the problem further into startup. I would review any such requirement before applying this approach in another path. In the case I worked on, the local guard gave me a change I could take back to the board and evaluate.

## Testing beyond the first visible screen

I checked startup again through repeated reboots after applying the change. I verified the display and tried the keyboard and mouse. Those checks gave me something more useful than a process listing. I could see and interact with the session that had previously failed during initialization.

It is worth describing exactly how much that told me. I had evidence for startup and basic interaction with the tested configuration. I had no reason to extend those observations to every possible output property or to the behavior of an object detection application under sustained load. Those questions require different inputs and different observations.

My test setup had one advantage. I was there to install the rebuilt package. The next installation would come from an image assembly process. That process needed to arrive at the same software state without relying on any of my manual steps.

## Following a package into the image

A successful package build leaves a convincing artifact behind. I can inspect it and know which source change went into it. What I really want to know before handing over an image is which package the image contains after the rest of the assembly work has finished.

This is where the fix nearly disappeared. The guard was committed and the image was rebuilt, but the finished filesystem contained the distribution's unguarded package. Ours depended on a library that a later build stage supplied, so its installation failed and the stock version ended up in its place. The board used for testing gave no hint of this, because the rebuilt package had been installed there by hand. The package and its library then went into the same installation step.

I opened the next image to compare its installed package with the build record and checked the display again on the hardware. I wanted both observations because they catch different mistakes. If a screen happens to start, I still want to know whether the intended build was exercised. If the package matches, I still need to see the server handle the board's actual output properties.

Consider how I would investigate a later report that the problem had returned. With the installed package identified, I can first establish whether the guard was present in that image. If it was missing, the assembly path deserves attention before another source change. If it was present, I would want a fresh look at the failing operation and its input.

## A regression test with a property after the gap

I put together a small Python example using invented property names. It reads an ordered list and collects a name and first value for each usable entry. In the mixed input, tone carries zero, hint has no array and scale offers more than one value. I expect to see tone and scale in that order.

The later entry is doing most of the work in this test. If I replace the instruction to continue with an early return, I still get the first pair and avoid an exception. The comparison with the expected output fails because the second pair is missing. I can demonstrate that failure without asking anyone to reproduce an X server crash.

There is a separate fixture where the output comparison succeeds and the package comparison fails. It uses simple labels for the expected and installed builds. That case models the rebuilt image described above. The change worked on a prepared board and was missing from the software someone would have received.

I kept the property model intentionally small. It has no knowledge of the lifetime of storage in a native process and no way to reproduce the exchange between a kernel and an X server. A passing result tells me the example enforces a particular rule about skipping entries. The board checks carry the evidence about the real startup path.

One variation I like is to put an empty array next to the missing array. The next useful property now sits beyond two consecutive gaps. A loop that advances an extra time while handling a missing entry may happen to work on that input and fail on the original one. Running both arrangements gives the later property a second job as a check on how the loop advances.

## When I would remove the patch

A small local patch still gives someone a job at the next distribution update. I would start by checking whether the new package already handles the case. If it does, I would repeat the original failing scenario without the local change and follow that build through image assembly and startup again.

The comparison between builds is still useful to me. It identifies the operation I need to exercise on the next update. After the change, I needed to connect that operation to a particular package in a particular image. Being able to follow that path in both directions makes it much easier to decide where the next investigation should begin.

## Explore the example

[Python checker](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/11-xorg-screen-init/src/check_properties.py)

[Synthetic input](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/11-xorg-screen-init/fixtures/mixed.json)

[Regression tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/11-xorg-screen-init/tests/test_check_properties.py)

[Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/11-xorg-screen-init/ADR.md)

## Source Code & Tests

[C11 Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/11-xorg-screen-init/src/properties.c)

[C11 Unit Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/11-xorg-screen-init/tests/test_properties.c)

[Python Reference Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/11-xorg-screen-init/src/check_properties.py)

[Build & Run Instructions](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/11-xorg-screen-init/README.md#c11-lab--walk-past-a-missing-array)

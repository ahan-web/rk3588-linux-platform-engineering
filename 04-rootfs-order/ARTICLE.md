# Why Was the Firmware Missing from a Complete Image?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![The firmware request precedes the root filesystem mount](cover.png)

*Two boards enumerated their wireless devices. On one the driver asked for firmware too soon, and on the other it was absent from the image.*

The wireless device was visible on the bus. The firmware was in the root filesystem. Put those two facts next to a failed firmware request and it is easy to spend a long time looking for a spelling mistake.

On an earlier RK3588 board, the important detail was when the request happened. The driver could ask for its firmware before the filesystem containing it had been mounted. Looking through the files after startup gave me a perfectly accurate picture of the wrong moment.

A later board presented a familiar starting point. The device appeared during enumeration, yet the rest of the expected startup was missing. This time the image lacked a driver module. Moving a firmware request later would have been a strange fix for a driver that never got the chance to ask.

I keep these cases together because each one makes the other easier to misunderstand. After learning to look for an early request, I could easily give that explanation more weight than the evidence on the next board deserved.

## Why we were assembling a different root filesystem

The application development environment needed to change. The board work had already established a useful kernel and device tree configuration. For a system intended to run object detection, there was a practical attraction to keeping that work in place while changing the environment in which the application would be developed and run.

Taking a distribution image as a whole has an obvious appeal. Someone has already made many decisions about how packages fit together. But taking a different kernel along with that image would have reopened questions about the board integration. We chose to keep the validated kernel and device tree and replace the user space.

That decision moved some responsibility into image assembly. We had an SDK root filesystem builder, an existing wireless driver and the usual firmware loading mechanisms. We still had to make sure the modules for the kernel we kept reached the filesystem we were changing. We also had to know how early the driver would need files from it.

I had thought of that work mainly in terms of contents. Which packages does the application need? Which files have to ship with the driver? A better review would have put a second column beside each dependency asking for the first point in startup at which a consumer could need it.

## A file that exists later

On the earlier board, a firmware request had failed before the user space was replaced. The request itself was useful evidence. Some driver code had progressed far enough to ask for a file, which gave us a specific event to place relative to the root mount.

The driver was built into the kernel. That had been deliberate, so that nobody would have to manage its place in the module loading sequence. The choice introduced a different ordering problem during early boot. The driver could run while the filesystem that held the firmware was still unavailable. Once the root filesystem had been mounted, a perfectly ordinary inspection would find the file. Repeating that inspection would keep producing the same reassuring answer.

I find it helpful to take the perspective of the consumer at that instant. What storage can it read now? Has anything made the required file available there? If the answer depends on a mount that comes later, a complete inventory of the final root can coexist quite comfortably with a failed request.

We compared three options. Embedding the firmware in the kernel image would have kept the driver built in, at the cost of rebuilding the kernel for every firmware update. An early filesystem would have changed the boot flow of this system. As a module, the driver could be loaded after the root filesystem that already held the file had been mounted. That required the smallest change to the boot itself. The build needed more work. The root filesystem builder used its own kernel source, so modules for the kernel we kept had to reach the image through a path the project had not used before.

Changing the driver to a module moved loading to a point where the file was available in this boot arrangement. Automatic loading and creation of the interface were observed afterward. That was a useful result for the device startup problem. A separate request involving regulatory data still needed attention, and I would keep it visible on a review of the wireless functionality.

There is a condition attached to the module approach. It helped because of where loading took place in this system. A module could also be loaded from an early filesystem in a different design. Simply seeing the word “module” in a configuration tells me very little about the ordering I will observe at runtime.

## A driver that never asks

On the later board the useful evidence came from comparing the build record with the files that actually made it into the image. The device had been enumerated, but the expected module was missing. Before looking for a firmware timing problem, we needed an explanation for that absence.

An enumeration result can be quite convincing when it includes the device I was hoping to see. It establishes that the bus discovered an endpoint. From there, a driver still has to be available and take responsibility for it. Without that step there may be no firmware request to investigate at all.

The project supplied the missing module manually, and firmware loading was observed. I like that intervention as a diagnostic because it puts back a specific missing dependency. It answers a useful question about whether startup can progress with that dependency available.

It also changes the machine under test. Once the file has been supplied by hand, a successful observation on that machine tells me less about what will happen to another unit starting from the original image. I would preserve the distinction between the image as built and the state after the manual repair even if both eventually show the same interface.

The build had already reported the problem. The step that creates the modules had not run, and assembly printed a warning and went on to produce an image. An earlier inspection of that image had overlooked the missing module because it checked only for another driver's modules. The project then changed the build to create modules before assembling the root filesystem and to stop on that warning. A later build completed without the warning. The manual repair alone could not have told us that.

## Putting the two clocks on paper

I use a small synthetic example to review these cases now. There are two ordered lists in a JSON file, one for the build and one for the boot, with an inventory of files between them. I can read each list in its own order without pretending the build timestamps are comparable with the boot timestamps.

In the example, assembly collects a module that has already been built. There is a separate step that copies a firmware package into the build environment and another that installs it into the image. Sealing ends the opportunity to change that image. These are conventions of the example, chosen so a reader can trace the dependencies by hand.

For a normal modular boot, the endpoint appears, the root becomes available and the driver probes the device. The request follows. To accept that sequence I also want to see the module and the firmware on the inventory. The event list and the inventory give me two ways to challenge a claim of completeness.

Start with the early request fixture. The built-in driver has no module dependency, and the firmware is present in the inventory. The request comes before the mount. Move just the mount to the place immediately before the request and the result changes. That boundary test makes the underlying rule fairly easy to see.

The checker also looks at the first request when a later one succeeds in getting past the mount. I want to retain evidence of the original ordering problem. Whether a particular driver can retry successfully is an interesting question, but the event list was never intended to model its recovery implementation.

Now open the missing module fixture. The synthetic build puts module creation after the step that collects modules. The inventory lacks the module, and startup ends at enumeration and mount. The checker reports the late build and the absent file separately. I can repair the order in the list and still have a failing example until the inventory agrees. Putting some other module on the list does not help. The check asks for the one this endpoint needs.

I deliberately chose that order to illustrate one way a module can be lost. It would be too strong to infer that exact sequence on a real board from the absence of a file. The build log and the contents of the delivered image have to supply that evidence.

## The difference between copying and installing

A third fault in the exercise is a package that was copied but never installed. It is an easy case to miss in a review based on searches through a build log. The package name appears in a successful step, and a reviewer can move on without asking what that step actually did.

Here the copy step leaves an archive available to the builder. The driver needs a file from inside it. The checker asks for installation before the image is sealed and then checks for the resulting file. A test even moves installation after sealing, where it is too late to affect the inventory being reviewed.

This is a teaching case I added to the two board observations. It gives me a compact way to explain why a build recipe and an inventory are complementary. A recipe describes the intended production of a file. Inspecting the output tells me whether the file arrived. Neither observation tells me when the running kernel could first read it.

## When delaying the driver would cost too much

Suppose the device had to carry traffic needed to mount the final root. Waiting for that mount before making the driver usable would introduce a circular dependency. In that design I would consider putting the firmware in an early filesystem and checking that the driver could reach it there.

That alternative would give the early consumer a place to look, with a maintenance cost. I would need to know which copy gets updated and how to verify that the early environment and the final root agree where they should. It is an option I would revisit if the startup requirement changed.

For the existing arrangement, the acceptance test I want begins with a cold boot from the assembled image and no manual file placement. I would follow automatic loading through the firmware request and interface creation, then exercise actual data transfer. I would also check the separate regulatory dependency on its own terms. A host program reading a JSON list has no evidence about those outcomes.

These days, when I see a device in an enumeration listing and a file in a completed image, I write down the event that is supposed to connect them. On the earlier board that event happened before the file was reachable. On the later one we first had to put the consumer back into the image. Asking who made the first request, and when, gave me a much better starting point than another search through the filesystem after boot.

## Explore the example

[Source](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/04-rootfs-order/src/check_boot_order.py)

[Early request test](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/04-rootfs-order/tests/test_check_boot_order.py#L16)

[Missing module test](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/04-rootfs-order/tests/test_check_boot_order.py#L24)

[Copied package test](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/04-rootfs-order/tests/test_check_boot_order.py#L31)

[Unrelated module test](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/04-rootfs-order/tests/test_check_boot_order.py#L62)

[Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/04-rootfs-order/ADR.md)

## Source Code & Tests

[C11 Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/04-rootfs-order/src/check_boot_order.c)

[C11 Unit Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/04-rootfs-order/tests/test_boot_order.c)

[Python Reference Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/04-rootfs-order/src/check_boot_order.py)

[Build & Run Instructions](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/04-rootfs-order/README.md#c11-host-exercise)

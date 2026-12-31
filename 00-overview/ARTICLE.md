# What Does a Vendor BSP Leave to the Board Engineer?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](../README.md) · [Overview ADR](ADR.md)

![From the sensor driver through the active route to frame layout](cover.png)

*I followed an RK3588 system from a verified flash through camera bring-up and deployment checks. The most useful questions came from the places where one piece of software handed responsibility to another.*

A flashing utility had just told me the write was good. The next thing I had to explain was a kernel panic.

Both observations held up. The utility had done its job, and Linux had tried to use memory that the boot process described as available. The catch was that the loader running during programming could differ from the one that set up memory on the next boot. To understand why a verified write had left us with a machine that could panic, I had to find out which loader actually ran each time.

That experience is my answer when someone asks how much engineering remains once a vendor supplies a board support package, or BSP. I can point to a substantial amount of work that was already done for us. I can also point to the exact place where the reference configuration stopped answering a question about our hardware.

I put together a series of short labs around those questions. The setting is an RK3588 Linux system for object detection. The examples use invented data, so you can run them on a laptop with Python and trace a rejected input to the passing regression test that explains why it was rejected.

## What I could start with

Early memory initialization was available in supplied binaries. There were drivers for the camera path and a reference device tree showing how parts of the system fit together. When we needed to try a modified kernel, the bootloader already had a way to run an image from RAM.

Those facilities shaped the choices we had. In the memory investigation, for instance, selecting a different supplied binary for a particular configuration was a practical option. The engineering work included making that selection part of the intended image and checking the map that appeared after reset. I would describe that experience quite differently from writing the initialization code.

I use a similar distinction when reviewing an unfamiliar BSP. If a vendor shows a working camera on a reference board, I want to know which path the demonstration used. Then I can compare it with the route our application will depend on. A video on a display is useful evidence. I still need to know which output produced it before I can tell an application engineer where to get a frame.

One question I like to ask early is who can change a component when the board differs from the reference. A binary that works for the intended memory population can save a great deal of integration effort. A binary with uncertain coverage leaves me dependent on a test I may have to arrange or a fix I may have to request. I would ask what has actually been qualified and how a replacement can be obtained before treating that dependency as settled.

## The question that changes the test

Take a camera sensor that responds when the driver asks for its identity. I would keep that result in a bring-up log because it establishes a useful starting point. Now suppose the application team needs a frame. The next evidence I want is a connected route to a capture output. If that link is missing, trying another color conversion in the application is unlikely to teach me much.

Even with a valid route, the first consumer can make an ordinary mistake about the distance between rows. A driver may supply padding at the end of each row. The width of the visible picture alone would then give the application the wrong place to start reading the next line. That is why a small exercise in this series includes a grid of invented pixels alongside a drawing of a camera path.

I like this example for a design review because two engineers can both be right about the same picture. The person who brought up the camera can show a recognizable image. The person reading a buffer can show that the next row is displaced. A clear description of the handoff gives them something specific to compare before either starts changing code.

## How I use the lab

Each folder opens with a short walkthrough. I suggest running the example that passes first, then opening the next input in a text editor before running it. Try to predict which observation should make the program stop. If your explanation differs from the one it prints, the test and the decision record are close enough to read together.

The first exercise uses a bank whose last usable block is nineteen. A request starts at nineteen and asks for two blocks. Checking only the starting point gives a reassuring answer. Following the whole request across the boundary shows why the second block matters. The numbers belong to the exercise, and you can change them without needing to know anything about the actual board layout.

You can read the folders in order or start with the symptom in front of you. The first group is especially useful if you have a board that appears to be making progress but keeps failing just past the point you last checked.

## From reset to a usable device

[01. Why Did the Kernel Panic After a Successful Flash?](../01-ddr-handoff/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/a3fc5d84528ca07e3c3946bdb8fa1421c6ca9627/01-ddr-handoff)

Follow an allocation back to the memory map handed to Linux. The case I would try after the overrun is the one where every request fits. An earlier workaround could keep the machine moving by hiding a bank, and a passing request list alone would miss the loss of usable memory.

[02. Which PCIe Controller Owns This Lane?](../02-pcie-routing/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/a3fc5d84528ca07e3c3946bdb8fa1421c6ca9627/02-pcie-routing)

I had a convincing reset signal and an unhelpful assumption about numbering. Trace the endpoint through the physical lane and the PHY reference. Once the route changes, it is worth asking which earlier attempts still tell you anything about that particular device.

[03. When the NIC Says the Checksum Is Good](../03-rx-integrity/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/a3fc5d84528ca07e3c3946bdb8fa1421c6ca9627/03-rx-integrity)

A basic exchange worked while a larger receive could stall. Compare the device verdict with a check of the bytes available to software. A successful retry is worth recording alongside the first discrepancy, especially when you still have an open question about its physical cause.

[04. Why Was the Firmware Missing from a Complete Image?](../04-rootfs-order/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/a3fc5d84528ca07e3c3946bdb8fa1421c6ca9627/04-rootfs-order)

One device needed a file before its filesystem was mounted. In a later case the driver module itself was absent. Both endpoints could appear during enumeration. Putting the build order beside the boot order helps explain why those cases called for different interventions.

## Following a frame and the system around it

[05. Which Video Node Feeds the Detector?](../05-camera-handoff/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/a3fc5d84528ca07e3c3946bdb8fa1421c6ca9627/05-camera-handoff)

A sensor could answer while the graph still lacked a link. Once the picture was available, I had to explain which output the application should use. The lab proposes a frame description with enough information to find the start of the next row and decide when a buffer can be returned.

[06. What Changed Inside the Release Image?](../06-image-diff/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/ac0f2fc1c3361d8c287df38307ff260fbfb1bf29/06-image-diff)

A small package request brought a much wider set of potential changes into view. Start by repacking an unchanged baseline. That control helps explain a difference in the package header before you compare the payload and decide whether the intended addition stayed within scope.

[07. Measuring DDR Activity on RK3588](../07-dfi-snapshot/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/a3fc5d84528ca07e3c3946bdb8fa1421c6ca9627/07-dfi-snapshot)

An extra query could disturb counters already used by the memory controller policy. The investigation led to a shared snapshot. In the lab, independent readers can agree on every sample they have in common while still leaving substantial time unobserved. The counts stay raw and describe activity across the system.

[08. Testing a Modified Linux Kernel Without Replacing the Installed Image](../08-ram-boot-verification/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/cd5b9a18f01c65c58a93f528106a69ce615da5d4/08-ram-boot-verification)

A transfer stopped before the board received the trial image. The original kernel came back, just as I hoped it would after a successful experiment. Look at the observations in the middle of the trial to decide whether the modified kernel ever ran.

## What happens on the next run?

[09. Designing a Restartable Offline Linux Installer](../09-offline-install-retry/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/a3fc5d84528ca07e3c3946bdb8fa1421c6ca9627/09-offline-install-retry)

Run an installer again and an empty action list can be the right result. The exercise checks it against the state left by the previous run. It also preserves a separate question about the clock, since restoring a saved time after reboot can leave actual timekeeping unresolved.

[10. Restoring the Host Network After Device Provisioning](../10-host-network-restore/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/a3fc5d84528ca07e3c3946bdb8fa1421c6ca9627/10-host-network-restore)

A successful installation still left the workstation to check. A new wireless lease could be legitimate. A temporary setting left behind was a different matter. The lab asks who owns a recovery record before accepting evidence that cleanup completed.

[11. Debugging an Xorg Initialization Conflict](../11-xorg-screen-init/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/ac0f2fc1c3361d8c287df38307ff260fbfb1bf29/11-xorg-screen-init)

Two builds stopped at the same property access during display startup. The regression I care about includes a valid property after an unavailable array. A change that merely exits the loop early could avoid the crash and quietly drop that later property.

[12. When SD Bus Width Changes CRC Errors](../12-sd-bus-width/ARTICLE.md) · [Lab folder](https://github.com/ahan-web/rk3588-linux-platform-engineering/tree/ac0f2fc1c3361d8c287df38307ff260fbfb1bf29/12-sd-bus-width)

The card responded to commands before a data read failed. A narrower configuration gave us a temporary way forward. An empty cell in the comparison still matters because it limits what I can say about the effect of the clock and the cause of the failure.

## What I would bring to a board review

I would start with a single claim someone expects the board to support. Suppose the claim is that an application can receive a camera frame after a fresh boot. I would like to see which image was running, how the intended output was identified and what the consumer received. If the last observation is a sensor replying to a request, I know where the next test needs to begin.

For a change to an existing system I would add a question about the next run. Did the machine get back to a state we understand? That question came up after a temporary kernel boot and again when a provisioning tool changed the host network. The second time, the machine I needed to ask about was the one sitting beside the board.

I ask something similar about the next build. Does the image contain the components I expect? In four of these cases the needed piece was already known, or had worked on a board, and an image still did not contain it. A loader, a kernel module, a tuning file and a patched package each went missing in a different way. I now treat a working board and a correct image as separate results.

The examples are deliberately small enough to reveal their assumptions. A program can compare two labels that stand for image digests. It cannot tell me whether anyone measured the right files. A program can reject a claim of a successful write after a failed read. It cannot tell me which line on the board to inspect with an instrument.

That is the part of BSP work I most want to make visible. The supplied components make an investigation possible. The board engineer has to decide which observation would settle a particular question, carry that observation into the next build and leave a clear record of what remains open.

## Source Code & Tests

[C11 Source and Test Index](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/README.md#reading-order)

[C11 Verification Script (check-c.sh)](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/check-c.sh)

[Python Lab Guide](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/README.md#run-any-lab)

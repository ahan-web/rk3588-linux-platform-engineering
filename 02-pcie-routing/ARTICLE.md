# Which PCIe Controller Owns This Lane?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![The wired endpoint connects to port-1 through lane-2](cover.png)

*I knew which signal reset the endpoint. I still had to prove which controller could reach it.*

I had the reset signal for the PCIe device. That felt like a fairly strong piece of evidence when I looked back at the link that would not train. The signal belonged to the right endpoint, and a controller with a familiar number was waiting in the device tree. The combination looked plausible enough to keep testing.

The number was doing more work in that reasoning than I realized. I had assumed the physical lane and the controller with the same number belonged together. On this RK3588 layout, following that assumption took the experiment down a different path.

The difficult part of discovering the mistake was deciding what to do with the earlier results. We had spent time getting those results, and the link really had failed to come up in those trials. How much did they tell us about the device we wanted to use?

## The part of the drawing I had stopped reading

A reset signal is a useful place to start because it gives the endpoint a recognizable connection to the rest of the board. Once I find the device on a schematic, I can trace that signal back and compare it with the group selected by the software. That work still has value after a routing mistake.

The trouble comes when I let the reset trace stand in for the data path. I can have the correct control signal for a device while asking another controller to establish a link. Nothing about the endpoint receiving a reset establishes where the high-speed pair goes.

For the data path, I need to follow the lane through the available routing choices. A drawing may give me a label on a physical connection. A controller table tells me which combinations are available inside the system on chip. A device tree reference selects a PHY for a controller. Each has a useful naming scheme for its own purpose.

I find it helpful to imagine erasing the digits from those names. Could I still explain why a particular controller should be enabled? If the explanation survives because I can follow the connections and the selected mode, the digits can go back on the page. If all I have left is a pair of similar-looking labels, I have found an assumption to check.

## What I expect from the reference design

The SDK gave us working pieces to start with, including PCIe drivers and a reference device tree showing how controllers referred to PHYs. A reference design is especially helpful when I need to understand how a binding is expressed and where related configuration lives.

The board drawing answers a different question. It tells me which connection the hardware designer intended to use on the layout in front of me. A perfectly sensible reference configuration can describe a route that goes somewhere else on a custom board. The reference can even look internally consistent while being completely unsuitable for that endpoint.

I want the revision of the drawing and the assembly under test to agree before spending much time on this comparison. Otherwise a detailed trace can give me a beautifully documented result for a board I do not have. This is a cost of doing the route review that is easy to overlook when estimating bring-up work.

The missing comparison came from the wireless device. The wired investigation was on hold, waiting for electrical measurements. Tracing the wireless endpoint led to the very controller we had been using to test the wired one.

For this investigation the useful comparison brought the multiplexed path in the drawing together with the controller table and the PHY references in the device tree. Pin control provided another check against the expected reset group. Reconciling those views led the project to change which controller was active.

That was board integration work. The existing driver could only operate on the resources selected for it. I would have had very little basis for changing the driver's link handling while the identity of the link was still in doubt.

## Which experiments still count?

The earlier attempts had exercised another route. That sounds obvious once the connections are drawn together, but it changes the meaning of a whole page of troubleshooting notes.

Reset was only one of the things we varied. We also changed the clock request, the link speed and the way the board was started. A component was reworked and a second board was tried. The link stopped in the same state every time. Along the way we trusted a schematic revision that did not match the board and replaced a correct reset pin with a wrong one. Putting the right pin back changed nothing we could see, because the controller was still the wrong one. The unchanged symptom gave no sign that one of the two mistakes had been corrected.

Repetition made this harder to see. The same result on a second board looked convincing while adding very little evidence about the wired endpoint we meant to test. I would keep the observations with the configuration that produced them and remove them from any count of failures attributed to the intended device.

There is a practical benefit to doing this explicitly. Someone returning to the investigation later can see why a previously exhausted line of inquiry has become worth pursuing again. A timing question may still be open on the corrected path even though the old notes contain many attempts at answering it.

In this case, after the mapping correction the wired device established a link and basic communication worked. The wireless device was enumerated separately. I keep the two results distinct. A device appearing during enumeration is a useful observation even when there is still plenty of work to do before an application can use it.

## A route review on a small table

For the public exercise I made up a pair of devices and gave each a lane and a reset group. The inputs are a wiring table and a small JSON description of a selected configuration. None of the labels reproduce a board connection. I wanted a reader to be able to work through the entire example with a pencil.

Start with the wired row. It asks for lane-2 and a reset group called amber. Hold on to amber for a moment. Look through the PHY table for the entry connected to lane-2. Its name is north. Now look for an enabled controller that refers to north. The one you find is port-1.

At this point the numbers disagree. That makes a useful pause in a code review. I can point to the exact entry that joins the lane to the PHY and the entry that joins the PHY to the controller. The controller also selects amber. I have a complete explanation for accepting this route despite the numbering.

The radio row takes the other path. In a drawing the two lines cross, and there is no junction at the crossing. Drawing that small detail correctly matters. An accidental dot in the middle would imply a shared connection, which has a separate meaning in this exercise.

Now keep the wiring table in place and swap the controller references using the alternative tree file. The controller numbers line up neatly with the lane numbers. Each lane still leads to an active controller. A checker that stopped at finding a path would give us a reassuring result.

Follow the reset groups through the same comparison and the problem becomes visible. The wired endpoint now meets a controller configured for teal, where the drawing requires amber. The radio sees the opposite mismatch. The program prints the device and lane along with the observed and expected groups so that the reader can walk back to the conflicting entries.

## A path can be possible and still be unusable

The next fixture leaves the original controller configuration alone and puts both devices on the same exclusive lane. Looking at only the first row gives a completely plausible answer. I need to remember the lane assignment when I read the second row.

This is why the example checks for duplicate claims in the wiring before reviewing individual routes. A conflict between devices deserves to survive in the output even if one row also has a reset mismatch. Correcting a reset group alone would still leave two devices competing for the same resource.

There is a related question on the software side. How many enabled paths reach the lane? With none, the route is missing. With more than one, selecting the first entry in a file would make file order decide the answer. The tests cover both cases, including an extra controller that agrees on the reset group.

Those choices describe the rules of a deliberately small example. A real design may share a reset or use a switch, and the available routing modes deserve their own review. The script has no way of telling whether a description was transcribed correctly. Feeding both tables from the same mistaken assumption could give me a clean result and exactly the original problem.

## When I would reach for the instruments

I would still want electrical measurements if the link stayed down after the route review. Power and the reference clock matter, and the reset waveform may tell a story that a configuration file cannot. Starting with those measurements is a reasonable alternative when there is already good evidence about the connection.

Here the mapping changed where I would look and how I would interpret a quiet signal. Before probing, I would compare the reviewed configuration with the device tree actually in use. A successful build leaves room for an older artifact to run. Then I would check whether the intended controller negotiates a link and whether the expected endpoint appears behind it.

For an object detection system, the result that ultimately matters may involve a sustained flow of data. Getting a small exchange through the wired interface gave us permission to ask that next question. It could say very little about integrity over a large receive workload. That distinction became important in the next part of bring-up.

The change I have made to my own review habit is small. Before repeating a failed experiment, I try to finish a sentence explaining how the thing I am changing reaches the thing I am observing. On this board, the reset trace gave me a convincing beginning to that sentence. Following the lane all the way back to the active controller was what allowed me to finish it.

## Explore the example

[Source](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/02-pcie-routing/src/check_route.py)

[Routing tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/02-pcie-routing/tests/test_check_route.py#L12)

[Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/414db83f5d240acc795853f9cd857447cc71a0a1/02-pcie-routing/ADR.md)

## Source Code & Tests

[C11 Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/02-pcie-routing/src/check_route.c)

[C11 Unit Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/02-pcie-routing/tests/test_route.c)

[Python Reference Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/02-pcie-routing/src/check_route.py)

[Build & Run Instructions](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/02-pcie-routing/README.md#c11-host-exercise)

# When the NIC Says the Checksum Is Good

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![Two checksum verdicts on the same bytes and a successful retry](cover.png)

*A stalled receive led me to compare the device verdict with the bytes available to software.*

Once the wired interface could exchange data, I had a fairly persuasive answer to the PCIe question that had occupied me during bring-up. The endpoint was reachable. For an RK3588 system intended to run object detection, that was a useful milestone. It was also a poor place to stop testing the network.

A larger receive could stall. That observation was awkward to fit alongside the successful small exchanges. I could repeat a basic communication check and come away with very little insight into what had just gone wrong during the longer transfer.

The question that eventually mattered was surprisingly specific. When the receive path indicated that a checksum was good, what would an independent check of the bytes available to software say about the same data?

## What a small exchange buys me

I still like a short communication test early in bring-up. It gets me past a long list of ways an interface might fail to do anything useful at all. It is quick to repeat after a configuration change, and the result is easy to explain to someone working on another part of the system.

The difficulty is deciding what weight that result should carry. A small exchange gives a fault relatively few opportunities to appear. It may also exercise the receive path quite differently from a longer stream. Without a clear understanding of the failure mechanism, I have no basis for translating success on one workload into a reliability claim about the other.

Even a completed transfer needs a definition of success. For a repeatable test I want to know whether the receiver got the expected content, whether recovery was needed along the way and whether the run actually finished. A single completion message can conceal an interesting distinction between an uneventful receive and one rescued by retransmission.

I found it useful to keep that distinction in mind when looking at checksum offload. The setting affects which evidence the receiving software relies on. Changing it could affect the outcome without removing the condition that produced a bad packet in the first place.

## A comparison with one setting changed

The project ran a controlled comparison on the same board, in the same session, with the same transfer script. The change was confined to receive checksum offload. The case with offload enabled showed failures under the test conditions. With receive offload disabled the comparison passed.

I would keep the receive direction in the description every time I report that result. A broad statement about turning off network acceleration would make it hard for another engineer to know what had actually been compared. It would also invite changes to unrelated settings during a reproduction attempt.

For a repeat of the experiment, I would keep the payload and direction fixed, record the driver in use and read back the effective feature state before each run. I would also keep a record of which runs included diagnostic instrumentation. A run that spends extra time examining a buffer is a different observation environment, even if the transfer command is identical.

The comparison gave us a practical reason to use software verification. It left an interesting puzzle. If a change in who verifies the checksum matters, can we find a receive where the verdict made available by the device disagrees with the data the host sees?

## Where to look for the first disagreement

Imagine looking only at a buffer late in the receive path. A fresh checksum calculation disagrees with the positive indication that came with the data. Several explanations can fit that observation. The bytes may have changed since the indication was generated. The interpretation of the indication itself may deserve review. The independent calculation also has to cover the right data.

I wanted a comparison closer to the point where software first had access to the receive buffer. The project used separate diagnostic instrumentation to check the original DMA buffer, compare it with an immediate copy and follow the bytes into a later buffer. Checking before aggregation mattered because the observation needed to refer to the same unit of data.

The immediate copy has a fairly humble job. It gives the later comparison a reference. If a difference first appears between the copy and a later buffer, I have a reason to inspect that interval. If the independent checksum is already wrong on the original and the copies agree, a theory that requires the first change to happen during the later copy has a problem.

In the observed case, the disagreement was already present when the original buffer was checked. The byte comparisons did not reveal a change between that observation and the copies. The receive indication had said the checksum was good.

That last sentence needs a careful reading. The earliest software observation in this experiment is still downstream of activity we could not see with those comparisons. Calling the buffer “original” is a convenience for identifying a point in the driver. It does not give me a recording of the bytes at every earlier instant.

We could examine one stretch of the path before that first observation. PCIe offers an end-to-end CRC that is generated at the sender and checked at the receiver. With generation enabled on the interface and checking enabled at the host's PCIe port, the mismatch happened again and the port reported neither a CRC error nor a link error. Corruption between those two points became less likely. We could not rule out corruption before the CRC was generated.

It is also possible for an instrumented check to have its own assumptions about packet boundaries or how a status field should be interpreted. I would review those assumptions before making a claim about a particular piece of silicon. Agreement between copies is useful because it narrows a question about changes between sampled points. Its reach ends at those points.

## Recovery that leaves the evidence intact

With software verification, recovery by retransmission was observed. That helps explain how the application could see a better result even while bad input remained a concern. Detecting a problem can give the transport a chance to recover from it.

I wanted the public example to preserve both observations, so I made one row in a synthetic CSV represent the first receive attempt and gave the retry a separate field. The row includes a device verdict and an independent verdict. The remaining comparisons tell us whether the original and the immediate copy match and whether the later bytes still match that copy.

In the disagreement fixture, the device says good and the independent check says bad. The copies agree. A retry succeeds. Running the example still gives a nonzero exit and prints the disagreement next to the recovery outcome.

This sometimes sounds excessively strict until I specify which question the program answers. I want to know whether the observations contain an integrity issue worth investigating. A delivery report could reasonably mark the recovered transfer complete. If I let that report overwrite the first verdict, I lose precisely the evidence I need to decide whether the mitigation is still doing useful work.

A different fixture starts with two good verdicts and introduces a difference after the immediate copy. That result calls attention to a different stretch of the path. It would be a mistake to file every changed buffer under a device checksum problem simply because the investigation started there.

The quietest fixture has a blank where the independent result should be. I find this one particularly valuable in review. A comparison against the word “bad” alone would let a blank through. The classifier asks for an explicit observation and reports insufficient evidence when it cannot find one. It can still preserve a known byte difference elsewhere in the same row.

These are invented observations. The program never opens an interface and performs no packet arithmetic. I wrote it to make the classification easy to dispute in a unit test. Producing trustworthy observations to put in a row like that is a separate engineering problem.

## A setting that survives the next boot

Finding a useful setting created another piece of integration work. A command triggered by an interface event had run into a naming change. That is a particularly inconvenient place to depend on the current name of a device. The setting I see after typing a command by hand may be different from the one the system reaches on its own.

The project moved to a .link policy matched to the driver using the operating system's existing link configuration support. The effective setting was checked after restart and after power was removed and restored. Those checks addressed whether the mitigation would be applied without someone at the console.

I would still ask for two separate pieces of evidence when accepting an image. Show me the effective feature state after startup. Then show me the integrity result for the intended workload. A policy can match exactly as intended while the workload fails for another reason. A clean transfer can also happen on a boot where the policy never matched.

## Questions I would keep open

There is a cost to having the CPU perform work that the interface was expected to handle. I do not have a sustained CPU cost measurement for this case. For an object detection workload I would want to run the receive test alongside the intended application and examine resource use together with data integrity before deciding how much headroom remains.

Switching drivers looked like a direct way to find out whether the driver was involved, and the alternative produced a long clean run. That result was discarded. The traffic had arrived through another interface on the same network. Correcting the route did not rescue the experiment either, because this driver never reported a checksum as verified by the device. Without a positive verdict there was nothing for the independent check to contradict. Patching the driver to report one would have added a change that needed its own validation first, so the comparison ended there.

The exercise includes that situation as a row with clean bytes and no device verdict. The classifier answers with insufficient evidence. A controlled comparison that changes the relevant hardware or examines the electrical conditions would address questions that a driver setting alone cannot reach. The existing observations leave room for causes on the board and within the device, as well as questions about how their interaction is observed.

A board or driver change would be a good reason to repeat the controlled workload. So would an application change that leaves much less CPU time available. I would keep the original observations even if a later system passes with offload enabled. They explain why the policy exists and what evidence would justify revisiting it.

The most useful result for me was being able to give two different answers with confidence appropriate to each. We had a mitigation that helped recovery under the conditions we tested. We still had work to do to locate the physical source. Keeping the first bad verdict beside the successful retry made it much easier to explain how both statements could be true.

## Explore the example

[Source](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/03-rx-integrity/src/classify_rx.py)

[Classification tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/03-rx-integrity/tests/test_classify_rx.py#L17)

[Missing verdict test](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/03-rx-integrity/tests/test_classify_rx.py#L49)

[Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/03-rx-integrity/ADR.md)

## Source Code & Tests

[C11 Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/03-rx-integrity/src/classify_rx.c)

[C11 Unit Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/03-rx-integrity/tests/test_rx.c)

[Python Reference Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/03-rx-integrity/src/classify_rx.py)

[Build & Run Instructions](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/03-rx-integrity/README.md#c11-host-exercise)

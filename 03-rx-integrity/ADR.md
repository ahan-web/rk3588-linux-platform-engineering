# When the NIC Says the Checksum Is Good

## Context

An RK3588 platform passed basic communication while larger receives could stall. The existing driver offered RX checksum offload and the operating system provided link policy support. Reliable delivery mattered even when the underlying fault remained unresolved.

## Decision Drivers

Protect the received data, isolate the changed setting and keep the mitigation effective across interface naming and restarts. Preserve evidence of the first failure.

## Considered Options

- Keep RX offload. This avoids some CPU work but trusted a positive indication that disagreed with independent checks under the observed conditions.
- Disable RX offload through an event command. This can test the mitigation quickly. Interface renaming interfered with applying the command reliably.
- Look for the cause with an alternative driver. The traffic in one clean run had arrived through another interface. A correctly routed run could not settle the question either, because that driver reported no hardware verdict for this device.
- Use a driver-matched link policy. It avoids depending on a transient interface name but requires checking the match and budgeting for software verification.

## Decision and rationale

Keep the driver and disable RX checksum offload through a .link policy matched to it. The controlled comparison supported this mitigation. Separate instrumentation found a disagreement already visible in the original buffer. It appeared again with PCIe end-to-end CRC generation and checking enabled and no CRC or link error reported, which makes corruption between those two points less likely. A new CSV classifier illustrates how to preserve those observations.

## Consequences

Software verification enabled recovery by retransmission in the observed case. Sustained CPU cost remains unmeasured and the physical source remains open. Verify policy persistence and transfer integrity independently. Repeat the workload with resource measurements after driver or board changes or if CPU headroom shrinks.

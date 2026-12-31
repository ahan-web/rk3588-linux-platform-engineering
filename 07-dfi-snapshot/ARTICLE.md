# Measuring DDR Activity on RK3588

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![A synthetic DDR trace covers 15 of 50 ticks and leaves 35 unknown](cover.png)

*I wanted to watch memory activity while the camera and detector ran together. First I had to find out what reading the counters would do to the next observation.*

There is a question I now ask before adding a column to a performance log. Who else is reading this counter, and what happens to their next reading when I take mine?

On RK3588 I was interested in the overlap between camera work and object detection. There was already a memory load indicator available to the system. It was tempting to put that value beside the application timeline and see what happened. Looking at how the memory controller used the indicator made me reconsider what I could learn from it.

## A useful answer to a different question

The dynamic memory controller, or DMC, had a policy for adjusting memory frequency. The existing code collected channel counters from the memory interface through the DFI driver. For its load decision it could select the busiest channel. That gave the policy a reason to respond when one channel was busy even if another had plenty of room.

To see what gets lost in that choice, imagine two channels drawn as bars on a page. Make the left bar tall and the right bar very short. Now raise the right bar until it almost reaches the left one. The tallest bar stays exactly where it was. Someone who receives only its height cannot tell which of those drawings you made.

The policy had a use for that height. I wanted to keep both bars. Even if I could sample the selected load value very often, the other channel would still be missing from each observation. Increasing the number of rows in my log would do nothing to recover it.

There was a second limitation I wanted to keep in view. A channel is shared by work taking place across the system. A count that changes while inference is running could also reflect activity elsewhere. The fact that I have an application timestamp beside a memory observation gives me a way to look for overlap. It gives me no ownership information about the underlying requests.

## The reader was part of the measurement

Following the existing load query showed that it could restart the counters. That matters because an observation has a beginning as well as an end. If another reader gets a chance to restart counting between those points, the next value can describe a different interval from the one I thought I was measuring. Our own logging script was one of those readers. It polled the load value periodically, so it was changed along with the kernel to read the shared snapshot described below when one is available.

Here is how I reason about that problem. Imagine a producer that expects to collect a count at the end of a regular interval. A curious observer comes along midway through and takes a reading that also restarts collection. When the producer comes back at its usual time it may see only the work since the observer intervened.

A perfectly accurate clock on the observer would let me describe when I interfered. It would do little to restore the original observation. I wanted a way to look at the values the established collector had already obtained while leaving it responsible for the next interval.

The integration involved changes to the kernel configuration and the DMC and DFI code. At the point where the existing driver read the counters, the modified path copied the values into a shared snapshot. A read-only sysfs interface exposed that observation to user space. Reading the copy did not require the observer to stop or restart the counters independently.

That distinction is narrower than a claim that instrumentation costs nothing. Copying and publishing data still involves work. To investigate any effect on a particular workload I would need board measurements under comparable conditions. The architectural benefit I can describe directly is that a second reader no longer needs its own counter restart to obtain the values.

## Why I needed a sequence number

Suppose a collector wakes up twice while the published snapshot stays the same. It can accurately report two successful reads. If I add the counts from both rows, I credit the system with the same work twice. In a quiet stretch this bug can be hard to spot because adjacent genuine observations might also happen to have equal counts.

That is why comparing the values themselves is a poor way to decide whether a snapshot is new. I want an identity assigned by the producer when it publishes the observation. The interface included a sequence number together with valid time, frequency transition state and raw readings for the channels.

Now I can make a useful distinction in the log. The time at which my process managed to read a file describes the process. The sequence tells me which observation it obtained. Keeping those ideas separate also helps when a process wakes up late. A jump in the sequence can reveal work in the observation path that my log never captured.

On the board, two independent collectors read the shared observations. The comparison involved matching values for the same sequence and checking totals over valid intervals. I find it useful to think through what each comparison could catch before interpreting the outcome.

If two readers give different channel values for one sequence, I need to investigate whether they received a consistent record and interpreted it the same way. If the individual records agree but totals differ, I would first inspect which sequences each reader included and how often. Their wakeup schedules could be quite different while their common observations remained entirely consistent.

## Agreement can leave a large hole

There is an uncomfortable result that survives both of those checks. The readers can agree on every observation they share and compute identical totals while covering only a small part of the period I care about.

Some runs had low valid-time coverage. A separate timer experiment explored collection under different conditions. I keep that experiment separate because changing when collection happens changes one of the conditions I was trying to preserve. It would be misleading to fill holes in one run with observations from another and report the result as a single continuous measurement.

When I look at a total now, I want the amount of time behind it close enough to read in the same glance. A short valid interval and a long quiet interval can both produce a small total. They call for very different explanations. In the first case there may be a great deal of activity that I simply missed.

## Reading a fictional trace by hand

I made a small CSV example to work through the accounting without a board. It uses invented ticks and two channels called A and B. Each row gives an interval count for the valid portion of that row. There is no need to take differences between successive counter values in this exercise.

The first observation covers ten ticks and contributes nine counts on A and two on B. The next row is an exact reread. You can draw a second mark above the first interval to represent the second read, but the timeline itself gets no longer. The totals stay put.

The following interval carries a transition flag. The exercise takes a conservative approach and excludes that whole interval even though the row has numbers in it. The next row has zero valid ticks. Including its counters would add activity without any supporting observation time. I leave those counts out too.

There is then a gap in both sequence and time. The last interval spans ten ticks, of which five are valid. Its counts are three and four. The input says those counts already belong to the five valid ticks. Multiplying them by one half would apply an extra adjustment for which I have no evidence.

Add the accepted rows and you get twelve raw counts on A and six on B. Only fifteen ticks out of fifty are covered. The other thirty-five ticks are unknown. All of these numbers belong to the synthetic example, and the elapsed span runs only from the first supplied start to the last supplied end.

The companion trace, complete.csv, makes a different point. A stable interval with positive valid time and zero counts contributes to coverage. It gives me a real observation of zero in the model. If I replaced the missing interval in the first file with such a row, the count totals could stay unchanged while my claim about the observed time became stronger. That is why the tests check both.

## What the negative cases protect

A repeated sequence with different values causes an error. I could keep the first reading or the last one and get a clean-looking table, but I would lose the evidence that the two records disagreed. The checker also rejects overlapping intervals, since the example gives me no way to separate the counts that belong to the overlap.

A file without any valid observations fails explicitly. I would find a pair of zero totals especially easy to misread in that situation. A failed check keeps the lack of evidence visible when someone picks up the results without seeing the original trace.

In the host test I vary how often the same synthetic rows are reread. That checks the accounting rule. Only the board experiment involved independent readers of a live kernel snapshot.

The example assumes one uninterrupted sequence of producer identities. If a reboot resets that identity, I would split the trace at the reset. A change to the memory configuration or frequency policy would also send me back to the definition of a valid interval before I compared totals across runs.

## The unit I am willing to print

I keep the channel values in raw counts. A busiest-channel ratio cannot tell me the activity of the channels it discarded. For the raw counters I would need a verified interpretation of what advances each counter and how that maps to transferred data before reporting a bandwidth figure. The exercise supplies no such calibration.

For later work on object detection, I would start with the same question about ownership that came up at the beginning of this investigation. Which component owns collection, and which parts of the system could contribute to the result? A shared snapshot helps with the first question. The second still calls for a separate experiment if I want to attribute traffic to a particular device.

That leaves me with a result I can use. I can point to the intervals I observed, compare what two readers saw and show the gaps alongside the totals. When the gaps are large, the most useful line in the report may be the one that tells me how little of the run I actually saw.

## Explore the example

[Source](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/07-dfi-snapshot/src/check_samples.py) | [Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/07-dfi-snapshot/tests/test_samples.py) | [Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/07-dfi-snapshot/ADR.md) | [Synthetic trace](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/07-dfi-snapshot/fixtures/samples.csv) | [Conflicting reread](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/07-dfi-snapshot/fixtures/conflict.csv)

## Source Code & Tests

[C11 Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/07-dfi-snapshot/src/intervals.c)

[C11 Unit Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/07-dfi-snapshot/tests/test_intervals.c)

[Python Reference Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/07-dfi-snapshot/src/check_samples.py)

[Build & Run Instructions](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/07-dfi-snapshot/README.md#c11-lab--count-each-snapshot-once)

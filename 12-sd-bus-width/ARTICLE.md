# When SD Bus Width Changes CRC Errors

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md)

![SD read results by bus width and clock with one untested combination](cover.png)

*The card answered commands and failed the first read. A blank cell in the test table still limits what I can say about the cause.*

The SD card was there. I could get a response to a command on the RK3588 board, and then the first data read failed with a CRC error. If I had stopped at the point where the host recognized the card, I would have recorded a successful bring-up for a storage path I could barely begin to use.

I tried another card. The same separation between a command response and a failed read appeared again. At that point I had a useful place to start a comparison. I could ask which changes affected the first transfer while keeping the initial communication with the card visible in the results.

Eventually I had a configuration in which I could write a file and verify its contents. I also had an empty space in my table of test conditions. A summary of the working configuration could easily have left that gap out. It was found only when the table was reviewed again, and it limits what I can conclude about the clock.

## Where I stopped each attempt

For a Linux object detection system, the interesting storage question might eventually be whether the system can keep up with its workload. A performance run would have been premature. I needed to know whether a basic transfer could complete with the expected data before making a larger workload part of the experiment.

I treated the command response as a result in its own right. It told me the host and card had managed that exchange. The read put a different part of the interaction under test. Once the host reported a data CRC error, I had evidence of a transfer integrity problem and very little information about its physical origin.

I stopped before attempting a write in those failing conditions. That decision affects how I read the results today. If someone asks whether writes also failed at the wider setting, the table has no direct answer. The read failure explains why I skipped the write. It cannot supply the outcome of an operation I never attempted.

There is a small reporting detail here that I find worth insisting on. A row can describe a failed experiment even when some columns contain no measurements. I know why that row failed and where it ended. Another row may have no observations at all because I never ran that combination. Calling both rows failed loses the distinction I need for planning the next test.

## Changing the conditions the host used

The platform already had an SD host driver. The settings we changed were in the board's device tree, where I could constrain the bus width and clock. That gave me a way to explore the problem with the existing driver while keeping track of which transport conditions I was asking it to use.

I also checked what the host had actually selected for voltage and timing. A requested setting is useful when preparing a run. Later, when I am trying to explain a difference between runs, I want observations from the host as well. Otherwise I can end up comparing two descriptions of what I intended to test.

Checking the selected voltage answered a specific doubt. The driver source suggested that a wider bus could also let the host try a lower signal voltage. If that happened, width and voltage would change together and the comparison could blame the wrong one. The selected voltage and timing turned out to be the same at both widths, and the wider bus still failed. A difference in the selected signal voltage became a less likely explanation. The selected mode tells me how the host was configured. It does not show how the signals behaved on each data line during the transfer.

I arranged the comparisons around the card in use. For each card I wanted to see the effect of changing the clock while holding width fixed. I also wanted to compare widths at a common clock. Putting these questions into separate rows helped me avoid comparing a successful condition with a failed one that differed in every setting I had available.

## The comparisons that changed my decision

At the wider bus setting the first read failed with a data CRC error at both clock settings I tried. The cards I tested agreed on this behavior. Lowering the clock alone had been an attractive option because it would let me keep the full set of data lines in use. In these attempts it left me with the same obstacle.

At the lower clock I could make the other comparison. With the narrower bus the transfer worked on both cards and I could verify file contents by comparing hashes. Here I had something stronger than a successful return from a write operation. I had checked the result of moving data through the path I wanted to use.

If I had compared only the faster wide condition with the slower narrow one, I would have changed two things at once. The slower wide result is what makes the comparison useful. I could stand at that point in the table and look in one direction to see a clock change and in the other to see a width change.

The second card gave me some protection against building the entire explanation around a single piece of removable media. It still left a great deal in common between attempts, including the host and board. I would be careful about generalizing to other cards or assuming the cards had no influence on the conditions under which an error appeared.

## What the blank cell would tell me

I had no result for the narrower bus at the higher clock. I could already explain why I chose the slower narrow configuration for temporary use. What I could not do was describe the effect of increasing the clock while leaving the narrow configuration in place.

A successful transfer in that cell would extend the range of conditions under which I had seen the narrower path work. It would give me another comparison between widths at a common clock. It would still leave open why transfers at the wider setting had failed.

A read failure there would be interesting for a different reason. I would have a clock change associated with a different outcome even at the narrower width. I would then want to look closely at the timing selected for those attempts before giving width the leading role in the explanation. Either possible outcome would change the questions I took into the next round of measurements.

Those are predictions about how I would interpret a future result. There is no entry for either outcome in the actual observations. When I look back at an incomplete experiment, I find it useful to write down what each possible answer would change. It gives the empty cell a specific purpose and makes it harder to fill by assumption.

## A working setting and a physical explanation

Reducing bus width changes which data lines participate in a transfer. The pattern gave me a reason to investigate the additional lines used in the wider mode. It did not tell me that a particular connection was open or that a waveform crossed a limit. I had neither continuity checks on those lines nor the waveform evidence needed to make that claim.

I would take the failing and working conditions together into an electrical investigation. Being able to reproduce a good transfer on the same setup gives me a reference when deciding what to inspect. I would want to compare what happens during data movement, close to the point where the read fails, with the settings the host reported for that run.

While the cause remained open, I used the narrower setting as a workaround. It gave me a verified path for the work at hand with less room for throughput. I would keep that cost visible to anyone planning a heavier storage workload. The file comparison gave me evidence about data integrity in the tested case. It supplied no measured performance margin for an application.

## Making an honest table executable

I made a separate exercise with fictional cards called amber and blue. Each has a row for every combination of wide or narrow and lower or higher clock. The labels deliberately carry no specific electrical settings. The exercise asks whether the evidence in each row supports the conclusion written beside it.

The checker starts at the command and moves through the recorded stages in order. A CRC error at the read ends the attempt. If a later field claims a successful write, the checker identifies where the record went wrong. That is an error in the account of the experiment, even if the overall row was already labeled failed.

Another fixture gives a passing label to a row with no observations. The checker calls the row untested and rejects the claim. I also made the tests distinguish a write that completed without a recorded hash comparison. There is more evidence in that row than in an empty one, yet it falls short of the verification I asked for.

The normal fixture can surprise people because the checker exits successfully while reporting failed transfers. In this exercise the object under review is the table. An accurate description of a failure is a perfectly good entry. Dropping an inconvenient row altogether also fails the check because the reader would lose sight of a condition that belonged in the comparison.

Try changing the hash result on a successful row to a mismatch while leaving the write outcome alone. The claimed pass now fails for a different reason from the read CRC case. This time there is evidence that a write completed. I would want that fact preserved if I had to investigate what happened to the file afterward.

## Before returning to the wider bus

I would start by completing the missing comparison and preserving the same stopping rule. I would also want the electrical evidence for the additional lines before deciding whether the wider mode was ready to use again. Any proposed fix would need another integrity check at the intended settings.

The card response at the beginning of this investigation was useful once I gave it a narrow meaning. The successful file check deserves the same care. I know which configuration let me get work done, and I can point to the exact comparison that remains open. That is enough to explain the workaround without pretending I have located a physical fault.

## Explore the example

[Python checker](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/12-sd-bus-width/src/check_sd_matrix.py)

[Synthetic input](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/12-sd-bus-width/fixtures/false_pass.json)

[Regression tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/1ea329a21c1e4b26d6856d35a25570c774fb24ee/12-sd-bus-width/tests/test_check_sd_matrix.py)

[Decision record](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/ac7177a135226059703eb874ae2872ab80e222b9/12-sd-bus-width/ADR.md)

## Source Code & Tests

[C11 Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/12-sd-bus-width/src/matrix.c)

[C11 Unit Tests](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/12-sd-bus-width/tests/test_matrix.c)

[Python Reference Implementation](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/12-sd-bus-width/src/check_sd_matrix.py)

[Build & Run Instructions](https://github.com/ahan-web/rk3588-linux-platform-engineering/blob/18494ab330975d939ca77e4bb7d731997845816c/12-sd-bus-width/README.md#c11-lab--audit-a-transfer-matrix)

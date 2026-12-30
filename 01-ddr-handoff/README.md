# Why Did the Kernel Panic After a Successful Flash?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## Reading order

Open [handoff.json](fixtures/handoff.json). Identify the writer and next boot loader separately. Both maps describe the next boot. The writer label is provenance only. Each pair means [start, end) in invented block units. Block 19 belongs to [12, 20), block 20 does not.

Trace each request across the union of declared banks and again across accessible banks. Adjacent intervals can cover one request. A hole breaks coverage. Finally compare both maps in both directions so a quiet loss of usable capacity also fails.

Follow [the checker](src/check_map.py), then [the tests](tests/test_check_map.py). [The decision record](ADR.md) explains the board work behind this new synthetic exercise.

## Build and run

Use Python 3.8 or later from this folder. The standard library is sufficient. Run each line separately. The first fixture command should exit 0 and each subsequent fixture command should exit 1. The last command runs the test suite and should exit 0.

```sh
python3 -B src/check_map.py fixtures/handoff.json
python3 -B src/check_map.py fixtures/overrun.json
python3 -B src/check_map.py fixtures/phantom.json
python3 -B src/check_map.py fixtures/excluded.json
python3 -B src/check_map.py fixtures/two_phantoms.json
python3 -B -m unittest discover -s tests -v
```

## Expected results

| Input | Verdict | Reason |
| --- | --- | --- |
| handoff | Accept | All requests fit both maps, including the last block. |
| overrun | Reject | [19, 21) crosses both upper limits. |
| phantom | Reject | [20, 22) fits the declaration alone. |
| excluded | Reject | All requests fit, but the usable bank [12, 20) disappeared. |
| two_phantoms | Reject | [35, 36) fits the higher of two unusable banks. |

Switching only the writer label leaves each verdict unchanged. The tests also check a gap and an empty request. One test removes the highest unusable bank from two_phantoms and places the request at the top of what remains. The failure moves to the next bank until both are gone.

## Where the analogy ends

The accessible set is supplied as ground truth. It already excludes reservations. A real handoff needs the actual boot banner, the published bank layout, independent access checks and a capacity check. Sampling a few locations and reaching login leave repeated load and temperature coverage open.

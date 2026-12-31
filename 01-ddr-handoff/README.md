# Why Did the Kernel Panic After a Successful Flash?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## C11 host exercise

The writer and the next boot loader are separate labels. Only the boot maps enter the decision. The C checker advances to the furthest reachable end of each half-open interval, then checks both directions for lost or inaccessible capacity. It uses signed 64-bit block indices and rejects negative or empty spans.

[Source](src/check_map.c) · [Types](src/check_map.h) · [Tests](tests/test_map.c)

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. This lab requires exact-width 64-bit integers. C uses typed records for the synthetic inputs. Python reads the fixture files directly.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-01-ddr-handoff.XXXXXX")
  trap 'rm -f "$out/demo" "$out/tests" && rmdir "$out"' EXIT
  trap 'exit 1' HUP INT TERM
  cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/demo"
  "$out/demo"
  status=0
  "$out/demo" --fault || status=$?
  test "$status" -eq 1
  cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/tests"
  "$out/tests"
)
```

The demo and tests exit 0. The block checks that `--fault` exits 1.

The normal run accepts the last block in `[12, 20)`. The fault extends that request to `[19, 21)` and reports both maps. The tests cover all five Python fixtures, including the case where every request fits but a bank disappears. The host takes the usable map as input and never accesses physical memory.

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

# Which PCIe Controller Owns This Lane?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## C11 host exercise

Follow a lane through the PHY table and count enabled controllers before comparing resets. Matching digits alone can select the wrong path. The C checker reports shared lanes and reset errors independently.

[Source](src/check_route.c) · [Types](src/check_route.h) · [Tests](tests/test_route.c)

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. C uses typed records for the synthetic inputs. Python reads the fixture files directly.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-02-pcie-routing.XXXXXX")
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

Expect wired via north to port-1 and radio via south to port-2. The fault swaps PHY references and reports both reset mismatches. The tests cover all three Python input pairs, plus missing and ambiguous paths. The tables assume unique PHY and port names and a fixed mux. This host check cannot establish a live link.

## Reading order

Start with [wiring.csv](fixtures/wiring.csv). Pick the wired device and record lane-2 and reset group amber. Find lane-2 in the PHY table of [tree.json](fixtures/tree.json). That selects north. Find every enabled controller referring to north. Only port-1 qualifies. Check its reset group against amber, then repeat for the radio.

The labels are invented. Each endpoint needs an exclusive lane with exactly one enabled path. Compare the reset group after counting the paths.

Follow [the checker](src/check_route.py), then [the tests](tests/test_check_route.py). [The decision record](ADR.md) explains the board work behind this new synthetic exercise.

## Build and run

Use Python 3.8 or later from this folder. The standard library is sufficient. Run each line separately. The first fixture command should exit 0 and each subsequent fixture command should exit 1. The last command runs the test suite and should exit 0.

```sh
python3 -B src/check_route.py fixtures/wiring.csv fixtures/tree.json
python3 -B src/check_route.py fixtures/wiring.csv fixtures/same_numbers.json
python3 -B src/check_route.py fixtures/shared.csv fixtures/tree.json
python3 -B -m unittest discover -s tests -v
```

## Expected results

| Wiring and tree | Verdict | Evidence |
| --- | --- | --- |
| wiring + tree | Accept | wired via north to port-1, radio via south to port-2 |
| wiring + same_numbers | Reject | port-2 supplies teal for wired where amber is required, and the reverse for radio |
| shared + tree | Reject | wired and radio both claim lane-2. The radio also has a reset mismatch. |

Tests cover zero or multiple active paths and an unresolved PHY reference. Every mismatch is reported in one run, because repairing the first of two independent mistakes can leave the symptom unchanged.

## Where the analogy ends

These tables model a fixed mux choice and separate resets. They cannot establish the live device tree, electrical continuity, link negotiation or enumeration. Verify those on the target and test basic communication. Sustained transfer integrity needs its own experiment.

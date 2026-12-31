# Why Was the Firmware Missing from a Complete Image?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## C11 host exercise

The C checker compares first occurrences on separate build and boot timelines, then checks the sealed inventory independently. A module needs the mount before probe. A built-in driver can probe earlier if its first firmware request waits for the mount.

[Source](src/check_boot_order.c) · [Types](src/check_boot_order.h) · [Tests](tests/test_boot_order.c)

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. C uses typed records for the synthetic inputs. Python reads the fixture files directly.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-04-rootfs-order.XXXXXX")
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

Expect the modular boot to pass. The fault reports `firmware requested before mount` despite the file being present. The tests cover all four Python fixtures, a late retry and a mount just before the request. This host model assumes one endpoint and no early firmware store. It never assembles or boots an image.

## Reading order

Read the invented build steps in [complete.json](fixtures/complete.json) from left to right. Compare the sealed inventory with the recipe. A modular driver needs a built module by assembly time. The firmware package must be copied and installed before sealing.

Read boot events separately. The endpoint must be enumerated before probe and the first request must follow probe. Only the mounted root supplies firmware here. A module also needs that mount before probe. A built-in driver can probe earlier if its first request waits.

Follow [the checker](src/check_boot_order.py), then [the tests](tests/test_check_boot_order.py). [The decision record](ADR.md) explains the board work behind this new synthetic exercise.

## Build and run

Use Python 3.8 or later from this folder. The standard library is sufficient. Run each line separately. The first fixture command should exit 0 and each subsequent fixture command should exit 1. The last command runs the test suite and should exit 0.

```sh
python3 -B src/check_boot_order.py fixtures/complete.json
python3 -B src/check_boot_order.py fixtures/early.json
python3 -B src/check_boot_order.py fixtures/missing_module.json
python3 -B src/check_boot_order.py fixtures/copied_only.json
python3 -B -m unittest discover -s tests -v
```

## Expected results

| Input | Verdict | Reason |
| --- | --- | --- |
| complete | Accept | Module and firmware present, first request after mount. |
| early | Reject | The built-in path requests firmware before mount despite a complete inventory. |
| missing_module | Reject | Late build, absent module and enumeration without probe or request. |
| copied_only | Reject | A package was copied but never installed and the firmware is absent. |

The tests move the mount just before the request, omit it entirely and check a later retry. Another test leaves an unrelated module in the inventory. The endpoint still lacks its own.

## Where the analogy ends

The model assumes a single build and boot, one endpoint, one mount and one probe. There is no early firmware store. A list of steps cannot establish module compatibility or successful firmware transfer. On hardware, cold boot without manual intervention, confirm automatic loading and exercise real data transfer. Check regulatory data independently.

# Debugging an Xorg Initialization Conflict

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## C11 lab · Walk past a missing array

[Source](src/properties.c) · [Types](src/properties.h) · [Tests](tests/test_properties.c)

Check the pointer and length before reading the first element. The caller supplies space for the pairs and keeps their names alive. Running out of space leaves a counted prefix and an error.

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. This lab requires exact-width 32-bit integers. Python reads the fixture files directly. C uses equivalent records in memory and needs no interpreter.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-11-xorg-screen-init.XXXXXX")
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

The demo prints `tone=0 scale=2 skipped=1 package=guarded` (exit 0). Switching the installed label to `baseline` preserves both pairs and reports `package mismatch` (exit 1). The tests cover pair order and package checks for all three Python fixtures. Values are signed 32-bit integers. The C exercise assumes valid array extents and never starts a display server. The test binary exits 0 silently when all checks pass.

## Reading order

Trace `mixed.json` in order. Each usable property contributes its name and first value. Zero is valid. A null or empty array contributes nothing. The expected pairs check that processing reaches the later property. Compare the package labels independently.

Read [the decision](ADR.md), then compare [the checker](src/check_properties.py) with [the tests](tests/test_check_properties.py).

## Build and run

Use Python 3.8 or later from this directory. No build or extra packages are needed. Run each command separately. All inputs are synthetic.

```sh
python3 -B src/check_properties.py fixtures/mixed.json
python3 -B src/check_properties.py fixtures/stale.json
python3 -B src/check_properties.py fixtures/truncated.json
python3 -B -m unittest discover -s tests -v
```

## Expected results

| Fixture | Exit | Evidence |
| --- | --- | --- |
| [mixed](fixtures/mixed.json) | 0 | Collect tone with zero and scale with two, skip one entry and find the guarded package. |
| [stale](fixtures/stale.json) | 1 | Output pairs match, but the installed baseline differs from the guarded package. |
| [truncated](fixtures/truncated.json) | 1 | The later scale pair is missing from the collected output. |

The test suite should exit with zero. A nonzero fixture result includes the reason on standard error.

## Where the analogy ends

The kernel display interface, X server and display driver were existing components. Board work narrowed a startup failure to a user space property access, rebuilt the package and corrected dependency handling in image assembly. The stale fixture reflects an image that was rebuilt after the fix and still contained the stock package. The comparison included a distribution build and display and input checks after reboot.

This new array exercise cannot reproduce the X server and kernel interaction. Its package labels model a comparison. Real verification requires inspecting the installed package in the assembled image and booting it.

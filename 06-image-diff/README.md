# What Changed Inside the Release Image?

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## C11 host exercise

The C comparator checks both copies in each envelope and requires a neutral control. Both copies and the control must preserve package order. Only the comparison of baseline and candidate treats packages as an unordered mapping. Holds and overlays must stay in order. A changed control time is reported separately.

[Source](src/compare_release.c) · [Types](src/compare_release.h) · [Tests](tests/test_release.c)

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. C uses typed records for the synthetic inputs. Python reads the fixture files directly.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-06-image-diff.XXXXXX")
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

Expect a changed control time and only `ruler:lime` added. The fault appends a space to the embedded copy alone. The tests cover all five Python candidates with the same base and control. The typed records model compact text with ordered package entries and trailing whitespace. They assume unique keys and flag extra fields explicitly. They cannot detect arbitrary JSON formatting changes or inspect real images. C returns 1 on rejection where the Python CLI returns 2.

---

The project supplied a preserved baseline and the SDK provided packaging tools. The release work installed selected additions offline into a copy and checked a control repack. This new comparator models the allowed differences with fictional package names and color labels.

## Reading order

1. Read [the policy decision](ADR.md).
2. Compare [base](fixtures/base.json), [control](fixtures/control.json) and [addition](fixtures/add.json).
3. Follow [the comparison](src/compare_release.py) and [negative cases](tests/test_release.py).

Each envelope contains standalone JSON text and a package with a time label and embedded payload. Within each envelope the text must match exactly, including spaces. A control may change the time alone. The candidate may also change its time. Its decoded manifest must add exactly ruler with label lime and retain every previous package label, the ordered held list and the ordered common and target overlays. Candidate formatting may differ from the baseline. Unknown envelope, header and manifest fields fail.

## Build and run

Use Python 3.8 or later from this directory. Only the standard library is required. No build step is needed. All inputs are synthetic.

```sh
python3 -B src/compare_release.py fixtures/base.json fixtures/control.json fixtures/add.json
python3 -B -m unittest discover -s tests -v
```

Run these negative cases individually. Each should exit with a nonzero status.

```sh
python3 -B src/compare_release.py fixtures/base.json fixtures/control.json fixtures/upgrade.json
python3 -B src/compare_release.py fixtures/base.json fixtures/control.json fixtures/unheld.json
python3 -B src/compare_release.py fixtures/base.json fixtures/control.json fixtures/mixed.json
python3 -B src/compare_release.py fixtures/base.json fixtures/control.json fixtures/mismatch.json
```

## Expected results

The addition exits 0 and reports control time changed=True, addition=ruler:lime, payload matched. Upgrade also changes brush. Unheld loses a hold. Mixed selects a different target overlay despite equal package selections. Mismatch adds a trailing space inside the package. Each fails its own comparison.

## Where the analogy ends

These labels represent an already trusted baseline and declared state. The example neither resolves dependencies nor decodes a real image. Installation, boot, application behavior and recovery need separate tests.

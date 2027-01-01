# Testing a Modified Linux Kernel Without Replacing the Installed Image

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## Did the trial run before the installed kernel came back?

The [first attempt](ARTICLE.md#the-attempt-that-stopped-on-the-host) stopped before transfer. The installed kernel came back. On a [later attempt](ARTICLE.md#finding-the-running-image-in-the-middle), the serial record identified the RAM boot and the modified kernel. After reboot, the [return checks](ARTICLE.md#checking-the-return-in-its-own-right) covered the original kernel, boot image and loader hashes, and previously active services.

Keep each attempt together. These **synthetic** records exercise the [decision](ADR.md) in [C11](tests/test_boot.c) and [Python](tests/test_boot.py).

| Record | Transfer | Executed | Restored | Exit | Python test |
| --- | --- | --- | --- | --- | --- |
| [Interrupted](fixtures/interrupted.json) | Stopped | Unconfirmed | Yes | 1 | `test_aborted_transfer_can_still_return` |
| [Baseline](fixtures/baseline.json) | Complete | Unconfirmed | Yes | 1 | `test_completion_alone_is_insufficient` |
| [Missing display](fixtures/missing.json) | Complete | Yes | No | 1 | `test_service_and_digest_are_separate` |
| [Changed loader](fixtures/changed.json) | Complete | Yes | No | 1 | `test_service_and_digest_are_separate` |
| [Restored](fixtures/restored.json) | Complete | Yes | Yes | 0 | `test_return_with_known_failure` |

`Restored` means the final observations meet the baseline checks. They cannot show that a trial ran or that any repair was necessary.

**BOOT-1** uses transfer as one input to the execution verdict. It also requires RAM as the source and the instrumented kernel running. **BOOT-2** compares the final snapshot with the baseline independently. A missing service can fail that check even with matching digest labels. The [management smoke test](../labs/management-smoke/) applies the same distinction to a different question. Can a fresh read succeed after an earlier timeout?

## C11 lab · Check execution and return separately

[Source](src/boot.c) · [Types](src/boot.h) · [Tests](tests/test_boot.c)

Compare the service masks in the two snapshots. A new running service is allowed. Losing an existing one fails recovery even when both digest labels match.

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. Python reads the fixture files directly. C uses equivalent records in memory and needs no interpreter.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-08-ram-boot-verification.XXXXXX")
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

The demo confirms execution and return (exit 0). Removing display reports `execution confirmed` and `return: missing service display` (exit 1). The tests cover both verdicts and their reasons for all five Python fixtures. C uses four service bits and two borrowed digest labels. It performs no boot or hashing. The test binary exits 0 silently when all checks pass.

---

Existing U-Boot transfer and RAM boot facilities and the serial console supported a temporary instrumented kernel. The integration packaged the trial image and checked the installed state before and after. This new checker reads a fictional record and issues two verdicts.

## Reading order

1. Compare [the complete record](fixtures/restored.json) and [the interrupted attempt](fixtures/interrupted.json).
2. Review [the decision](ADR.md), [the evidence checks](src/check_boot_evidence.py) and [tests](tests/test_boot.py).

| Stage | Evidence in this model |
| --- | --- |
| Before | Installed source, plain kernel, image and loader digest labels, running and failed service lists |
| During | Completed transfer, RAM source and instrumented running kernel |
| After | Original source, kernel and both digest labels, all previously running services present, no additional failures |

Fruit names are synthetic equality tokens in place of hashes. A known failure can persist or clear. Additional running services are allowed.

## Build and run

Use Python 3.8 or later from this directory. Only the standard library is required. No build step is needed. All inputs are synthetic.

```sh
python3 -B src/check_boot_evidence.py fixtures/restored.json
python3 -B -m unittest discover -s tests -v
```

Run these negative cases individually. Each should exit with a nonzero status.

```sh
python3 -B src/check_boot_evidence.py fixtures/interrupted.json
python3 -B src/check_boot_evidence.py fixtures/baseline.json
python3 -B src/check_boot_evidence.py fixtures/missing.json
python3 -B src/check_boot_evidence.py fixtures/changed.json
```

## Expected results

Restored exits 0 with execution confirmed and return confirmed. Interrupted lacks a completed transfer. Baseline records only the original kernel after transfer. Both confirm return alone. Missing confirms execution but loses display despite matching digest labels. Changed confirms execution but changes the loader label. Either negative verdict produces exit 1. An unreadable or incomplete input can prevent evaluation and exits 2.

## Where the analogy ends

The checker trusts the record and assumes consistent service lists. It performs no transfer, boot, hashing or service query. A match cannot establish bootability, peripheral function, preservation of all storage or recovery of the host environment.

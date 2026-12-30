# Testing a Modified Linux Kernel Without Replacing the Installed Image

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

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

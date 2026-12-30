# Designing a Restartable Offline Linux Installer

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## Reading order

Start with the requested packages in `normal.json`. Compare each snapshot with the actions that led to the next one. The hold list covers packages whose update policy must stay intact. Check time readiness last. An overall pass requires two signs of synchronization, the system flag and a selected time server, as well as an explicit save. The model trusts that a reported save followed synchronization. The flags alone cannot prove the event order.

Read [the decision](ADR.md), then compare [the checker](src/check_install.py) with [the tests](tests/test_check_install.py).

## Build and run

Use Python 3.8 or later from this directory. No build or extra packages are needed. Run each command separately. All inputs are synthetic.

```sh
python3 -B src/check_install.py fixtures/normal.json
python3 -B src/check_install.py fixtures/repeat_only.json
python3 -B src/check_install.py fixtures/corrupt.json
python3 -B src/check_install.py fixtures/partial.json
python3 -B src/check_install.py fixtures/duplicate.json
python3 -B src/check_install.py fixtures/unsynced.json
python3 -B src/check_install.py fixtures/flag_only.json
python3 -B -m unittest discover -s tests -v
```

## Expected results

| Fixture | Exit | Evidence |
| --- | --- | --- |
| [normal](fixtures/normal.json) | 0 | One new installation, zero on retry, synchronized save recorded. |
| [repeat_only](fixtures/repeat_only.json) | 0 | Both action lists are empty. All packages are present. |
| [corrupt](fixtures/corrupt.json) | 1 | Bundle verification failed. The record stops before any package actions. |
| [partial](fixtures/partial.json) | 1 | The first result leaves sample-view incomplete. |
| [duplicate](fixtures/duplicate.json) | 1 | The second run applies sample-view again. |
| [unsynced](fixtures/unsynced.json) | 1 | Packages complete. The clock is pending and the explicit save was deferred. |
| [flag_only](fixtures/flag_only.json) | 1 | The system flag is set but no time server is selected. The clock stays pending. |

The test suite should exit with zero. A nonzero fixture result includes the reason on standard error.

## Where the analogy ends

Linux supplied package management and clock services. The board integration checked the target, restricted changes, redirected the first save made by a package script and deferred the explicit one. A repeated invocation skipped installed packages. Restoring a saved time on reboot left the actual time after a power loss unresolved.

This new model reads reported verification results and snapshots. It cannot verify bundle contents, inspect the package database or observe a save by a package script. Recovery during an interrupted installation and accurate time after loss of power require separate device tests.

# Restoring the Host Network After Device Provisioning

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

## C11 lab · Verify a cleanup journal

[Source](src/recovery.c) · [Types](src/recovery.h) · [Tests](tests/test_recovery.c)

Check ownership and one lock, restore and unlock sequence before inspecting the two adapters. The radio may renew its lease. A change to the cable still fails the check.

Run here with a POSIX shell, `mktemp -d` and a C11 compiler (`cc`) that accepts GCC-style flags. Python reads the fixture files directly. C uses equivalent records in memory and needs no interpreter.

```sh
(
  set -e
  case ${TMPDIR:-/tmp} in
    /*) ;;
    *) export TMPDIR="$PWD/$TMPDIR" ;;
  esac
  out=$(mktemp -d "${TMPDIR:-/tmp}/lab-10-host-network-restore.XXXXXX")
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

The demo reports `device=complete, host=restored, lease=new` (exit 0). Leaving a temporary setting gives `device=complete, host=failed: temporary setting remains` (exit 1). The tests cover device and host outcomes for all five Python fixtures. C uses ASCII lease labels and compares policy, lease and profile on the unrelated adapter. It takes no locks and changes no settings. The test binary exits 0 silently when all checks pass.

## Reading order

Compare the radio and cable in `renewal.json`. Only the radio belongs to the provisioning job. The journal must match the job and target, and the owner must have stopped before recovery. The history models a single serialized cleanup. The lease labels stand for observed DHCP assignments.

Read [the decision](ADR.md), then compare [the checker](src/check_host_restore.py) with [the tests](tests/test_check_host_restore.py).

## Build and run

Use Python 3.8 or later from this directory. No build or extra packages are needed. Run each command separately. All inputs are synthetic.

```sh
python3 -B src/check_host_restore.py fixtures/renewal.json
python3 -B src/check_host_restore.py fixtures/residual.json
python3 -B src/check_host_restore.py fixtures/policy_lost.json
python3 -B src/check_host_restore.py fixtures/unrelated.json
python3 -B src/check_host_restore.py fixtures/active.json
python3 -B -m unittest discover -s tests -v
```

## Expected results

| Fixture | Exit | Evidence |
| --- | --- | --- |
| [renewal](fixtures/renewal.json) | 0 | The radio acquires a new lease under the same policy. The cable is unchanged. |
| [residual](fixtures/residual.json) | 1 | Device complete, host failed because a temporary setting remains. |
| [policy_lost](fixtures/policy_lost.json) | 1 | The temporary setting is gone, but the radio no longer uses a dynamic policy. |
| [unrelated](fixtures/unrelated.json) | 1 | A change to the cable fails the host check. |
| [active](fixtures/active.json) | 1 | The owner is active. Recovery is blocked before history is evaluated. |

The test suite should exit with zero. A nonzero fixture result includes the reason on standard error.

## Where the analogy ends

The host OS provided adapter controls and DHCP. The board workflow integrated an existing recovery mechanism with the installer. Checks on the host included an acquired lease and preservation of wired settings. Transfer and permission failures in this installer were simulated. A related deployment tool restored the host after a real connection failure.

This new exercise reads a journal and snapshots. It cannot acquire a lock, restore a network or test reachability. Compare real host settings and connectivity before and after work, including recovery after abrupt exit and competing tools, before drawing operational conclusions.

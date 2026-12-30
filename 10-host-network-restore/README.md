# Restoring the Host Network After Device Provisioning

[English article](ARTICLE.md) · [한국어 아티클](ARTICLE.ko.md) · [Cover](cover.png)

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

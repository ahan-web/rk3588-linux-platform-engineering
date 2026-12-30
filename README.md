# RK3588 Linux Bring-up Lab

A successful flash can still lead to a kernel panic. A PCIe link can come up while a large receive stalls. These twelve small exercises follow the evidence from early boot to a running Linux system for object detection.

Each exercise turns a board integration question into a check you can run on a host. The Python programs and inputs were written for this lab. They use invented observations and read only the files supplied on the command line.

## Start with the memory map

From the repository root, use Python 3.8 or later. Only the standard library is required. There is no compilation or installation step.

```sh
cd 01-ddr-handoff
python3 -B src/check_map.py fixtures/handoff.json
python3 -B -m unittest discover -s tests -v
```

The checker exits successfully with this output. The test suite should end in `OK`.

```text
writer=stream next boot=stored
Maps agree and all requests fit.
```

Now try the boundary case from the same directory.

```sh
python3 -B src/check_map.py fixtures/overrun.json
```

Expect exit status 1. The request starts inside a bank but extends one block past its exclusive end. The checker reports both maps.

```text
writer=stream next boot=stored
request [19, 21) outside declared map
request [19, 21) outside accessible map
```

## Reading order

Start with the linked folder README and its example inputs. Follow one decision through `src/`, then change your prediction for a failure case and check it against `tests/`. Finish with the architecture decision record in `ADR.md` for the alternatives and the cost of the choice.

| Lab | Question to investigate |
| --- | --- |
| [01 / DDR handoff](01-ddr-handoff/) | Which loader described memory to the next boot, and do the requests fit? |
| [02 / PCIe routing](02-pcie-routing/) | Which enabled controller reaches the physical lane and matches the reset group? |
| [03 / Receive integrity](03-rx-integrity/) | What happens when the NIC and an independent checksum check disagree? |
| [04 / Root filesystem order](04-rootfs-order/) | Was the driver present and its firmware readable at the first request? |
| [05 / Camera handoff](05-camera-handoff/) | Can the application identify the right output after node numbers change? |
| [06 / Release image comparison](06-image-diff/) | Which changes survive a comparison against an unchanged repack? |
| [07 / DDR activity](07-dfi-snapshot/) | How much observation time remains after rereads and transitions? |
| [08 / Temporary kernel](08-ram-boot-verification/) | Did the trial kernel run, and what came back after reboot? |
| [09 / Offline installation](09-offline-install-retry/) | What should a retry skip when clock synchronization is still pending? |
| [10 / Host network recovery](10-host-network-restore/) | Can device setup succeed while workstation cleanup fails? |
| [11 / Xorg initialization](11-xorg-screen-init/) | Does a valid property after a missing array still reach the output? |
| [12 / SD bus width](12-sd-bus-width/) | Does the test matrix distinguish failed transfers from conditions never run? |

## Run any lab

Run the fixture commands in the selected folder's README individually. A zero exit means the supplied evidence meets that exercise's rule. A negative case should exit nonzero for the stated reason. In lab 12 a consistent record can include failed transfers.

Use this command inside any numbered folder to run its tests.

```sh
python3 -B -m unittest discover -s tests -v
```

To run all suites from the repository root in a POSIX shell, use a separate working directory for each lab.

```sh
for lab in [0-9][0-9]-*/; do
    (cd "$lab" && python3 -B -m unittest discover -s tests -v) || exit 1
done
```

## Where the analogy ends

The decision records distinguish facilities available in the SDK or operating system from integration choices, retrospective options and new teaching models. The repository contains no board support package, device images or captured logs. The exercises do not flash storage, control hardware, install software or change network settings.

Inputs follow the shapes and field types shown in the fixtures. The checkers assume well-formed records with unique JSON keys. They focus on the decisions in each lab and omit general schema validation.

A passing host test checks the interpretation of the supplied inputs. Boot stability, electrical behavior and end-to-end data delivery require device tests. The DDR exercise reports raw system activity and coverage only. It cannot attribute traffic to one device or establish a calibrated bandwidth.

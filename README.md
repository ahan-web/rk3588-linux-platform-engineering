# RK3588 Linux Bring-up Lab

A successful flash can still lead to a kernel panic. A PCIe link can come up while a large receive stalls. These twelve small exercises follow the evidence from early boot to a running Linux system for object detection.

**Which memory came back?** On an earlier board, filtering upper banks let Linux boot with less memory. We checked the new loader's bank list before the filter ran. After sampled reads succeeded, removing the filter restored the expected reported capacity. On a later board, [changing the stored loader](01-ddr-handoff/ADR.md) fixed the handoff. [Read the investigation](01-ddr-handoff/ARTICLE.md).

**Which kernel ran?** In a separate [RAM boot trial](08-ram-boot-verification/README.md), the installed kernel came back even when transfer stopped. The later attempt had serial evidence of the modified kernel running and a separate comparison after reboot.

| Requirement | Design | Rejected input → Python test | Evidence for acceptance |
| --- | --- | --- | --- |
| DDR-1 · Advertise only accessible memory | [Check declared banks](01-ddr-handoff/src/check_map.c) | [Phantom bank](01-ddr-handoff/fixtures/phantom.json) → [`test_phantom_bank`](01-ddr-handoff/tests/test_check_map.py) | [C11 checks](01-ddr-handoff/tests/test_map.c) cover the declared range against the usable map. |
| DDR-2 · Retain usable capacity | [Check the reverse direction](01-ddr-handoff/README.md) | [Every request fits but a bank is missing](01-ddr-handoff/fixtures/excluded.json) → [`test_loss_even_when_requests_fit`](01-ddr-handoff/tests/test_check_map.py) | [Both banks present](01-ddr-handoff/fixtures/handoff.json) after reservations. |
| BOOT-1 · Confirm execution | [Require runtime evidence](08-ram-boot-verification/ADR.md) | [Transfer complete, baseline still running](08-ram-boot-verification/fixtures/baseline.json) → [`test_completion_alone_is_insufficient`](08-ram-boot-verification/tests/test_boot.py) | [C11 tests](08-ram-boot-verification/tests/test_boot.c) require transfer, RAM source and trial identity. |
| BOOT-2 · Verify return independently | [Compare snapshots](08-ram-boot-verification/src/boot.c) | [Same digests, missing display](08-ram-boot-verification/fixtures/missing.json) → [`test_service_and_digest_are_separate`](08-ram-boot-verification/tests/test_boot.py) | [Installed source and kernel, matching digest labels, active services back, no new failures](08-ram-boot-verification/fixtures/restored.json). |

Each numbered lab asks the same question in two ways. Python reads synthetic JSON or CSV fixtures so you can edit an observation and rerun the check. C11 expresses the same decisions with typed records, explicit bounds and borrowed buffers. Both run on a host. The C examples model the fixture data in memory and leave file parsing to Python. Neither version runs the platform operations it describes.

[Host CI](.github/workflows/host.yml) runs the C11 checks, Python suites and a separate [management smoke test](labs/management-smoke/README.md). The latter uses a local mock in CI. Its optional QEMU experiment runs separately.

## Run all 12 labs in C11

From the repository root, use a POSIX shell, `mktemp -d` and a C11 compiler available as `cc` with GCC-compatible flags. The labs use exact-width 32-bit and 64-bit integer types. No Python, SDK or board is required. If your host blocks execution in `/tmp`, set `TMPDIR` to an absolute path where you can build and run programs.

```sh
sh check-c.sh
```

[The script](check-c.sh) builds in a temporary directory and removes it on exit. Each lab must pass its normal run (0), reject an injected fault (1) and pass its C tests (0). Expect diagnostic messages during the fault runs and a final `All 12 C11 labs passed.` In labs 05–07, Python reports rejected fixture inputs with status 2 while the C demos use 1 for the corresponding faults.

Start with the [memory map checker](01-ddr-handoff/src/check_map.c) and its [boundary tests](01-ddr-handoff/tests/test_map.c), or use the [source and test index](#reading-order). Each numbered lab includes its own build commands.

## Start with the memory map

For the file-based example, start at the repository root with Python 3.8 or later. Only the standard library is required. There is no compilation or installation step.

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

## Articles / 아티클

[Overview ADR on BSP release acceptance](00-overview/ADR.md)

| No. | Title / 제목 | English | 한국어 | Cover |
| --- | --- | --- | --- | --- |
| 00 | What Does a Vendor BSP Leave to the Board Engineer?<br>벤더가 BSP를 제공하면 보드 엔지니어는 어떤 일을 더 해야 할까요? | [English](00-overview/ARTICLE.md) | [한국어](00-overview/ARTICLE.ko.md) | [Cover](00-overview/cover.png) |
| 01 | Why Did the Kernel Panic After a Successful Flash?<br>플래시 기록에 성공했는데 왜 커널 패닉이 발생했을까요? | [English](01-ddr-handoff/ARTICLE.md) | [한국어](01-ddr-handoff/ARTICLE.ko.md) | [Cover](01-ddr-handoff/cover.png) |
| 02 | Which PCIe Controller Owns This Lane?<br>이 레인은 어느 PCIe 컨트롤러에 연결될까요? | [English](02-pcie-routing/ARTICLE.md) | [한국어](02-pcie-routing/ARTICLE.ko.md) | [Cover](02-pcie-routing/cover.png) |
| 03 | When the NIC Says the Checksum Is Good<br>NIC는 체크섬이 정상이라고 하는데 | [English](03-rx-integrity/ARTICLE.md) | [한국어](03-rx-integrity/ARTICLE.ko.md) | [Cover](03-rx-integrity/cover.png) |
| 04 | Why Was the Firmware Missing from a Complete Image?<br>완성된 이미지에서 왜 펌웨어를 찾지 못했을까요? | [English](04-rootfs-order/ARTICLE.md) | [한국어](04-rootfs-order/ARTICLE.ko.md) | [Cover](04-rootfs-order/cover.png) |
| 05 | Which Video Node Feeds the Detector?<br>검출기는 어느 비디오 노드에서 프레임을 받을까요? | [English](05-camera-handoff/ARTICLE.md) | [한국어](05-camera-handoff/ARTICLE.ko.md) | [Cover](05-camera-handoff/cover.png) |
| 06 | What Changed Inside the Release Image?<br>배포 이미지 안에서 무엇이 바뀌었을까요? | [English](06-image-diff/ARTICLE.md) | [한국어](06-image-diff/ARTICLE.ko.md) | [Cover](06-image-diff/cover.png) |
| 07 | Measuring DDR Activity on RK3588<br>RK3588에서 DDR 활동 측정하기 | [English](07-dfi-snapshot/ARTICLE.md) | [한국어](07-dfi-snapshot/ARTICLE.ko.md) | [Cover](07-dfi-snapshot/cover.png) |
| 08 | Testing a Modified Linux Kernel Without Replacing the Installed Image<br>설치된 이미지를 교체하지 않고 수정한 Linux 커널 시험하기 | [English](08-ram-boot-verification/ARTICLE.md) | [한국어](08-ram-boot-verification/ARTICLE.ko.md) | [Cover](08-ram-boot-verification/cover.png) |
| 09 | Designing a Restartable Offline Linux Installer<br>다시 실행할 수 있는 오프라인 Linux 설치 프로그램 설계하기 | [English](09-offline-install-retry/ARTICLE.md) | [한국어](09-offline-install-retry/ARTICLE.ko.md) | [Cover](09-offline-install-retry/cover.png) |
| 10 | Restoring the Host Network After Device Provisioning<br>장치 프로비저닝 후 호스트 네트워크 복원하기 | [English](10-host-network-restore/ARTICLE.md) | [한국어](10-host-network-restore/ARTICLE.ko.md) | [Cover](10-host-network-restore/cover.png) |
| 11 | Debugging an Xorg Initialization Conflict<br>Xorg 초기화 충돌 디버깅하기 | [English](11-xorg-screen-init/ARTICLE.md) | [한국어](11-xorg-screen-init/ARTICLE.ko.md) | [Cover](11-xorg-screen-init/cover.png) |
| 12 | When SD Bus Width Changes CRC Errors<br>SD 버스 폭에 따라 CRC 오류가 달라질 때 | [English](12-sd-bus-width/ARTICLE.md) | [한국어](12-sd-bus-width/ARTICLE.ko.md) | [Cover](12-sd-bus-width/cover.png) |

## Reading order

Start with the linked folder README and its example inputs. Follow one decision through `src/`, then change your prediction for a failure case and check it against `tests/`. Finish with the architecture decision record in `ADR.md` for the alternatives and the cost of the choice.

| Lab | Question to investigate | C11 | Tests |
| --- | --- | --- | --- |
| [01 / DDR handoff](01-ddr-handoff/) | Which loader described memory to the next boot, and do the requests fit? | [Source](01-ddr-handoff/src/check_map.c) | [Tests](01-ddr-handoff/tests/test_map.c) |
| [02 / PCIe routing](02-pcie-routing/) | Which enabled controller reaches the physical lane and matches the reset group? | [Source](02-pcie-routing/src/check_route.c) | [Tests](02-pcie-routing/tests/test_route.c) |
| [03 / Receive integrity](03-rx-integrity/) | What happens when the NIC and an independent checksum check disagree? | [Source](03-rx-integrity/src/classify_rx.c) | [Tests](03-rx-integrity/tests/test_rx.c) |
| [04 / Root filesystem order](04-rootfs-order/) | Was the driver present and its firmware readable at the first request? | [Source](04-rootfs-order/src/check_boot_order.c) | [Tests](04-rootfs-order/tests/test_boot_order.c) |
| [05 / Camera handoff](05-camera-handoff/) | Can the application identify the right output after node numbers change? | [Source](05-camera-handoff/src/select_capture.c) | [Tests](05-camera-handoff/tests/test_capture.c) |
| [06 / Release image comparison](06-image-diff/) | Which changes survive a comparison against an unchanged repack? | [Source](06-image-diff/src/compare_release.c) | [Tests](06-image-diff/tests/test_release.c) |
| [07 / DDR activity](07-dfi-snapshot/) | How much observation time remains after rereads and transitions? | [Source](07-dfi-snapshot/src/intervals.c) | [Tests](07-dfi-snapshot/tests/test_intervals.c) |
| [08 / Temporary kernel](08-ram-boot-verification/) | Did the trial kernel run, and what came back after reboot? | [Source](08-ram-boot-verification/src/boot.c) | [Tests](08-ram-boot-verification/tests/test_boot.c) |
| [09 / Offline installation](09-offline-install-retry/) | What should a retry skip when clock synchronization is still pending? | [Source](09-offline-install-retry/src/retry.c) | [Tests](09-offline-install-retry/tests/test_retry.c) |
| [10 / Host network recovery](10-host-network-restore/) | Can device setup succeed while workstation cleanup fails? | [Source](10-host-network-restore/src/recovery.c) | [Tests](10-host-network-restore/tests/test_recovery.c) |
| [11 / Xorg initialization](11-xorg-screen-init/) | Does a valid property after a missing array still reach the output? | [Source](11-xorg-screen-init/src/properties.c) | [Tests](11-xorg-screen-init/tests/test_properties.c) |
| [12 / SD bus width](12-sd-bus-width/) | Does the test matrix distinguish failed transfers from conditions never run? | [Source](12-sd-bus-width/src/matrix.c) | [Tests](12-sd-bus-width/tests/test_matrix.c) |

## Run any lab

Run the fixture commands in the selected folder's README individually. A zero exit means the supplied evidence meets that exercise's rule. A negative case should exit nonzero for the stated reason. In lab 12 a consistent record can include failed transfers.

Use this command inside any lab folder (01–12) to run its Python tests.

```sh
python3 -B -m unittest discover -s tests -v
```

To run all suites from the repository root in a POSIX shell, use a separate working directory for each lab.

```sh
for lab in [0-9][0-9]-*/; do
    [ "$lab" = "00-overview/" ] && continue
    (cd "$lab" && python3 -B -m unittest discover -s tests -v) || exit 1
done
```

## Run the offline management check

From the root, run the [mock tests](labs/management-smoke/tests/test_probe.py) with Python 3.8 or later. They start their own HTTP listeners on loopback and need no guest, image or account.

```sh
sh labs/management-smoke/run.sh
```

[The workflow](.github/workflows/host.yml) logs compiler output and fault diagnostics in the C11 step. The Python and management steps list individual tests. On Ubuntu 24.04 x86-64 with GCC 13.3 and Python 3.12.3, a local run passed all 12 C11 labs, 86 Python tests for the numbered labs and 17 offline management tests. These are counts of executed cases. The [QEMU measurements](labs/management-smoke/README.md) come from a separate run.

## Where the analogy ends

The decision records distinguish facilities available in the SDK or operating system from integration choices, retrospective options and new teaching models. The repository contains no board support package, device images or captured logs. The exercises do not flash storage, control hardware, install software or change network settings.

Inputs follow the shapes and field types shown in the fixtures. The checkers assume well-formed records with unique JSON keys. They focus on the decisions in each lab and omit general schema validation.

A passing host test checks the interpretation of the supplied inputs. Boot stability, electrical behavior and end-to-end data delivery require device tests. The DDR exercise reports raw system activity and coverage only. It cannot attribute traffic to one device or establish a calibrated bandwidth.

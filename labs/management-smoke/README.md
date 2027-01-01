# When does the BMC Manager report Enabled?

The first authenticated Manager read in two exploratory QEMU boots returned HTTP 200 and `Health: OK` while `State` was still `Starting`. I kept that combination as a [regression test](tests/test_probe.py). The [probe](probe.py) checks the state alone. A manager reporting `Enabled` can still report degraded health.

[Requirements and failure cases](spec.md) · [Offline runner](run.sh) · [Optional guest runner](qemu_smoke.py) · [Independent execution and return checks in C11](../../08-ram-boot-verification/README.md)

## Run offline

From the repository root, use Python 3.8 or later and a POSIX shell. No image, account or internet access is needed.

```sh
sh labs/management-smoke/run.sh
```

Expect `Ran 17 tests`, `OK` and exit 0. Eleven tests exercise the HTTP probe and six [test guest controls](tests/test_guest.py) without launching QEMU. Each mock HTTP server listens only on loopback. One test withholds the response, closes that listener and starts a new one. It must observe `enabled → timeout → enabled`. The last success preserves the earlier timeout in the test record. Missing fields and the delayed response are synthetic.

## What I saw under QEMU

I ran the [guest check](qemu_smoke.py) on Ubuntu 24.04 under WSL2, x86-64, with QEMU 8.2.2. I repeated it with Python 3.10.18 after adding an image check on the exception path. Each cold start used a fresh `romulus-bmc` guest with 256 MiB of RAM. The image came from the [OpenBMC 2.9.0 release](https://github.com/openbmc/openbmc/releases/tag/2.9.0). In a separate exploratory boot the systemd welcome message identified the distribution as `2.9.0-rc1`. The runner discards serial output and prints only the read number, elapsed seconds and state verdict for each sample.

| Python | Cold start | First Manager response | First observed Enabled | Source flash SHA-256 after exit |
| --- | --- | --- | --- | --- |
| 3.12.3 | 1 | Starting at 66.89 s | 72.50 s | Unchanged |
| 3.12.3 | 2 | Starting at 63.31 s | 68.87 s | Unchanged |
| 3.10.18 | 1 | Starting at 57.18 s | 62.97 s | Unchanged |
| 3.10.18 | 2 | Starting at 61.17 s | 66.33 s | Unchanged |

An earlier run before I added monitor deadlines and response size checks saw `Enabled` at 67.02 s and 63.16 s. I did not control host load across runs. These observations cannot isolate the effect of a code change or a Python version.

Times are elapsed host seconds from just before launching QEMU to the end of the indicated read. They include TLS setup, host scheduling and polling. A 5 s wait follows a `Starting` response. These few observations cannot establish a boot-time distribution or the exact transition time. Each start used a disposable overlay. The second start checks repeatability from the same source image. There was no physical BMC or injected guest fault.

In separate exploratory starts I also saw HTTP 401 twice for anonymous Manager reads, even though the Redfish service root answered with HTTP 200. The offline suite checks that an HTTP error takes precedence over a plausible body. It makes no authentication requests.

## Repeat the optional guest check

Run as an unprivileged user on a trusted, isolated Linux host with Python 3.10 or later and [QEMU for Arm with Romulus support](https://www.qemu.org/docs/master/system/arm/aspeed.html). The runner requires user networking, a QEMU monitor and Linux sandbox support. Keep the image outside this repository. Use a disposable guest account with the minimum permissions needed for this read. The [OpenBMC development guide](https://github.com/openbmc/docs/blob/master/development/dev-environment.md) describes the guest login.

1. Obtain `obmc-phosphor-image-romulus.static.mtd` from the release linked above. The runner checks the SHA-256 I computed locally, `820341076803f1955bc31e647a512c79f9add4f5233d0697678bab4604c7bb25`. This identifies the bytes used here. I found no publisher checksum with the release assets.
2. From the repository root, set `IMAGE_DIR` to the separate directory containing that file and run the block below. At the hidden terminal prompt, enter the disposable guest username and password separated by a colon. Keep credentials out of command lines and files.
3. Look for `Both guests reported Enabled. Source image unchanged.` and exit 0. Treat an unexpected state, HTTP error, timeout or digest mismatch as a failed run. Keep its output separate from any later retry.

```sh
runner="$PWD/labs/management-smoke/qemu_smoke.py"
(cd "${IMAGE_DIR:?Set IMAGE_DIR to the guest image directory}" && python3 -B "$runner")
```

QEMU assigns a fresh HTTPS port on loopback with restricted user networking. The client trusts the first certificate seen there for that guest, without hostname verification. This assumes a trusted local host. Never supply credentials from another system. The only HTTP operation is `GET /redfish/v1/Managers/bmc`. No firmware image, account details or response dump is distributed here.

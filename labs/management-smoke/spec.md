# One read of the BMC manager

A successful HTTP request tells us that the service answered. To accept a sample, [the probe](probe.py) also needs the expected manager and an explicit state. This lab uses the single resource `GET /redfish/v1/Managers/bmc` on the selected image. It skips discovery. Other images may use different identifiers.

| Requirement | Decision | [Offline regression](tests/test_probe.py) |
| --- | --- | --- |
| M-1 · Identify the manager | Require HTTP 200, a JSON object and `Id` equal to `bmc`. Ignore redirects. | `test_wrong_manager`, `test_invalid_json`, `test_http_error_overrides_body` |
| M-2 · Check state | Accept only `Status.State == "Enabled"`. Keep `starting`, `missing-state` and `not-enabled` separate. Health and state are independent fields. | `test_enabled`, `test_health_ok_while_starting`, `test_missing_state`, `test_disabled` |
| M-3 · Preserve failures | Record a socket timeout as `timeout`. Close the connection after every read. A new server must answer a new request before recovery can pass. | `test_timeout_then_restart` expects `enabled → timeout → enabled` in order. |

The mock serves one request on an ephemeral loopback port, records the method and path, then closes. The timeout case withholds the response until the client returns or a 3 s guard expires. Its socket timeout is 0.2 s. Other mock reads use 2 s. A truncated body or one larger than 64 KiB fails the read. The [tests](tests/test_probe.py) cover both cases. The socket timeouts apply per operation. There is no network delay model.

The [optional guest run](qemu_smoke.py) starts two separate QEMU processes in sequence. Each uses the same source flash with a disposable overlay. It waits up to roughly 180 s for TLS and makes at most 12 Manager reads with a 10 s socket timeout. Only `starting` permits another read after 5 s. The monitor has a 10 s deadline, followed by a 360 s limit on the TLS and sampling phase per guest. A failed check stops the run. Both starts must report `enabled` and leave the source image digest unchanged.

The mock restarts a listener after an injected timeout. The guest run tests a second cold start with a fresh overlay. Neither case proves recovery of persistent guest state, host power, a physical board or its peripherals. The [C11 boot exercise](../../08-ram-boot-verification/src/boot.c) and [its tests](../../08-ram-boot-verification/tests/test_boot.c) show why the final state and the preceding attempt need their own evidence.

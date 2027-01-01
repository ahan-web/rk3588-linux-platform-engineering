"""Opt-in test with two disposable Romulus guests. Run from the image directory."""

import base64
import getpass
import hashlib
import http.client
import json
from pathlib import Path
import re
import signal
import ssl
import subprocess
import time
import warnings

from probe import read_status


IMAGE = Path("obmc-phosphor-image-romulus.static.mtd")
SHA256 = "820341076803f1955bc31e647a512c79f9add4f5233d0697678bab4604c7bb25"
COMMAND = [
    "qemu-system-arm", "-M", "romulus-bmc", "-m", "256", "-no-reboot",
    "-display", "none", "-serial", "null", "-qmp", "stdio", "-snapshot",
    "-drive", f"file={IMAGE},format=raw,if=mtd",
    "-nic", "user,restrict=on,ipv6=off,hostfwd=tcp:127.0.0.1:0-:443",
    "-sandbox", "on,obsolete=deny,elevateprivileges=deny,spawn=deny,resourcecontrol=deny",
]


def check_image():
    if hashlib.sha256(IMAGE.read_bytes()).hexdigest() != SHA256:
        raise SystemExit("Unexpected image digest")


def forwarded_port(guest):
    # Let QEMU allocate the loopback port and read it back from its own monitor.
    if "QMP" not in json.loads(guest.stdout.readline()):
        raise SystemExit("Missing QMP greeting")
    for command in ({"execute": "qmp_capabilities"},
                    {"execute": "human-monitor-command",
                     "arguments": {"command-line": "info usernet"}}):
        command["id"] = command["execute"]
        print(json.dumps(command), file=guest.stdin, flush=True)
        while True:
            message = json.loads(guest.stdout.readline())
            if "event" in message:
                continue
            if message.get("id") != command["id"] or "return" not in message:
                raise SystemExit("Unexpected QMP response")
            reply = message["return"]
            break
    match = re.search(r"TCP\[HOST_FORWARD\]\s+\d+\s+127\.0\.0\.1\s+(\d+)\s+\S+\s+443\b", reply)
    if not match:
        raise SystemExit("No private HTTPS forward")
    return int(match.group(1))


def sample(guest, headers, start):
    signal.alarm(10)
    port = forwarded_port(guest)
    signal.alarm(360)
    host = "127.0.0.1"
    # Trust only the first certificate seen on this disposable guest's port.
    while time.monotonic() - start < 180 and guest.poll() is None:
        time.sleep(2)
        try:
            cert = ssl.get_server_certificate((host, port), timeout=3)
        except OSError:
            continue
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
        context.check_hostname = False
        context.load_verify_locations(cadata=cert)
        break
    else:
        raise SystemExit("Guest TLS unavailable")

    for attempt in range(1, 13):
        if guest.poll() is not None:
            raise SystemExit("Guest stopped")
        client = http.client.HTTPSConnection(host, port, context=context, timeout=10)
        result = read_status(client, headers)
        print(f"read={attempt} elapsed_s={time.monotonic() - start:.2f} result={result}",
              flush=True)
        if result != "starting":
            return result
        if attempt < 12:
            time.sleep(5)
    return "starting"


def deadline(signum, frame):
    raise SystemExit("Guest deadline exceeded")


def stop(guest):
    guest.terminate()
    try:
        guest.wait(timeout=10)
    except subprocess.TimeoutExpired:
        guest.kill()
        guest.wait(timeout=5)


def cold_start(headers):
    start = time.monotonic()
    guest = subprocess.Popen(COMMAND, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                             text=True)
    try:
        return sample(guest, headers, start)
    finally:
        signal.alarm(0)
        stop(guest)
        guest.stdin.close()
        guest.stdout.close()
        check_image()


def main():
    check_image()
    with warnings.catch_warnings():
        warnings.simplefilter("error", getpass.GetPassWarning)
        pair = getpass.getpass("Disposable guest only (user:password): ")
    user, _, password = pair.partition(":")
    if not user or not password:
        raise SystemExit("Expected a guest user and password")
    signal.signal(signal.SIGALRM, deadline)
    headers = {"Authorization": "Basic " + base64.b64encode(pair.encode()).decode()}
    for boot in (1, 2):
        print(f"QEMU cold start {boot}", flush=True)
        if cold_start(headers) != "enabled":
            raise SystemExit("Manager did not report Enabled")
    print("Both guests reported Enabled. Source image unchanged.")


if __name__ == "__main__":
    main()

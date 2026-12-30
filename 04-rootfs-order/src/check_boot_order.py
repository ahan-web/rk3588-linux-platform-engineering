"""Check a synthetic image inventory against build and boot timelines."""

import argparse
import json
from pathlib import Path


def ordered(events, required):
    if any(event not in events for event in required):
        return False
    positions = [events.index(event) for event in required]
    return positions == sorted(positions)


def check(data):
    build, files, boot = data["build"], data["files"], data["boot"]
    errors = []
    if data["driver"] == "module":
        if not ordered(build, ["build_module", "assemble"]):
            errors.append("module must be built before assembly")
        if "radio_module" not in files:
            errors.append("module missing from image")
        if "probe" in boot and not ordered(boot, ["mount", "probe"]):
            errors.append("module probe requires mounted root")
    elif data["driver"] != "builtin":
        errors.append("unknown driver mode")

    if "copy_package" in build and "install_package" not in build:
        errors.append("firmware package copied but never installed")
    elif not ordered(build, ["assemble", "copy_package", "install_package", "seal"]):
        errors.append("expected assembly, package copy, installation and sealing in order")
    if "radio_firmware" not in files:
        errors.append("firmware missing from image")
    if not ordered(boot, ["enumerate", "probe", "request"]):
        errors.append("expected enumeration, probe and request in order")
    if "mount" not in boot:
        errors.append("root never mounted")
    elif "request" in boot and boot.index("request") < boot.index("mount"):
        errors.append("firmware requested before mount")
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixture", type=Path)
    data = json.loads(parser.parse_args().fixture.read_text(encoding="utf-8"))
    errors = check(data)
    if errors:
        print(*errors, sep="\n")
        return 1
    print("Image contents and first request order agree.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

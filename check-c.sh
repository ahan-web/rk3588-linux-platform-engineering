#!/bin/sh
set -eu

tmp=${TMPDIR:-/tmp}
case $tmp in
    /*) ;;
    *) tmp=$PWD/$tmp ;;
esac
export TMPDIR="$tmp"
out=$(mktemp -d "$tmp/linux-labs.XXXXXX")
trap 'rm -f "$out/demo" "$out/tests" && rmdir "$out"' EXIT
trap 'exit 1' HUP INT TERM

for lab in 01-ddr-handoff 02-pcie-routing 03-rx-integrity 04-rootfs-order \
           05-camera-handoff 06-image-diff 07-dfi-snapshot 08-ram-boot-verification \
           09-offline-install-retry 10-host-network-restore 11-xorg-screen-init 12-sd-bus-width
do
    printf '\n%s\n' "$lab"
    (
        cd "./$lab"
        set -- -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc
        cc "$@" src/*.c -lm -o "$out/demo"
        "$out/demo"
        status=0
        "$out/demo" --fault || status=$?
        if [ "$status" -ne 1 ]; then
            echo "Expected --fault to exit 1, got $status" >&2
            exit 1
        fi
        cc "$@" -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/tests"
        "$out/tests"
    )
done
echo "All 12 C11 labs passed."

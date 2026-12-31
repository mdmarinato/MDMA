#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Offline evidence runner for already-prepared local lab sources. No fetch,
# flash, hardware, audio capture, release, deployment or external stations.
set -eu
if [ "$#" -ne 6 ]; then
    echo "Usage: $0 PREPARED_DINGHY PINNED_ROUTER LITTLESEED LITTLESEED_COMMIT PREPARED_LWIP PINNED_BEARSSL" >&2
    exit 2
fi
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
dinghy=$(CDPATH= cd -- "$1" && pwd)
router=$(CDPATH= cd -- "$2" && pwd)
seed=$(CDPATH= cd -- "$3" && pwd)
seed_rev=$(git -C "$seed" rev-parse --verify "$4^{commit}")
lwip=$(CDPATH= cd -- "$5" && pwd)
bear=$(CDPATH= cd -- "$6" && pwd)
revision=$(sed -n 's/^revision=//p' "$root/firmware/prepare-dinghy.sh")
test "$(git -C "$dinghy" rev-parse HEAD)" = "$revision"
revision=$(sed -n 's/^ROUTER_REV = "\([^"]*\)"/\1/p' "$root/firmware/build.py")
test "$(git -C "$router" rev-parse HEAD)" = "$revision"
test "$(git -C "$lwip/lwip" rev-parse HEAD)" = 77dcd25a72509eb83f72b033d219b1d40cd8eb95
test "$(git -C "$bear" rev-parse HEAD)" = 8ef7680081c61b486622f2d983c0d3d21e83caad
test -z "$(git -C "$bear" status --porcelain)"
# Refuse stale prepared source; the host harnesses reuse actual patched
# firmware paths rather than substituting a new implementation.
for p in dinghy.c mdma_access.h mdma_ble.h mdma_ble_driver.h mdma_ble_output.h mdma_ble_clock.h mdma_groove.c mdma_visual_signal.h; do
    if ! cmp -s "$root/firmware/src/$p" "$dinghy/firmware/src/$p"; then
        echo "Stale prepared overlay: $p" >&2
        exit 2
    fi
done
printf 'MDMA commit: %s\nLittleSeed commit: %s\n' "$(git -C "$root" rev-parse HEAD)" "$seed_rev"
if [ -n "$(git -C "$root" status --porcelain)" ]; then
    echo 'MDMA source has local changes; report is not a committed-tree qualification.'
fi
cd "$root"
make check visual-host
python3 labs/native-radio/test_link_evidence.py
firmware/tests/usb-lead.sh "$dinghy" "$seed" "$seed_rev"
firmware/tests/ble-interop-lab.sh "$dinghy" "$router"
firmware/tests/ble-vs-coexist.sh "$dinghy" "$router"
firmware/tests/ble-sequencers-cross.sh "$router" "$seed" "$dinghy" "$seed_rev"
MDMA_NATIVE_ONLY_LAB=1 MDMA_NATIVE_ISOLATED_BENCH=1 \
MDMA_NATIVE_FULL_RECORD_LAB=1 MDMA_TLS_FIXTURE=rsa \
MDMA_TLS_AUDIO_FIXTURE=stereo320 MDMA_TLS_ICY_FIXTURE=1 \
MDMA_NATIVE_CHAIN_RX_LAB=1 MDMA_NATIVE_EARLY_ARP_LAB=1 \
MDMA_TEST_PACED_FIXTURE=1 MDMA_TEST_RENEW_FIXTURE=1 \
MDMA_TEST_RENEW_FAILURE_FIXTURE=1 \
    labs/native-radio/test_tls_tcp.sh "$lwip" "$bear" "$router"
echo 'Offline preflight PASS; stock target, Chrome/CI, hardware, origin and release gates remain separate.'

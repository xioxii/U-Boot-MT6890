#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
#
# Build and validate the offline MT6890 CPE ATF candidate from the pinned
# vendor v1.6 source baseline and reviewed source-fix 0005.
#
# This script never accesses a device, never flashes, and never copies or
# modifies signing keys. Final device certificate signing is a separate
# authorized step using the existing OpenWrt signing installation.

set -Eeuo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
OUT_DIR=${1:-/tmp/opencode/mt6890-atf-build}
JOBS=${JOBS:-$(nproc)}

if [ -z "${CROSS_COMPILE:-}" ]; then
    DEFAULT_TC=/data24/PROJEK24/immortalwrt24/staging_dir/toolchain-aarch64_cortex-a55_gcc-12.3.0_musl/bin/aarch64-openwrt-linux-
    if [ -x "${DEFAULT_TC}gcc" ]; then
        CROSS_COMPILE=$DEFAULT_TC
    else
        CROSS_COMPILE=aarch64-linux-gnu-
    fi
fi

for tool in python3 make patch sha256sum "${CROSS_COMPILE}gcc"; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "ERROR: required build tool not found: $tool" >&2
        exit 1
    fi
done

mkdir -p -- "$OUT_DIR"
OUT_DIR=$(CDPATH= cd -- "$OUT_DIR" && pwd)

echo "MT6890 ATF standalone offline build"
echo "Source baseline: $SCRIPT_DIR/src"
echo "Build directory: $OUT_DIR"
echo "Cross compiler:  $("${CROSS_COMPILE}gcc" --version | head -n 1)"
echo "Parallel jobs:   $JOBS"
echo "NO_FLASH; NO_DEVICE_ACCESS; NO_KEY_COPY"

"${PYTHON:-python3}" "$SCRIPT_DIR/prepare-cpe-atf.py" \
    "$SCRIPT_DIR/src" "$SCRIPT_DIR" "$OUT_DIR"

(
    cd "$OUT_DIR/source/custom/build"
    make -j"$JOBS" all \
        LOCAL_PATH="$OUT_DIR/source/custom/build" \
        PRODUCT_OUT="$OUT_DIR/out" \
        CROSS_COMPILE="$CROSS_COMPILE" \
        MTK_PLATFORM=mt6890 \
        MTK_BASE_PROJECT=evb6890v1_64_cpe \
        MTK_TARGET_PROJECT=evb6890v1_64_cpe
)

# Rebuild artifacts have a new embedded build timestamp, so validation checks
# structure, layout, markers, and ELF properties instead of byte identity with
# an older build.
"${PYTHON:-python3}" "$SCRIPT_DIR/validate-atf.py" "$OUT_DIR/out"

echo "MT6890_ATF_BUILD_OK: $OUT_DIR/out/tee.img"
echo "tee.img is the vendor image-protected ATF package."
echo "Final mt6890 certificate signing (tee-verified.img) is a separate authorized step."
echo "Do not flash raw BL31, unsigned, or unverified artifacts."

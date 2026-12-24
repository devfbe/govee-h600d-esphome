#!/usr/bin/env bash
# Builds the firmware and refuses an image that would brick the bulb.
set -euo pipefail
. "$(dirname "$0")/common.sh"
esphome compile h600d.yaml
b=$ROOT/.esphome/build/h600d
img=$b/build/firmware.ota.bin
grep -qix 'CONFIG_PARTITION_TABLE_OFFSET=0xC000' "$b/sdkconfig.h600d" || { echo "STOP: partition table is not at 0xC000, do NOT install this image" >&2; exit 1; }
size=$(stat -c %s "$img")
[ "$size" -le 1900544 ] || { echo "STOP: $size bytes, the slot holds only 1900544" >&2; exit 1; }
echo
echo "OK: $size bytes, $((size * 100 / 1900544)) % of the slot, partition table at 0xC000"
echo "$img"
echo "The image contains your Wi-Fi password in plain text. Do not share it."

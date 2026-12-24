#!/usr/bin/env bash
# prepare.sh <firmware.ota.bin> <server IP> <web folder>
# Run with sudo. Set WEBGROUP if your web server uses an unusual group.
# Checks the image, copies it to where the bulb looks and writes both answers.
set -euo pipefail
img=$1 ip=$2 www=$3
die() { echo "STOP: $*" >&2; exit 1; }
byte() { od -An -tu1 -j"$1" -N1 "$img" | tr -d ' '; }
size=$(stat -c %s "$img")
[ "$(byte 0)" = 233 ] || die "not an ESP image"
[ "$(byte 12)" = 5 ]  || die "not built for the ESP32-C3"
[ "$size" -le 1900544 ] || die "too big for the slot (max 1900544 bytes)"
[ "$(od -An -tx4 -j32 -N4 "$img" | tr -d ' ')" = abcd5432 ] || die "no app image (did you take firmware.factory.bin?)"
# the group nginx runs with, from its own configuration
group=${WEBGROUP:-$(nginx -T 2>/dev/null | awk '$1 == "user" { sub(";", ""); print $NF; exit }' || true)}
group=${group:-$(getent group www-data nginx http | head -1 | cut -d: -f1 || true)}
[ -n "$group" ] || die "web server group not found, run with WEBGROUP=<group>"
umask 027
md5=$(md5sum "$img" | cut -c1-32)
name="$md5-H600D_WIFI_BLE_HW4.01.00_SW1.00.15_OTA.bin"
mkdir -p "$www/govee-public/upgrade-pack"
install -m 640 "$img" "$www/govee-public/upgrade-pack/$name"
answer() { printf '{"checkVersion":{"sku":"%s","versionHard":"%s","versionSoft":"%s","needUpdate":%s,"downloadUrl":"%s","channelType":0,"md5":"%s","size":%s,"time":29967852},"message":"success","status":200}' "$@"; }
answer "" "" "" false "" "" 0 > "$www/no-update.json"
# the bulb compares only the MIDDLE 16 characters of the MD5
answer H600D 4.01.00 1.00.15 true "http://$ip/govee-public/upgrade-pack/$name" "${md5:8:16}" "$size" > "$www/update.json"
cp "$www/no-update.json" "$www/wifiCheckVersion.json"
# not world-readable: the image contains your Wi-Fi password
chgrp -R "$group" "$www"
echo "ready, still answering \"no update\". Image: $size bytes, md5 ${md5:8:16}"

#!/usr/bin/env bash
# Creates secrets.yaml with random keys. Asks for your Wi-Fi.
set -euo pipefail; umask 077; cd "$(dirname "$0")/.."
[ -e secrets.yaml ] && { echo "secrets.yaml exists already"; exit 1; }
read -rp "Wi-Fi name: " ssid; read -rsp "Wi-Fi password: " pass; echo
esc() { local v=${1//\\/\\\\}; printf %s "${v//\"/\\\"}"; }
cat > secrets.yaml <<EOF
wifi_ssid: "$(esc "$ssid")"
wifi_password: "$(esc "$pass")"
ap_password: "$(openssl rand -hex 8)"
ota_password: "$(openssl rand -hex 16)"
api_key: "$(openssl rand -base64 32)"
EOF
echo "secrets.yaml written - keep a copy in your password manager"

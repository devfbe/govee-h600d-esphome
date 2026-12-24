#!/usr/bin/env bash
# update.sh <ip or name>...   Sends the built image to bulbs that already run ESPHome, all at once.
set -euo pipefail
. "$(dirname "$0")/common.sh"
[ $# -gt 0 ] || { sed -n 2p "$0"; exit 2; }
pids=(); rc=0
for ip in "$@"; do
  esphome upload h600d.yaml --device "$ip" 2>&1 | tr '\r' '\n' | grep --line-buffered -E 'Update took|successful|ERROR' | sed "s/^/$ip  /" & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p" || rc=1; done
exit $rc

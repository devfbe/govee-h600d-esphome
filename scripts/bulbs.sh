#!/usr/bin/env bash
# bulbs.sh status <ip>...          name, build, chip temperature, light (read-only)
# bulbs.sh dim <percent> <ip>...   brightness of all bulbs at once
# bulbs.sh colors <ip>...          red, green, blue, warm white, cold white at 15 %, then the old state
set -euo pipefail
. "$(dirname "$0")/common.sh"
[ $# -ge 2 ] || { sed -n 2,4p "$0"; exit 2; }
exec "$RUNTIME" run --rm --network host -v "$ROOT:/config:ro" --entrypoint python3 "$IMAGE" /config/scripts/bulbs.py "$@"

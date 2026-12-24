# shellcheck shell=bash
# Sourced by the other scripts: ESPHome version and container runtime.
ESPHOME_VERSION=${ESPHOME_VERSION:-2026.12.2}
IMAGE=ghcr.io/esphome/esphome:$ESPHOME_VERSION
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
RUNTIME=${RUNTIME:-$(command -v podman || command -v docker)} || { echo "podman or docker is required" >&2; exit 1; }
[ -e "$ROOT/secrets.yaml" ] || { echo "secrets.yaml is missing, run scripts/make-secrets.sh" >&2; exit 1; }
mkdir -p "$ROOT/.esphome/cache"   # keeps the compiler between builds
esphome() { "$RUNTIME" run --rm --network host -v "$ROOT:/config" -v "$ROOT/.esphome/cache:/cache" "$IMAGE" "$@"; }

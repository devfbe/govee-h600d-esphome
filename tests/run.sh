#!/usr/bin/env bash
# Compares levels.h with values recorded from the light code of Govee firmware 1.00.14.
set -euo pipefail; cd "$(dirname "$0")"
${CXX:-g++} -std=c++20 -Wall -Wextra -Werror -o levels levels.cpp
n=$(($(wc -l < levels.csv) - 1)); [ "$n" -ge 500 ] || { echo "levels.csv is incomplete: $n settings" >&2; exit 1; }
diff <(tail -n +2 levels.csv | cut -d, -f6-) <(tail -n +2 levels.csv | cut -d, -f1-5 | tr , ' ' | ./levels)
echo "OK: $n light settings identical to the original firmware"

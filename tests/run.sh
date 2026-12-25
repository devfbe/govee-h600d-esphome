#!/usr/bin/env bash
# Checks levels.h against values recorded from Govee firmware 1.00.14, and its limits and dimming curves.
set -euo pipefail; cd "$(dirname "$0")"
${CXX:-g++} -std=c++20 -Wall -Wextra -Werror -o levels levels.cpp
tail -n +2 levels.csv | tr , ' ' | ./levels

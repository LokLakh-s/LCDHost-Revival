#!/usr/bin/env bash
# Prints the version of LCDHost: the VERSION of project() in CMakeLists.txt.
set -euo pipefail
src=$(cd "$(dirname "$0")/.." && pwd)
version=$(sed -n 's/^project(LCDHost VERSION \([0-9][0-9.]*\).*/\1/p' "$src/CMakeLists.txt")
if [ -z "$version" ]; then
    echo "error: no \"project(LCDHost VERSION ...)\" line in CMakeLists.txt" >&2
    exit 1
fi
echo "$version"

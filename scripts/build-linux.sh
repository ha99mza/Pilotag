#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$project_root"
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build build-linux --parallel
QT_QUICK_BACKEND=software ctest --test-dir build-linux --output-on-failure

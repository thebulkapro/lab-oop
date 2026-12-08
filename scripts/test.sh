#!/bin/bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
QMAKE="${QMAKE:-$ROOT/.qt/5.14.2/clang_64/bin/qmake}"
[[ "$($QMAKE -query QT_VERSION)" == "5.14.2" ]] || { echo "Нужен Qt 5.14.2"; exit 1; }
mkdir -p "$ROOT/build-tests"
cd "$ROOT/build-tests"
"$QMAKE" "$ROOT/tests/tests.pro"
make -j4
QT_QPA_PLATFORM=offscreen ./lab_tests "$@"

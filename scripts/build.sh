#!/bin/bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
QMAKE="${QMAKE:-$ROOT/.qt/5.14.2/clang_64/bin/qmake}"
if [[ ! -x "$QMAKE" ]]; then
    echo "Не найден qmake. Запустите scripts/install-qt.sh или задайте QMAKE."
    exit 1
fi
VERSION="$($QMAKE -query QT_VERSION)"
if [[ "$VERSION" != "5.14.2" ]]; then
    echo "Нужен Qt 5.14.2, найден $VERSION."
    exit 1
fi
mkdir -p "$ROOT/build"
cd "$ROOT/build"
"$QMAKE" "$ROOT/FiguresLab.pro"
make -j4
printf '\nСборка готова: %s/build/FiguresLab.app\n' "$ROOT"

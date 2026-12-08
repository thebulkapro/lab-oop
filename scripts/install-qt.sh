#!/bin/bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
# Только инструменты сборки, Widgets, Sql, Test и плагины (включая SQLite).
python3 -m venv .venv
.venv/bin/python -m pip install 'aqtinstall==3.3.0'
.venv/bin/aqt install-qt mac desktop 5.14.2 clang_64 --archives qtbase -O .qt
.qt/5.14.2/clang_64/bin/qmake -v

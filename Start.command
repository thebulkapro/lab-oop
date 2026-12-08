#!/bin/bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
if [[ ! -x "$ROOT/build/FiguresLab.app/Contents/MacOS/FiguresLab" ]]; then
    "$ROOT/scripts/build.sh"
fi
open "$ROOT/build/FiguresLab.app"

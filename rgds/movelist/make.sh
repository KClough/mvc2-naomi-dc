#!/bin/sh
# make.sh MVSC2.BIN: the move list's tables and pictures from your own arcade set -> rgds/out/movelist. Then run rgds/build.sh
set -eu
[ -f "${1:-}" ] || { echo "usage: make.sh path/to/mvsc2.bin"; exit 1; }
ROM=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); H=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$H/../out/movelist/tmp"; cd "$H/../out/movelist"
export PYTHONDONTWRITEBYTECODE=1
python3 "$H/extract.py"
python3 "$H/gen.py"
python3 "$H/faces.py" "$ROM" tmp
python3 "$H/gfx.py" "$PWD/tmp/gfx" "$PWD/tmp/sel.bin" "$PWD"
rm -rf tmp
ls -l movelist.bin

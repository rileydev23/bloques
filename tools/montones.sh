#!/usr/bin/env bash
# Simula los montones de la caja: ./tools/montones.sh [set] ["bolsas"] ["semillas"]
cd "$(dirname "$0")/.."; export BL="${BLENDER:-/c/Program Files (x86)/Steam/steamapps/common/Blender/blender.exe}" S="${1:-10334}"
python -I tools/caja.py $S
for b in ${2:-0 1 2 3 4 5 6 7 8}; do for s in ${3:-1 2}; do echo "$b $s"; done; done | xargs -P "${J:-5}" -L1 bash -c 'nice -n 19 "$BL" -b --factory-startup -P tools/caja.py -- $S $0 $1 2>&1 | grep -E "MONTON|Error" | head -3'

#!/usr/bin/env bash
# Rehace sólo las formas de biblioteca/auto.tsv, en 4 procesos:  ./tools/hornear_auto.sh <carpeta ldraw>
cd "$(dirname "$0")/.."; for k in 0 1 2 3; do (mapfile -t F < <(grep -v '^#' biblioteca/auto.tsv | cut -f1 | awk "NR%4==$k"); nice -n 19 python biblioteca/hornear_ldraw.py "${1:?uso: hornear_auto.sh <carpeta ldraw>}" "${F[@]}") & done; wait

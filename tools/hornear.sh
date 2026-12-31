#!/usr/bin/env bash
# Rehace todas las mallas de la biblioteca:  ./tools/hornear.sh <carpeta ldraw>
cd "$(dirname "$0")/.."; B="${BLENDER:-/c/Program Files (x86)/Steam/steamapps/common/Blender/blender.exe}"
nice -n 19 python biblioteca/hornear_ldraw.py "${1:?uso: hornear.sh <carpeta ldraw>}"
nice -n 19 "$B" -b --factory-startup -P biblioteca/hornear.py 2>&1 | grep -E 'ERROR|Error|BIBLIOTECA'

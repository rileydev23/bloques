#!/usr/bin/env bash
# Versión web: compila el mismo código a WebAssembly y la deja en build/web.   ./web/build.sh   (necesita Emscripten; EMSDK=carpeta si no está en ~/emsdk)
set -e
cd "$(dirname "$0")/.."; EMSDK="${EMSDK:-$HOME/emsdk}"
if ! command -v em++ > /dev/null; then
  py=$(ls -d "$EMSDK"/python/*/python.exe 2> /dev/null | tail -1); [ -n "$py" ] && export EMSDK_PYTHON="$py"  # en Windows, el que trae Emscripten
  export EM_CONFIG="$EMSDK/.emscripten" PATH="$EMSDK/upstream/emscripten:$PATH"
fi
B=build/web; mkdir -p "$B"
C="-std=c++20 -O3 -fwasm-exceptions -Wall -Wextra -Iweb -Ithird_party/stb -sUSE_SDL=2"; P=; O=
for f in src/main.cpp src/mundo.cpp src/render.cpp src/ui.cpp web/pdf_web.cpp; do  # a la vez, y sólo lo que haya cambiado
  o="$B/obj/$(basename "$f" .cpp).o"; O="$O $o"; mkdir -p "$B/obj"
  [ -f "$o" ] && [ -z "$(find src web third_party/stb -newer "$o" \( -name '*.h' -o -path "$f" \))" ] || { em++ $C -c "$f" -o "$o" & P="$P $!"; }
done; for p in $P; do wait "$p"; done
em++ -O3 -fwasm-exceptions -sUSE_SDL=2 $O \
  -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=128MB -sSTACK_SIZE=2MB -sEXIT_RUNTIME=1 -sFORCE_FILESYSTEM=1 -lidbfs.js \
  -sEXPORTED_RUNTIME_METHODS=FS,ccall,HEAPU8 -sEXPORTED_FUNCTIONS=_main,_malloc,_free \
  --shell-file web/pagina.html -o "$B/index.html"
cp -r web/manuales.js web/creditos.html web/favicon.ico web/icono.png web/pdfjs "$B/"; mkdir -p "$B/licencias"; lic() { [ ! -f "$1" ] || cp "$1" "$B/licencias/$2"; }
lic LICENSE LICENSE.txt; lic biblioteca/AUTORES-LDRAW.md AUTORES-LDRAW.txt; lic biblioteca/LICENCIA-CC-BY-4.0.txt LICENCIA-CC-BY-4.0.txt; lic data/Baloo2-OFL.txt Baloo2-OFL.txt; lic data/Ionicons-MIT.txt Ionicons-MIT.txt; lic data/sonidos/CREDITOS.txt SONIDOS.txt
 rm -f "$B/index.data"
"${EMSDK_PYTHON:-python3}" -I web/empaqueta.py . "$B/bloques.paq"
ls -l "$B"

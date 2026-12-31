#!/usr/bin/env bash
# Compila la app y las pruebas (MinGW UCRT64 de MSYS2), las ejecuta y deja build/ lista para abrir.   ./build.sh [clean]
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
if ! [ -x /ucrt64/bin/cmake.exe ]; then
  W="$(cd "$HERE" && pwd -W 2>/dev/null || echo "$HERE")"
  exec env MSYSTEM=UCRT64 CHERE_INVOKING=1 /c/msys64/usr/bin/bash -l "$W/build.sh" "$@"
fi
cd "$HERE"; export PATH="/ucrt64/bin:$PATH"; B=build
[ "$1" = clean ] && rm -rf "$B"
cmake -S . -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build "$B"
for d in SDL2 SDL3 libiconv-2; do [ -f "$B/$d.dll" ] || cp "/ucrt64/bin/$d.dll" "$B/"; done
T="$(mktemp -d)"; for s in sets/*/; do s=$(basename "$s"); "$B/test_armado.exe" "$s" > "$T/$s" & P="$P $!"; done  # cada set se arma en su proceso
"$B/test_mundo.exe"; mal=0; for p in $P; do wait "$p" || mal=1; done; cat "$T"/*; rm -r "$T"; exit $mal

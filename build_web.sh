#!/usr/bin/env bash
# Builds the browser version of Temple Dash 3D into build_web/
# (index.html + index.js + index.wasm). Needs Emscripten (emcc) on PATH.
set -euo pipefail
cd "$(dirname "$0")"
OBJ=build_web/obj
mkdir -p "$OBJ"

FLAGS="-std=c++17 -O2"

# Debian/Ubuntu's emscripten 3.1.6 package crashes in its HTML minifier.
EXTRA=""
if emcc --version | head -1 | grep -q " 3\.1\.6 "; then EXTRA="-sMINIFY_HTML=0"; fi

# Compatibility layer: replaces GLUT/GLU calls that Emscripten doesn't provide.
emcc $FLAGS -DWC_IMPL -Iweb -c web/webcompat.cpp -o "$OBJ/webcompat.o"

# Game sources, each with the compatibility header force-included.
for f in src/*.cpp; do
  emcc $FLAGS -include web/webcompat.h -c "$f" -o "$OBJ/$(basename "${f%.cpp}").o"
done

emcc $FLAGS "$OBJ"/*.o \
  -o build_web/index.html --shell-file web/shell.html \
  -sLEGACY_GL_EMULATION=1 -sGL_UNSAFE_OPTS=0 -lglut -lGL \
  -sALLOW_MEMORY_GROWTH=1 $EXTRA \
  -sEXPORTED_FUNCTIONS=_main,_malloc,_free

rm -rf "$OBJ"
echo "Built: build_web/index.html, index.js, index.wasm"

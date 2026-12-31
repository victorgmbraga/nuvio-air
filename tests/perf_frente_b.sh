#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes focados da Frente B (cache texto sem RGB, legenda sem rasterizacao de prefixos,
# bordaMini pool sem recriacao de FBO, despejoDevido por env var, vidro VS density solve).
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR}/nuvio-perf-frente-b.XXXXXX")
trap 'rm -rf "$work"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  [ "$source" != src/main.c ] && sources+=("$source")
done
cc "${sources[@]}" tests/perf_frente_b.c -Isrc -o "$work/teste" \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined
NUVIO_DADOS="$work" "$work/teste"

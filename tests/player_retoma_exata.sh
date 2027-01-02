#!/bin/bash
# O video volta no segundo em que parou, na build sem conta (NV_RETOMA_EXATA). O app inteiro e
# compilado, com o pipeline de video falso. Ver tests/player_retoma_exata.c.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-retoma-exata.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-std=gnu11 -O0 -g -Isrc -DNV_SEM_CONTA -Wno-deprecated-declarations -Wno-macro-redefined)
if [[ "$(uname -s)" == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  flags+=(-DNV_LINUX_DESKTOP "${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
renomes=()
for nome in tocar parar pausar buscar pausa_confirmada tocando pronto ativo falhou conflito_recurso pos duracao url_atual; do
  renomes+=("-Dvideo_$nome=nv_base_video_$nome")
done
cc "${flags[@]}" "${renomes[@]}" -c src/video.c -o "$work/video.o"
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/video.c) ;; *) sources+=("$source") ;; esac
done
cc "${sources[@]}" tests/player_retoma_exata.c "$work/video.o" "${flags[@]}" -o "$work/test" "${libs[@]}"
mkdir -p "$work/dados"
NUVIO_DADOS="$work/dados" "$work/test"

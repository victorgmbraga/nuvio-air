#!/bin/bash
# O que saiu da build sem conta a pedido (player, pagina do titulo, legendas, Ajustes), nas duas builds (ver o .c).
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-menos-botoes.XXXXXX")
trap 'rm -rf "$dir"' EXIT
export NUVIO_DADOS="$dir/dados"
mkdir -p "$NUVIO_DADOS"
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/player.c|src/detail.c|src/legendasui.c|src/ajustes.c) continue;; esac
  sources+=("$source")
done
flags=(-O1 -g -Isrc -Wno-deprecated-declarations -Wno-macro-redefined)
libs=()
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs+=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a depflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a deplibs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  flags+=(-DNV_LINUX_DESKTOP "${depflags[@]}")
  libs+=("${deplibs[@]}" -ldl -pthread -lm)
fi
# Os objetos comuns uma vez por build; o arquivo visto por dentro entra pelo teste, um de cada vez.
for build in "" -DNV_SEM_CONTA; do
  o="$dir/o$build"; mkdir -p "$o"
  printf '%s\n' "${sources[@]}" src/{player,detail,legendasui,ajustes}.c | xargs -P "$(getconf _NPROCESSORS_ONLN)" -I{} sh -c \
    'f=$1; o=$2; shift 2; cc -c "$f" "$@" -o "$o/$(echo "$f" | tr / _).o"' _ {} "$o" ${build:+"$build"} "${flags[@]}"
  echo "== ${build:-build normal}"
  for t in PLAYER:src_player.c DETALHE:src_detail.c LEGENDA:src_legendasui.c AJUSTES:src_ajustes.c; do
    objs=(); for x in "$o"/*.o; do [ "$x" = "$o/${t#*:}.o" ] || objs+=("$x"); done
    cc tests/menos_botoes.c "${objs[@]}" -DT_${t%%:*} ${build:+"$build"} "${flags[@]}" -o "$dir/test" "${libs[@]}"
    rm -rf "$NUVIO_DADOS"; mkdir -p "$NUVIO_DADOS"
    "$dir/test"
  done
done

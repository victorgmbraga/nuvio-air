#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-proxprefetch.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-O1 -g -Isrc -pthread -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
       -Wall -Wextra -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
fontes=(tests/proxprefetch.c src/posplay.c src/proximo.c src/intro.c src/velocidade.c src/addons.c src/idcanal.c src/watchstate.c src/fontefalha.c src/addonstats.c src/js.c)
cc "${flags[@]}" "${fontes[@]}" -o "$dir/teste"
"$dir/teste"
# A build sem conta (NV_PROXIMO_PRONTO): o mesmo posplay, com o link do proximo sempre ligado.
cc "${flags[@]}" -DNV_SEM_CONTA "${fontes[@]}" -o "$dir/semconta"
"$dir/semconta"

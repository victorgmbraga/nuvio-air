#!/bin/bash
# A pagina do titulo com as duas fichas (NV_FICHA_DUPLA, so na build sem conta).
# SANITIZE=1 liga ASan/UBSan; SANITIZE=thread, o TSan.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ficha-pagina.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=()
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
  thread) flags+=(-fsanitize=thread) ;;
esac
# O mesmo conjunto de link de tests/detalheanime.sh.
cc ${flags[@]+"${flags[@]}"} -DNV_SEM_CONTA -DMETAPROV_NUVIO_S=1 -DMETAPROV_CEDO_MS=200 \
  src/catalogo.c src/cwordem.c tests/ficha_dupla_pagina.c src/cotacat.c \
  src/js.c src/metaep.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c src/artefontes.c \
  -Isrc ${NV_CFLAGS:--I/opt/homebrew/include -I/opt/homebrew/include/SDL2} -pthread \
  -o "$work/test" -O1 -g -Wall -Wno-deprecated-declarations -Wno-macro-redefined
"$work/test"

#!/bin/bash
# A ficha das duas fontes ao mesmo tempo (NV_FICHA_DUPLA, so na build sem conta).
# SANITIZE=1 liga ASan/UBSan; SANITIZE=thread, o TSan.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ficha-dupla.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=()
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
  thread) flags+=(-fsanitize=thread) ;;
esac
cc ${flags[@]+"${flags[@]}"} -std=gnu11 -Wall -Wextra -Wno-missing-field-initializers -g -O1 -pthread -DNV_SEM_CONTA \
  -DMETAPROV_NUVIO_S=1 -DMETAPROV_CEDO_MS=200 \
  ${NV_CFLAGS:--I/opt/homebrew/include -I/opt/homebrew/include/SDL2} -Isrc \
  tests/ficha_dupla.c src/metaprov.c -o "$work/test"
"$work/test"

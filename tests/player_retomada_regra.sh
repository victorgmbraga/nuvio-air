#!/bin/bash
# As regras de ONDE RETOMAR (player.h), nas duas builds, sem SDL aberto nem TV. SANITIZE=1: ASan/UBSan.
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-retomada-regra.XXXXXX")"
trap 'rm -rf "$d"' EXIT
flags=(-O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations
  -Wno-macro-redefined -ffunction-sections -fdata-sections)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "$(uname -s)" = Darwin ]; then poda=-Wl,-dead_strip; else poda=-Wl,--gc-sections; fi
for b in "" -DNV_SEM_CONTA; do
  cc "${flags[@]}" $b src/player.c tests/player_retomada_regra.c "$poda" -lm -o "$d/regra"
  "$d/regra"
done

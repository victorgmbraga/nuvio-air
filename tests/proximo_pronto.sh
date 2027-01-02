#!/bin/bash
# O link do proximo episodio pronto antes dos creditos (NV_PROXIMO_PRONTO). Ver o topo de
# tests/proximo_pronto.c. Roda nas duas builds. SANITIZE=1: ASan/UBSan; SANITIZE=thread: TSan.
set -eu
cd "$(dirname "$0")/.."
flags=(-pthread -O1 -g -Wall -Wextra -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
  thread) flags+=(-fsanitize=thread -fno-omit-frame-pointer) ;;
esac
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-proxpronto.XXXXXX")"
trap 'rm -rf "$d"' EXIT
cc "${flags[@]}" -DNV_SEM_CONTA tests/proximo_pronto.c -o "$d/semconta"
cc "${flags[@]}" tests/proximo_pronto.c -o "$d/normal"
"$d/semconta" > "$d/saida.txt"; grep '^ok' "$d/saida.txt"
if grep -q 'nexus.exemplo' "$d/saida.txt"; then echo "FALHOU: o link foi para o log"; exit 1; fi
"$d/normal"

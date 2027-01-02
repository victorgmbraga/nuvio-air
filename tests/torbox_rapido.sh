#!/bin/bash
# O TorBox em duas etapas (NV_TB_RAPIDO), na build sem conta. Ver o topo de tests/torbox_rapido.c.
# SANITIZE=1 roda com ASan/UBSan; SANITIZE=thread, com TSan.
set -eu
cd "$(dirname "$0")/.."
flags=()
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
  thread) flags+=(-fsanitize=thread -fno-omit-frame-pointer) ;;
esac
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tbrapido.XXXXXX")"
trap 'rm -rf "$d"' EXIT
cc ${flags[@]+"${flags[@]}"} -DNV_SEM_CONTA -Dtime=debrid_test_time -pthread -O1 -g -Wall -Wextra -Isrc \
  src/debrid.c src/js.c src/redeurl.c tests/torbox_rapido.c -o "$d/teste"
"$d/teste" > "$d/saida.txt"
if grep -q 'SEGREDO' "$d/saida.txt"; then echo "FALHOU: a chave foi para o log"; exit 1; fi
if grep -q 'nexus-1.cdn/dl' "$d/saida.txt"; then echo "FALHOU: o link foi para o log"; exit 1; fi
echo "ok  nem a chave nem o link no log"

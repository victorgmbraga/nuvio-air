#!/bin/bash
# O endereco de cada site vale meia hora e sai do cache quando a conexao falha (NV_DNS_LEMBRA), com a
# libcurl de verdade. Ver tests/rede_dns_lembra.c. SANITIZE=1: ASan/UBSan; SANITIZE=thread: TSan.
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-dns-lembra.XXXXXX")"
trap 'rm -rf "$d"' EXIT
flags=(-O1 -g -std=gnu11 -Wall -Wextra -DNV_TPK -Isrc -rdynamic)
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
  thread) flags+=(-fsanitize=thread -fno-omit-frame-pointer) ;;
esac
for b in "" -DNV_SEM_CONTA; do
  cc "${flags[@]}" $b tests/rede_dns_lembra.c src/redeurl.c src/tlsconf.c -pthread -ldl -o "$d/teste"
  "$d/teste" > "$d/saida.txt" || { cat "$d/saida.txt"; exit 1; }
  grep '^ok\|PASS' "$d/saida.txt"
done

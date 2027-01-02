#!/bin/bash
# O cabecalho do MKV lido antes de o player da TV abrir, na build sem conta (ver o topo de
# tests/tpk-mkv-antes.c). Sem rede, sem GL, sem TV.
set -eu
cd "$(dirname "$0")/.."
SDL="-I/opt/homebrew/include $(sdl2-config --cflags) $(sdl2-config --libs)"
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mkvantes.XXXXXX")"
trap 'rm -rf "$d"' EXIT
cc -O1 -g -Wall -DNV_TPK -DNV_SEM_CONTA -Isrc -Itests tests/tpk-mkv-antes.c src/video_tpk.c src/mkvfix.c src/vazao.c src/velocidade.c src/faixasmkv.c src/audioinfo.c src/audioescolha.c src/mkv.c src/capmkv.c -lpthread $SDL -o "$d/teste"
"$d/teste" | grep -v '^\[' 
exit "${PIPESTATUS[0]}"

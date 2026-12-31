#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
OUT="${NV_TEST_OUT:-${TMPDIR:-/tmp}}/nuvio-mkvass-perf-indice"
cc -O1 -g -Wall -Isrc tests/mkvass_perf_indice.c src/legenda.c src/plainass.c src/pgs.c \
  -lpthread -lm -lz -o "$OUT"
"$OUT"
rm -f "$OUT"

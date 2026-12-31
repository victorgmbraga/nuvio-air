#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
OUT="${NV_TEST_OUT:-${TMPDIR:-/tmp}}/nuvio-partes-refcount"
cc -O1 -g -Wall -Isrc tests/partes_refcount.c src/js.c -lpthread -lm -o "$OUT"
"$OUT"
rm -f "$OUT"

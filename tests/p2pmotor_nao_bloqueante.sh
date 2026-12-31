#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
OUT="${NV_TEST_OUT:-${TMPDIR:-/tmp}}/nuvio-p2p-nonblock"
TMP="${TMPDIR:-/tmp}/nuvio-p2p-nonblock-$$"
rm -rf "$TMP"
mkdir -p "$TMP"
cc -O1 -g -Wall -Wextra -Isrc -Wno-deprecated-declarations -Wno-macro-redefined \
  tests/p2pmotor_nao_bloqueante.c src/p2pmotor_motor.c src/p2p.c src/js.c \
  -o "$OUT" -lpthread
"$OUT" "$TMP"
chmod -R +w "$TMP" 2>/dev/null || true
rm -rf "$TMP" "$OUT"

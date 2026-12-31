#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-perf-frente-a.XXXXXX")
trap 'rm -rf "$work"' EXIT

SAN=()
if [ "${SANITIZE:-0}" = "1" ]; then
  SAN=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

cc -std=gnu11 -O1 -g -pthread -DNV_CACHE_TEST "${SAN[@]}" \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  tests/perf_frente_a.c src/js.c src/jsw.c src/contapend.c src/androidcache.c src/catalogo.c \
  -lm -o "$work/perf_a"
"$work/perf_a"

GC_FLAG="-Wl,--gc-sections"
if [ "$(uname -s)" = "Darwin" ]; then
  GC_FLAG="-Wl,-dead_strip"
fi
cc -std=gnu11 -O1 -g -pthread "${SAN[@]}" \
  -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -ffunction-sections -fdata-sections "$GC_FLAG" \
  tests/perf_frente_a_addons.c src/js.c src/jsw.c src/watchstate.c \
  src/addonstats.c src/fontefalha.c src/idcanal.c src/linguas.c src/legextras.c \
  -o "$work/perf_a_addons"
"$work/perf_a_addons"

SDL_FLAGS=$(pkg-config --cflags --libs sdl2 SDL2_image glesv2 2>/dev/null || echo "-I/usr/include/SDL2 -lSDL2 -lSDL2_image -lGLESv2")
# Compila stubs leves para testar tex_piramide_cpu e texHash diretamente com ASan/UBSan.
cat > "$work/tex_stubs.c" <<'EOF'
#include <stddef.h>
#include <stdint.h>
#include "perfiltv.h"
#include "cachearte.h"
int rede_baixar(const char *u, char *d, int n) { (void)u; (void)d; (void)n; return 0; }
int rede_baixar_buf(const char *u, char **b, size_t *n) { (void)u; (void)b; (void)n; return 0; }
int rede_baixar_arquivo(const char *u, const char *p) { (void)u; (void)p; return 0; }
int rede_baixar_arquivo_limite(const char *u, const char *p, long l, int *c) { (void)u; (void)p; (void)l; (void)c; return 0; }
int rede_baixar_buf_limite(const char *u, unsigned char **b, size_t *n, long l, int *c) { (void)u; (void)b; (void)n; (void)l; (void)c; return 0; }
int rede_ultimo_http(void) { return 0; }
const char *rede_ultimo_erro(void) { return ""; }
void gfx_tex_esquecer(unsigned int t) { (void)t; }
int dados_modo_recuperacao(void) { return 0; }
void posterprov_hook_estado(int (*fn)(const char *)) { (void)fn; }
void corviva_extrair_amostra(const unsigned char *rgba, int w, int h, float *r, float *g, float *b, int *ok) {
  (void)rgba; (void)w; (void)h; if (r) *r = 0; if (g) *g = 0; if (b) *b = 0; if (ok) *ok = 0;
}
void *webp_decodificar_sup(const unsigned char *buf, size_t n, int maxW, int maxH) {
  (void)buf; (void)n; (void)maxW; (void)maxH; return NULL;
}
int webp_eh_cabecalho(const unsigned char *buf, size_t n) { (void)buf; (void)n; return 0; }
void dados_pasta_arte(char *dst, size_t cap) { if (dst && cap) dst[0] = 0; }
EOF
cc -std=gnu11 -O1 -g -pthread "${SAN[@]}" \
  -Isrc -ffunction-sections -fdata-sections "$GC_FLAG" \
  tests/perf_frente_a_tex.c "$work/tex_stubs.c" src/perfiltv.c src/cachearte.c \
  $SDL_FLAGS -lm -lz -o "$work/perf_a_tex"
"$work/perf_a_tex"

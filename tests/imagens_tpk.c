// NO .TPK, JPEG E WEBP ABREM PELAS BIBLIOTECAS DO PACOTE (jpegrapido.c, webp.c). Na S95D a
// libjpeg do sistema nao abre, e a libwebp dela leva 700 ms num fundo de 1280x720.
// Aqui: o tamanho que sai, as cores, arquivo estragado e quatro fios ao mesmo tempo.
//   bash tests/imagens_tpk.sh
#include "jpegrapido.h"
#include "webp.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern size_t WebPEncodeRGB(const uint8_t *, int, int, int, float, uint8_t **);
enum { W = 1920, H = 1080 };
static unsigned char *rgb, *jpg;
static uint8_t *webp;
static size_t nJpg, nWebp;

static void confere(SDL_Surface *s, int w, int h) {
  int i;
  assert(s && s->w == w && s->h == h && s->format->format == SDL_PIXELFORMAT_ABGR8888);
  for (i = 0; i < 81; i++) {   // longe das bordas: a reducao mistura vizinhos
    int x = (i % 9 + 1) * w / 10, y = (i / 9 + 1) * h / 10, c;
    const unsigned char *p = (unsigned char *)s->pixels + y * s->pitch + x * 4;
    const unsigned char *q = rgb + ((size_t)(y * H / h) * W + (size_t)(x * W / w)) * 3;
    for (c = 0; c < 3; c++) assert(abs(p[c] - q[c]) <= 8);
    assert(p[3] == 255);
  }
  SDL_FreeSurface(s);
}
static int fio(void *u) {
  int i, ow, oh;
  (void)u;
  for (i = 0; i < 6; i++) {
    confere(jpeg_rapido_carregar_mem(jpg, nJpg, 1280, &ow, &oh), W, H);
    confere(webp_carregar_larg_mem(webp, nWebp, 1280, &ow, &oh), 1280, 720);
  }
  return 0;
}

int main(void) {
  SDL_Thread *t[4];
  SDL_Surface *s;
  SDL_RWops *rw;
  int i, x, y, ow = 0, oh = 0;
  rgb = malloc(W * H * 3); jpg = malloc(4 << 20);
  for (y = 0; y < H; y++) for (x = 0; x < W; x++) {
    unsigned char *p = rgb + ((size_t)y * W + x) * 3;
    p[0] = (unsigned char)(x * 255 / W); p[1] = (unsigned char)(y * 255 / H); p[2] = 120;
  }
  s = SDL_CreateRGBSurfaceWithFormatFrom(rgb, W, H, 24, W * 3, SDL_PIXELFORMAT_RGB24);
  rw = SDL_RWFromMem(jpg, 4 << 20);
  assert(s && rw && !IMG_SaveJPG_RW(s, rw, 0, 92));
  nJpg = (size_t)SDL_RWtell(rw); SDL_RWclose(rw); SDL_FreeSurface(s);
  nWebp = WebPEncodeRGB(rgb, W, H, W * 3, 90, &webp);
  assert(nJpg > 1000 && nWebp > 1000);

  // JPEG: metade quando a metade ainda cobre o pedido; senao, inteiro.
  confere(jpeg_rapido_carregar_mem(jpg, nJpg, 960, &ow, &oh), 960, 540);
  assert(ow == W && oh == H);
  confere(jpeg_rapido_carregar_mem(jpg, nJpg, 1280, &ow, &oh), W, H);
  // WebP: ja no tamanho pedido.
  confere(webp_carregar_larg_mem(webp, nWebp, 1280, &ow, &oh), 1280, 720);
  assert(ow == W && oh == H);
  confere(webp_carregar_larg_mem(webp, nWebp, 4000, &ow, &oh), W, H);
  // Um nao responde pelo outro, e arquivo estragado e NULL ou imagem, nunca queda.
  assert(!jpeg_rapido_carregar_mem(webp, nWebp, 1280, &ow, &oh));
  assert(!webp_carregar_larg_mem(jpg, nJpg, 1280, &ow, &oh));
  assert(!webp_carregar_larg_mem(webp, nWebp / 2, 1280, &ow, &oh));
  for (i = 1; i < 40; i++) {
    size_t n = nJpg * (size_t)i / 40;
    unsigned char *c = malloc(nJpg);
    memcpy(c, jpg, nJpg); memset(c + n, 0xA5, nJpg - n < 300 ? nJpg - n : 300);
    if ((s = jpeg_rapido_carregar_mem(c, nJpg, 1280, &ow, &oh))) SDL_FreeSurface(s);
    if ((s = jpeg_rapido_carregar_mem(jpg, n, 1280, &ow, &oh))) SDL_FreeSurface(s);
    free(c);
  }
  for (i = 0; i < 4; i++) assert((t[i] = SDL_CreateThread(fio, "decode", NULL)));
  for (i = 0; i < 4; i++) SDL_WaitThread(t[i], NULL);
  puts("PASS: JPEG e WebP pelas bibliotecas do pacote");
  return 0;
}

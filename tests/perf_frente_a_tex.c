#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/sdlcompat.h"
#include "../src/gl_compat.h"

#include "../src/tex_cache.c"

static void preencherConstante(SDL_Surface *s, unsigned char r, unsigned char g,
                               unsigned char b, unsigned char a) {
  for (int y = 0; y < s->h; y++) {
    unsigned char *row = (unsigned char *)s->pixels + (size_t)y * (size_t)s->pitch;
    for (int x = 0; x < s->w; x++) {
      row[x * 4 + 0] = r;
      row[x * 4 + 1] = g;
      row[x * 4 + 2] = b;
      row[x * 4 + 3] = a;
    }
  }
}

static void testarPiramide(int w, int h) {
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
  assert(s != NULL);
  preencherConstante(s, 40, 120, 200, 255);
  int niveis = tex_piramide_cpu(s);
  assert(niveis > 0);
  int ew = w, eh = h, count = 0;
  for (SDL_Surface *cur = (SDL_Surface *)s->userdata; cur; cur = (SDL_Surface *)cur->userdata) {
    ew = ew > 1 ? ew / 2 : 1;
    eh = eh > 1 ? eh / 2 : 1;
    assert(cur->w == ew && cur->h == eh);
    assert(cur->pitch == ew * 4);
    for (int y = 0; y < cur->h; y++) {
      const unsigned char *row = (const unsigned char *)cur->pixels + (size_t)y * (size_t)cur->pitch;
      for (int x = 0; x < cur->w; x++) {
        assert(row[x * 4 + 0] == 40);
        assert(row[x * 4 + 1] == 120);
        assert(row[x * 4 + 2] == 200);
        assert(row[x * 4 + 3] == 255);
      }
    }
    count++;
  }
  assert(count == niveis);
  assert(ew == 1 && eh == 1);
  tex_piramide_liberar(s);
}

static void testarPiramideMediaExata(void) {
  // 2x2 com valores (0, 100, 200, 100) -> media = 100
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 2, 2, 32, SDL_PIXELFORMAT_ABGR8888);
  assert(s != NULL);
  unsigned char *r0 = (unsigned char *)s->pixels;
  unsigned char *r1 = r0 + s->pitch;
  unsigned char p[4][4] = {
    {0, 40, 80, 255},
    {100, 60, 120, 255},
    {200, 80, 160, 255},
    {100, 100, 200, 255},
  };
  memcpy(r0 + 0, p[0], 4);
  memcpy(r0 + 4, p[1], 4);
  memcpy(r1 + 0, p[2], 4);
  memcpy(r1 + 4, p[3], 4);
  assert(tex_piramide_cpu(s) == 1);
  SDL_Surface *nv = (SDL_Surface *)s->userdata;
  assert(nv && nv->w == 1 && nv->h == 1);
  const unsigned char *o = (const unsigned char *)nv->pixels;
  assert(o[0] == 100 && o[1] == 70 && o[2] == 140 && o[3] == 255);
  tex_piramide_liberar(s);

  // Dimensao impar 3x3: ultima coluna/linha combina 3x3 pixels -> 1x1 com media exata
  SDL_Surface *odd = SDL_CreateRGBSurfaceWithFormat(0, 3, 3, 32, SDL_PIXELFORMAT_ABGR8888);
  assert(odd != NULL);
  for (int y = 0; y < 3; y++) {
    unsigned char *row = (unsigned char *)odd->pixels + (size_t)y * (size_t)odd->pitch;
    for (int x = 0; x < 3; x++) {
      unsigned char v = (unsigned char)((y * 3 + x) * 18); // 0,18,36,54,72,90,108,126,144 -> avg 72
      row[x * 4 + 0] = v;
      row[x * 4 + 1] = 255 - v;
      row[x * 4 + 2] = 10;
      row[x * 4 + 3] = 255;
    }
  }
  assert(tex_piramide_cpu(odd) == 1);
  nv = (SDL_Surface *)odd->userdata;
  assert(nv && nv->w == 1 && nv->h == 1);
  o = (const unsigned char *)nv->pixels;
  assert(o[0] == 72 && o[1] == 183 && o[2] == 10 && o[3] == 255);
  tex_piramide_liberar(odd);
}

static void testarTexHash(void) {
  memset(itens, 0, sizeof itens);
  nMax = 256;
  texIniciado = 1;
  texHashSujo = 1;
  for (int i = 0; i < 200; i++) {
    snprintf(itens[i].caminho, sizeof itens[i].caminho, "https://cdn.example/poster-%d.jpg", i);
    itens[i].hash = hashCaminho(itens[i].caminho);
    itens[i].estado = PRONTO;
    texHashInserir(i);
  }
  // Insere agora com tabela limpa via reconstrucao + remocao com backward shift
  texHashReconstruir();
  for (int i = 0; i < 200; i++) {
    char u[128];
    snprintf(u, sizeof u, "https://cdn.example/poster-%d.jpg", i);
    assert(acharIndice(u, hashCaminho(u)) == i);
  }
  // Remove metade e garante que o restante continua acessivel em O(1)
  for (int i = 0; i < 200; i += 2) {
    texHashRemover(i);
    itens[i].estado = VAZIO;
    itens[i].caminho[0] = 0;
  }
  for (int i = 0; i < 200; i++) {
    char u[128];
    snprintf(u, sizeof u, "https://cdn.example/poster-%d.jpg", i);
    int idx = acharIndice(u, hashCaminho(u));
    if (i % 2 == 0) assert(idx == -1);
    else assert(idx == i);
  }
  // Reinsere nos slots vagos
  for (int i = 0; i < 200; i += 2) {
    snprintf(itens[i].caminho, sizeof itens[i].caminho, "https://cdn.example/novo-%d.jpg", i);
    itens[i].hash = hashCaminho(itens[i].caminho);
    itens[i].estado = PRONTO;
    texHashInserir(i);
  }
  for (int i = 0; i < 200; i += 2) {
    char u[128];
    snprintf(u, sizeof u, "https://cdn.example/novo-%d.jpg", i);
    assert(acharIndice(u, hashCaminho(u)) == i);
  }
  texIniciado = 0;
}

int main(void) {
  testarPiramide(64, 64);
  testarPiramide(19, 13);
  testarPiramide(1, 9);
  testarPiramide(7, 1);
  testarPiramideMediaExata();
  printf("ok  tex_piramide_cpu fast-path (par, impar, 1xN, Nx1, media exata)\n");
  testarTexHash();
  printf("ok  tex_cache hash aberta (insercao, busca O(1), backward-shift delete)\n");
  return 0;
}

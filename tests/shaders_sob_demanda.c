// SHADERS NO PRIMEIRO USO (gfx.c, progDe). gfx_iniciar monta um so, entao nao recusa
// mais na hora um shader que nao compila. Este teste repoe a garantia, num GL de
// verdade: monta todos, um por vez, e exige que nenhum falhe. Entre um e outro desenha a
// mesma cena e exige a mesma imagem: montar um programa no meio do uso nao pode deixar
// outro programa, outra unidade de textura ou um uniform zerado para o desenho seguinte.
// E uma GPU que recusa um shader perde so o enfeite: a arte que subia nao vai junto.
//   bash tests/shaders_sob_demanda.sh
#ifndef _GNU_SOURCE
#define _GNU_SOURCE   // RTLD_NEXT
#endif
#include "gfx.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 1280, H = 720 };
static unsigned char antes[W * H * 4], agora[W * H * 4];
static GLuint xadrez;

// No lugar da do driver: com `recusar`, todo link "falha" e ainda deixa um erro de GL.
static int recusar, recusas;
void glGetProgramiv(GLuint p, GLenum nome, GLint *v) {
  static void (*real)(GLuint, GLenum, GLint *);
  if (!real) *(void **)&real = dlsym(RTLD_NEXT, "glGetProgramiv");
  real(p, nome, v);
  if (recusar && nome == GL_LINK_STATUS) { *v = 0; recusas++; glEnable(0xDEAD); }
}

static void cena(unsigned char *px) {
  gfx_novo_quadro();
  gfx_sem_recorte();
  glClearColor(0.05f, 0.06f, 0.08f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_sombra_vazada((GfxRect){ 80, 80, 620, 420 }, 0.8f, 0.0f, 0.06f, 0, 0, 0, 0.6f, (GfxRect){ 140, 140, 500, 300 });
  gfx_rect((GfxRect){ 140, 140, 500, 300 }, xadrez, GFX_CARD, 1.0f, 0, 0, 0.05f, 1, 1, 1, 1);
  gfx_rect((GfxRect){ 760, 140, 400, 300 }, xadrez, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, 0.8f);
  gfx_cor_painel((GfxRect){ 760, 520, 900, 420 }, 0.08f, 0.12f, 0.16f, 0.24f, 1.0f);
  gfx_anel((GfxRect){ 132, 132, 516, 316 }, 0.05f, 4.0f, 0.3f, 0.6f, 1.0f, 1.0f);
  gfx_luz_canto((GfxRect){ 760, 520, 900, 420 }, 0.08f, 60, 40, 300, 0.4f, 0.7f, 1.0f, 0.5f);
  gfx_rect((GfxRect){ 140, 560, 400, 300 }, xadrez, GFX_AVATAR, 0, 0, 0, 0.5f, 1, 1, 1, 1);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
  assert(glGetError() == GL_NO_ERROR);
}

int main(void) {
  SDL_Window *w;
  unsigned char tex[16 * 16 * 4];
  int i, n = 0, cheios = 0;
  assert(!SDL_Init(SDL_INIT_VIDEO));
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  w = SDL_CreateWindow("shaders", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w));
  printf("GL: %s | %s\n", (const char *)glGetString(GL_VERSION), (const char *)glGetString(GL_RENDERER));
  gfx_tamanho_alvo(W, H);
  // Antes de gfx_iniciar nao ha o que montar: nem erro de GL, nem laco sem fim.
  gfx_tex_aquecer(1);
  assert(glGetError() == GL_NO_ERROR && !gfx_aquecer_shaders() && !gfx_shaders_falhos());
  assert(gfx_iniciar());

  for (i = 0; i < 16 * 16; i++) {
    int claro = (i % 16 / 4 + i / 16 / 4) & 1;
    tex[i * 4] = claro ? 230 : 40; tex[i * 4 + 1] = claro ? 120 : 60; tex[i * 4 + 2] = 90; tex[i * 4 + 3] = 255;
  }
  glGenTextures(1, &xadrez);
  glBindTexture(GL_TEXTURE_2D, xadrez);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 16, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);

  cena(antes);   // cada modo monta o seu programa no meio deste quadro
  for (i = 0; i < W * H; i++) cheios += antes[i * 4] > 30;
  assert(cheios > W * H / 10);   // desenhou mesmo
  assert(gfx_shaders_falhos() == 0);
  while (gfx_aquecer_shaders()) {
    assert(++n < GFX_NMODOS);
    cena(agora);
    assert(!memcmp(antes, agora, sizeof antes));
  }
  printf("%d adiantados, %d recusados\n", n, gfx_shaders_falhos());
  assert(n > 30 && gfx_shaders_falhos() == 0 && !gfx_aquecer_shaders());
  gfx_encerrar();
  // Contexto perdido e refeito: nenhum nome de programa do anterior pode sobrar.
  assert(gfx_iniciar());
  cena(agora);
  assert(!memcmp(antes, agora, sizeof antes));
  // gfx_tex_aquecer roda no meio de um envio, e tex_cache descarta a arte se sobrar um
  // erro de GL. O shader recusado nao deixa nenhum, e nao e tentado de novo.
  gfx_encerrar();
  assert(gfx_iniciar());
  recusar = 1;
  gfx_tex_aquecer(xadrez);
  assert(recusas == 1 && gfx_shaders_falhos() == 1 && glGetError() == GL_NO_ERROR);
  gfx_tex_aquecer(xadrez);
  assert(recusas == 1);
  recusar = 0;
  cena(agora);
  assert(!memcmp(antes, agora, sizeof antes));
  puts("PASS: shaders no primeiro uso");
  return 0;
}

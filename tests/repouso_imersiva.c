// A LUZ DA IMERSIVA NAO SEGURA O APP ACORDADO (gfx.c, ambAssar; repouso.h). Ela respira 12
// vezes por segundo com a tela parada. Contada no numero do quadro, o app nunca descansava
// nesse tema: 50 quadros por segundo sem fim (S95D). Num GL de verdade, e na ordem do laco
// de main.c: so o relogio anda = o mesmo numero, mesmo com a luz andando na tela; cor,
// forca ou fundo novos = outro numero, para a troca sair em ritmo cheio.
//   bash tests/repouso_imersiva.sh
#include "gfx.h"
#include "corviva.h"
#include "layout.h"
#include "semconta.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#if !NV_REPOUSO
#error "este teste e da build com repouso: -DNV_SEM_CONTA"
#endif

enum { W = 1280, H = 720 };
static unsigned char antes[W * H * 4], agora[W * H * 4];
static GLuint arte;

static unsigned quadro(float tempo, unsigned char *px) {
  nv_tempo_viva = tempo;
  gfx_novo_quadro();
  gfx_sem_recorte();
  gfx_ambiente_preparar();
  gfx_clear_color(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);
  gfx_rect((GfxRect){ 140, 140, 500, 300 }, arte, GFX_CARD, 1.0f, 0, 0, 0.05f, 1, 1, 1, 1);
  gfx_ambiente_descarregar();
  if (px) glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
  assert(glGetError() == GL_NO_ERROR);
  return gfx_digital_colher();
}

int main(void) {
  static const float CORES[4][3] = { { .5f, .1f, .1f }, { .1f, .4f, .2f }, { .1f, .2f, .6f }, { .4f, .3f, .1f } };
  static const unsigned char AZUL[4] = { 40, 90, 200, 255 };
  SDL_Window *w;
  unsigned parada;
  int i, assados = 0;
  assert(!SDL_Init(SDL_INIT_VIDEO));
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  w = SDL_CreateWindow("imersiva", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w));
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  glGenTextures(1, &arte);
  glBindTexture(GL_TEXTURE_2D, arte);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, AZUL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  gfx_tex_esquecer(0);
  memcpy(nv_ambiente_viva, CORES, sizeof CORES);
  nv_ambiente_forca = 1.0f;

  for (i = 0; i < 6; i++) quadro(1.0f + (float)i / 12.0f, NULL);   // monta os programas
  parada = quadro(10.01f, antes);
  assert(quadro(10.03f, agora) == parada && !memcmp(antes, agora, sizeof antes));   // mesmo passo

  // Dois segundos de relogio, passando pelas quatro texturas do rodizio.
  for (i = 1; i <= 24; i++) {
    assert(quadro(10.01f + (float)i / 12.0f, agora) == parada);
    assados += gfx_n_assados;
  }
  assert(assados == 24 && memcmp(antes, agora, sizeof antes));   // e a luz andou na tela

  // Uma cor, a forca e o fundo: cada troca da outro numero no quadro em que acontece.
  nv_ambiente_viva[2][1] += 0.1f;
  assert(quadro(12.1f, NULL) != parada && quadro(12.2f, NULL) == parada);
  nv_ambiente_forca = 0.9f;
  assert(quadro(12.3f, NULL) != parada);
  nv_ambiente_forca = 1.0f;
  quadro(12.4f, NULL);
  nv_cor_fundo_viva[0] += 0.05f;
  assert(quadro(12.5f, NULL) != parada);
  puts("PASS: a luz imersiva anda sem acordar o app");
  return 0;
}

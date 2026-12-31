// Testes focados da Frente B (otimizacoes GPU/GLES2, Shaders, Texto e UI):
//  1) Cache de texto sem RGB miss em animacao de cor + paridade visual RGB/peso/tom
//  2) txt_largura_enfase / quebra de legenda sem rasterizacao de prefixos
//  3) Pool de bordaMini sem recriacao de FBO em legendas de 2 linhas
//  4) fundo.c despejoDevido desligado sem NUVIO_DUMP_FUNDO_DIR / NUVIO_DEBUG_FUNDO=1
//  5) txt_tracking e txt_bloco_dir com alpha <= 0 / x < 0 sem rasterizacao
//  6) GFX_VIDRO com VS density solve (ou fallback) sem erro GL e com pixels validos
#include "gfx.h"
#include "fundo.h"
#include "text.h"
#include "ajustes.h"
#include "layout.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int contarFbos(void) {
  int n = 0;
  for (GLuint id = 1; id < 256; id++) if (glIsFramebuffer(id)) n++;
  return n;
}

static void lerPixel(int x, int yTop, int h, unsigned char out[4]) {
  glFinish();
  glReadPixels(x, h - 1 - yTop, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, out);
}

static int maxCanalArea(int x0, int y0Top, int w, int h, int fbH, int canal) {
  unsigned char *px = malloc((size_t)w * (size_t)h * 4);
  int mx = 0;
  assert(px);
  glFinish();
  glReadPixels(x0, fbH - y0Top - h, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int i = 0; i < w * h; i++) {
    int v = px[i * 4 + canal];
    if (v > mx) mx = v;
  }
  free(px);
  return mx;
}

int main(void) {
  const int W = 1920, H = 1080;
  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *win = SDL_CreateWindow("perf-frente-b", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win);
  SDL_GLContext ctx = SDL_GL_CreateContext(win);
  assert(ctx);
  glViewport(0, 0, W, H);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1.0f));

  // --- (1) Cache de texto sem RGB miss em animacao de cor ---
  {
    const char *s = "Animacao de cor em foco";
    txt_novo_quadro();
    int r0 = txt_rasterizadas;
    TxtLinha lRef = txt_linha(TXT_ROW_TITULO, s, 168, 173, 181, 255);
    assert(lRef.tex != 0 && lRef.w > 20);
    int r1 = txt_rasterizadas;
    assert(r1 - r0 == 1);
    for (int step = 0; step < 30; step++) {
      int cr = 168 + step * 2, cg = 173 + step * 2, cb = 181 + step * 2;
      TxtLinha l = txt_linha(TXT_ROW_TITULO, s, cr, cg, cb, 255);
      assert(l.tex == lRef.tex);
      assert(l.r == (unsigned char)cr && l.g == (unsigned char)cg && l.b == (unsigned char)cb);
    }
    assert(txt_rasterizadas == r1);

    // Conferir renderizacao real de cores distintas compartilhando a mesma textura!
    gfx_novo_quadro();
    gfx_clear_color(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    TxtLinha lVerm = txt_linha(TXT_TITULO1, "MMMM", 255, 20, 20, 255);
    TxtLinha lAzul = txt_linha(TXT_TITULO1, "MMMM", 20, 20, 255, 255);
    assert(lVerm.tex == lAzul.tex);
    txt_desenhar(lVerm, 100, 100);
    txt_desenhar_peso(lAzul, 100, 260, 1.0f, 1.0f);
    int vR = maxCanalArea(100, 100, lVerm.w + 4, lVerm.h + 4, H, 0);
    int vB = maxCanalArea(100, 100, lVerm.w + 4, lVerm.h + 4, H, 2);
    int aR = maxCanalArea(100, 260, lAzul.w + 8, lAzul.h + 4, H, 0);
    int aB = maxCanalArea(100, 260, lAzul.w + 8, lAzul.h + 4, H, 2);
    printf("cor texto: vermelho=(R=%d,B=%d) azul-peso=(R=%d,B=%d) rast=%d\n",
           vR, vB, aR, aB, txt_rasterizadas - r0);
    assert(vR > 200 && vB < 40);
    assert(aB > 200 && aR < 40);
    assert(glGetError() == GL_NO_ERROR);
  }

  // --- (2) txt_largura_enfase / quebra de legenda sem rasterizacao de prefixos ---
  {
    const char *fala = "Esta e uma fala longa de legenda externa que precisa ser quebrada "
                       "em varias linhas sem rasterizar cada prefixo intermediario no cache.";
    char copia[256], atual[256] = "", tent[256];
    char *pal, *sp;
    int linhas = 0;
    txt_novo_quadro();
    int r0 = txt_rasterizadas;
    snprintf(copia, sizeof copia, "%s", fala);
    for (pal = strtok_r(copia, " ", &sp); pal; pal = strtok_r(NULL, " ", &sp)) {
      snprintf(tent, sizeof tent, "%s%s%s", atual, atual[0] ? " " : "", pal);
      if (atual[0] && txt_largura_enfase(TXT_LEG_100, tent, TXT_FAMILIA_INTER, TXT_ENF_NEGRITO | TXT_ENF_ITALICO) > 520) {
        linhas++;
        snprintf(atual, sizeof atual, "%s", pal);
      } else {
        snprintf(atual, sizeof atual, "%s", tent);
      }
    }
    if (atual[0]) linhas++;
    printf("legenda quebra: %d linhas, %d rasterizadas durante medicao\n", linhas, txt_rasterizadas - r0);
    assert(linhas >= 3);
    assert(txt_rasterizadas == r0);
    int wMed = txt_largura_enfase(TXT_LEG_100, atual, TXT_FAMILIA_INTER, TXT_ENF_NEGRITO | TXT_ENF_ITALICO);
    TxtLinha lFim = txt_linha_corta_enfase(TXT_LEG_100, atual, 255, 255, 255, 255, 1e9f, TXT_FAMILIA_INTER, TXT_ENF_NEGRITO | TXT_ENF_ITALICO);
    assert(wMed == lFim.w);
  }

  // --- (3) Pool de bordaMini sem recriacao de FBO em legendas de 2 linhas ---
  {
    txt_novo_quadro();
    TxtLinha b1 = txt_linha(TXT_LEG_100, "Primeira linha curta", 0, 0, 0, 255);
    TxtLinha b2 = txt_linha(TXT_LEG_100, "Segunda linha bem mais larga que a primeira", 0, 0, 0, 255);
    assert(b1.w != b2.w);
    // Quadro 1: cria os slots no pool
    gfx_novo_quadro();
    gfx_clear_color(0.8f, 0.8f, 0.8f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    txt_desenhar_borda(b1, 200, 700, 1, 0.9f);
    txt_desenhar_borda(b2, 200, 760, 1, 0.9f);
    int fbosApos1 = contarFbos();
    // Verificar que realmente desenhou contorno escuro sobre fundo claro
    int minR = 255;
    unsigned char *px = malloc((size_t)(b1.w + 16) * (size_t)(b1.h + 16) * 4);
    assert(px);
    glFinish();
    glReadPixels(196, H - (700 + b1.h + 12), b1.w + 16, b1.h + 16, GL_RGBA, GL_UNSIGNED_BYTE, px);
    for (int i = 0; i < (b1.w + 16) * (b1.h + 16); i++) if (px[i * 4] < minR) minR = px[i * 4];
    free(px);
    assert(minR < 60);

    // 60 quadros seguidos com 2 linhas de larguras diferentes:
    // gfx_n_outros (switches de FBO) deve ser 0 porque o contorno esta cacheado!
    int outrosTot = 0;
    for (int f = 0; f < 60; f++) {
      gfx_novo_quadro();
      gfx_vidro_fosco_bloquear();
      txt_desenhar_borda(b1, 200, 700, 1, 0.9f);
      txt_desenhar_borda(b2, 200, 760, 1, 0.9f);
      outrosTot += gfx_n_outros;
      assert(contarFbos() == fbosApos1);
    }
    printf("bordaMini 2 linhas x 60 quadros: fbos=%d, fbo_switches=%d\n", fbosApos1, outrosTot);
    assert(outrosTot == 0);
  }

  // --- (4) fundo.c despejoDevido desligado sem env var ---
  {
    unsetenv("NUVIO_DUMP_FUNDO_DIR");
    unsetenv("NUVIO_DEBUG_FUNDO");
    unlink("/tmp/nuvio-fundo-frost.bmp");
    unlink("/tmp/nuvio-fundo-frost-assado.bmp");
    gfx_novo_quadro();
    gfx_clear_color(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    fundo_desenhar_modo(FUNDO_FROST, (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, NULL, 1.0f);
    gfx_ambiente_descarregar();
    struct stat st;
    assert(stat("/tmp/nuvio-fundo-frost.bmp", &st) != 0);
    assert(stat("/tmp/nuvio-fundo-frost-assado.bmp", &st) != 0);

    // Agora habilitando NUVIO_DUMP_FUNDO_DIR em diretorio temporario: deve gravar!
    char dir[] = "/tmp/nuvio-fundo-env-XXXXXX", bmp[512], bmp2[512];
    assert(mkdtemp(dir));
    setenv("NUVIO_DUMP_FUNDO_DIR", dir, 1);
    gfx_novo_quadro();
    fundo_desenhar_modo(FUNDO_FROST, (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, NULL, 1.0f);
    gfx_ambiente_descarregar();
    snprintf(bmp, sizeof bmp, "%s/nuvio-fundo-frost.bmp", dir);
    snprintf(bmp2, sizeof bmp2, "%s/nuvio-fundo-frost-assado.bmp", dir);
    assert(stat(bmp, &st) == 0 && st.st_size == 54 + 960 * 540 * 4);
    assert(stat(bmp2, &st) == 0 && st.st_size == 54 + 320 * 180 * 4);
    unlink(bmp); unlink(bmp2); rmdir(dir);
    unsetenv("NUVIO_DUMP_FUNDO_DIR");
    printf("despejoDevido: desligado sem env var e ativo com NUVIO_DUMP_FUNDO_DIR ok\n");
  }

  // --- (5) txt_tracking e txt_bloco_dir sem rasterizacao quando alpha <= 0 / x < 0 ---
  {
    txt_novo_quadro();
    int r0 = txt_rasterizadas;
    float wt = txt_tracking(TXT_MINI, "MEDIDA SEM RASTERIZAR", 255, 255, 255, -1.0f, 0.0f, 0.0f, 2.1f);
    float hb = txt_bloco_dir(TXT_CAPTION, "Bloco alinhado a direita medido sem rasterizar nada",
                             255, 255, 255, 1000.0f, 0.0f, 240.0f, 30.0f, 0.0f, 4);
    printf("medidas sem raster: tracking=%.1f bloco_dir=%.1f rast=%d\n", wt, hb, txt_rasterizadas - r0);
    assert(wt > 50.0f && hb >= 60.0f);
    assert(txt_rasterizadas == r0);
  }

  // --- (6) GFX_VIDRO com VS density solve sem erro GL ---
  {
    unsigned char pxAntes[4], pxDepois[4];
    for (int f = 0; f < 4; f++) gfx_novo_quadro();
    gfx_clear_color(0.75f, 0.70f, 0.65f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    lerPixel(400, 300, H, pxAntes);
    gfx_vidro((GfxRect){ 100, 100, 600, 400 }, 0.1f, GFX_VIDRO_BARRA, 0.0f, 0.0f, 1.0f);
    lerPixel(400, 300, H, pxDepois);
    printf("vidro VS need: antes=%d,%d,%d depois=%d,%d,%d\n",
           pxAntes[0], pxAntes[1], pxAntes[2], pxDepois[0], pxDepois[1], pxDepois[2]);
    assert(pxDepois[0] < pxAntes[0] - 40);
    assert(glGetError() == GL_NO_ERROR);
  }

  txt_encerrar();
  gfx_encerrar();
  SDL_GL_DeleteContext(ctx);
  SDL_DestroyWindow(win);
  SDL_Quit();
  puts("perf_frente_b: ok");
  return 0;
}

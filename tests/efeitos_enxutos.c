// EFEITOS ENXUTOS (NV_EFEITO_ENXUTO; gfx.c, VS_RAMPA), num GL de verdade: a mesma cena pelo
// programa de sempre e pelo enxuto, ponto a ponto. Duas vezes:
//   - com todo `mediump` trocado por `highp`: as duas CONTAS tem de dar a mesma imagem;
//   - como a GPU roda (16 bits, na TV e aqui): o enxuto nao pode se afastar da conta exata mais do
//     que o de sempre se afasta. (Cartaz e comparado com o de sempre, nao com a conta exata: a posicao
//     que o vertice de 16 bits arredonda e a mesma nos dois, para casar com o anel e a sombra.)
// Sem o ruido contra faixas (Ajustes > Suavizar degrades), que na troca de arte entrava duas vezes e
// agora entra uma; com ele ligado a diferenca so pode crescer do tamanho dele.
// O que o enxuto nao sabe fazer tem de ficar no de sempre. E o programa que volta do disco
// (efeitodisco.h) pinta exatamente o que o compilado pintou.
//   bash tests/efeitos_enxutos.sh
#ifndef _GNU_SOURCE
#define _GNU_SOURCE   // RTLD_NEXT
#endif
#include "gfx.h"
#include "ajustes.h"
#include "corviva.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { W = 1920, H = 1080, NARTES = 5 };
static unsigned char velho[W * H * 4], novo[W * H * 4], *ref[64];   // ref: a cena na conta exata
static const int TAM[NARTES][2] = { { 1280, 720 }, { 1000, 426 }, { 500, 750 }, { 600, 338 }, { 320, 320 } };
static GLuint arte[NARTES], luz, alvo;
static const unsigned long long ENXUTOS = 1ull << GFX_CHEIO_OPACO | 1ull << GFX_CHEIO_TROCA | 1ull << GFX_CARD_LISO;
static const GfxRect TELA = { 0, 0, W, H };

static int exata, compilados;   // exata: o driver recebe os shaders sem `mediump`
void glShaderSource(GLuint s, GLsizei n, const GLchar *const *t, const GLint *tam) {
  static void (*real)(GLuint, GLsizei, const GLchar *const *, const GLint *);
  char *c, *m;
  const GLchar *um;
  if (!real) *(void **)&real = dlsym(RTLD_NEXT, "glShaderSource");
  assert(n == 1 && !tam && (c = strdup(t[0])));
  while (exata && (m = strstr(c, "mediump")) != NULL) memcpy(m, "highp  ", 7);
  um = c; real(s, 1, &um, NULL); free(c);
}
void glCompileShader(GLuint s) {
  static void (*real)(GLuint);
  if (!real) *(void **)&real = dlsym(RTLD_NEXT, "glCompileShader");
  compilados++; real(s);
}

// Uma foto de mentira: rampas lentas, contornos duros e um pouco de textura fina.
static GLuint textura(int w, int h, int semente) {
  unsigned char *p = malloc((size_t)w * h * 4), *q = p;
  GLuint t;
  int x, y, c;
  assert(p);
  for (y = 0; y < h; y++) for (x = 0; x < w; x++, q += 4) {
    float u = (float)x / w, v = (float)y / h;
    for (c = 0; c < 3; c++) {
      float k = 0.5f + 0.35f * sinf(u * (5 + c + semente) + v * (3 + 2 * c)) + 0.10f * sinf(u * 90 + semente * c) * cosf(v * 70);
      if (((int)(u * 9 + semente) + (int)(v * 5)) % 4 == c) k *= 0.35f;
      q[c] = (unsigned char)(k < 0 ? 0 : k > 1 ? 255 : k * 255);
    }
    q[3] = 255;
  }
  glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, p);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  free(p);
  gfx_tex_esquecer(0);
  return t;
}

// --- as cenas
static struct { int comLuz, a, b, leves; float y, alfaA, alfaB, parx, desliza, foco, raio, giro, grupo, veu, cover; } C;
static void comecar(void) {
  gfx_novo_quadro(); gfx_sem_recorte();
  glBindFramebuffer(GL_FRAMEBUFFER, alvo); glViewport(0, 0, W, H);
  nv_ambiente_forca = C.comLuz ? 1.0f : 0.0f;
  gfx_definir_efeitos_leves(C.leves);
  gfx_clear_color(0.05f, 0.06f, 0.08f, 1.0f); glClear(GL_COLOR_BUFFER_BIT);
  if (C.comLuz) assert(gfx_luz_canal_adiar(luz, 0));
}
static float asp(int i) { return (float)TAM[i][0] / TAM[i][1]; }
static void parada(void) {
  GfxRect r = TELA;
  r.y = C.y;
  gfx_tex_aspect_atual = asp(C.a); gfx_desliza_atual = C.desliza;
  gfx_rect(r, arte[C.a], GFX_HERO_CHEIO, 0, C.parx, 0, 0, 1, 1, 1, 1);
  gfx_tex_aspect_atual = gfx_desliza_atual = 0.0f;
}
static void troca(void) {
  GfxRect r = TELA;
  r.y = C.y;
  assert(gfx_hero_camadas(r, GFX_HERO_CHEIO, arte[C.a], asp(C.a), C.alfaA, C.b < 0 ? 0 : arte[C.b], C.b < 0 ? 0 : asp(C.b), C.alfaB));
}
// Cartazes de varias formas, em posicao fracionaria, como numa fileira andando.
static void cartazes(void) {
  int i;
  gfx_opacidade_grupo = C.grupo > 0.0f ? C.grupo : 1.0f;
  if (C.giro != 0.0f) gfx_girar(C.giro, 900, 500);
  gfx_card_forcar_cover_atual = C.cover;
  for (i = 0; i < 18; i++) {
    GfxRect r = { -60.0f + (i % 6) * 331.37f, 40.0f + (i / 6) * 346.61f, 0, 0 };
    float pa = asp(C.a) * (i % 3 == 0 ? 1.0f : i % 3 == 1 ? 0.84f : 1.2f);   // dentro dos 25%: cover
    r.h = pa > 1.2f ? 170.3f : 300.7f; r.w = r.h * pa;
    gfx_tex_aspect_atual = asp(C.a);
    if (C.veu > 0.0f) gfx_veu_card_por(0.5f, C.veu);
    gfx_rect(r, arte[C.a], GFX_CARD, C.foco, 0, 0, C.raio * (i % 2 ? 1.0f : 1.7f), 1, 1, 1, i % 5 == 4 ? 0.55f : 1.0f);
    gfx_veu_card_limpar();
  }
  gfx_tex_aspect_atual = gfx_card_forcar_cover_atual = 0.0f; gfx_opacidade_grupo = 1.0f;
  gfx_sem_girar();
}
static GLint pintar(void (*cena)(void), unsigned long long desligados, unsigned char *px) {
  GLint p = 0;
  gfx_modos_desligados = desligados;
  comecar(); cena();
  glGetIntegerv(GL_CURRENT_PROGRAM, &p);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
  gfx_modos_desligados = 0;
  assert(glGetError() == GL_NO_ERROR);
  return p;
}
// Maior desvio num canal, e quantos canais por mil passam de 1.
static int desvio(const unsigned char *a, const unsigned char *b, double *mil) {
  long i, n = 0;
  int maior = 0;
  for (i = 0; i < (long)W * H * 4; i++) { int d = abs(a[i] - b[i]); if (d > maior) maior = d; n += d > 1; }
  *mil = n * 1000.0 / (W * H * 4.0);
  return maior;
}
static int vistas;
// `tol` = o maior desvio entre as duas contas exatas; `mil` = quantos por mil podem passar de 1.
static void comparar(const char *nome, void (*cena)(void), int enxuto, int tol, double mil) {
  GLint pv = pintar(cena, ENXUTOS, velho), pn = pintar(cena, 0, novo);
  double a, b;
  int i, claro = 0, d, e;
  assert(enxuto ? pv != pn : pv == pn);   // trocou (ou nao) de programa
  assert(vistas < 64);
  if (exata) {
    for (i = 0; i < W * H; i++) claro += velho[i * 4 + 1] > 60;
    assert(claro > W * H / 20);           // desenhou mesmo
    d = desvio(velho, novo, &a);
    printf("%-34s contas exatas: %s difere ate %d (%.3f por mil acima de 1)\n", nome, enxuto ? "enxuto" : "o de sempre", d, a);
    assert(d <= tol && a <= mil);
    assert((ref[vistas] = malloc(sizeof novo)) != NULL);
    memcpy(ref[vistas], velho, sizeof velho);
  } else if (cena == cartazes) {
    d = desvio(velho, novo, &a);
    printf("%-34s com 16 bits: difere do de sempre ate %d (%.2f por mil)\n", nome, d, a);
    assert(enxuto ? d <= 60 && a <= 20 : d == 0);   // meio texel, nos contornos da arte
  } else {
    d = desvio(ref[vistas], velho, &a); e = desvio(ref[vistas], novo, &b);
    printf("%-34s com 16 bits, da conta exata: o de sempre ate %d (%.2f por mil), agora ate %d (%.2f por mil)\n", nome, d, a, e, b);
    assert(enxuto ? e <= (d > 2 ? d : 2) && b <= a + mil : !memcmp(velho, novo, sizeof novo));
  }
  vistas++;
}
#define CENA(...) do { memset(&C, 0, sizeof C); C.b = -1; __VA_ARGS__; } while (0)

static unsigned long long retrato(void) {   // as tres familias, num numero
  unsigned long long h = 14695981039346656037ull;
  long i;
  int k;
  for (k = 0; k < 3; k++) {
    CENA(C.comLuz = 1, C.a = 0, C.b = 1, C.alfaA = 0.4f, C.alfaB = 1.0f, C.raio = 0.06f);
    pintar(k == 0 ? parada : k == 1 ? troca : cartazes, 0, novo);
    for (i = 0; i < (long)W * H * 4; i++) h = (h ^ novo[i]) * 1099511628211ull;
  }
  return h;
}

// Ajustes > Suavizar degrades: 0 automatico, 1 forte, 2 desligado.
static void ruido(int quer) {
  int op = ajustes_rapido_op("suavizarDegradesLocal"), i;
  assert(op >= 0);
  for (i = 0; i < 3 && ajustes_suavizar_degrades() != (quer == 2 ? 0.0f : quer == 1 ? 2.0f : 1.0f); i++) assert(ajustes_rapido_passo(op, 1));
  assert(i < 3);
}
static void cenas(void) {
  int i, l, n;
  for (l = 0; l < 2; l++) for (i = 0; i < 3; i++) {
    CENA(C.comLuz = l, C.a = i); comparar(l ? "arte parada com a luz" : "arte parada", parada, 1, 1, 0);
  }
  CENA(C.comLuz = 1, C.y = -312.4f); comparar("arte parada com a pagina rolada", parada, 1, 1, 0);
  for (l = 0; l < 2; l++) {
    static const float par[][2] = { { 1.0f, 0.3f }, { 0.35f, 1.0f }, { 0.5f, 0.5f }, { 0.08f, 0.92f } };
    for (i = 0; i < 4; i++) {
      CENA(C.comLuz = l, C.a = i % 2, C.b = 1 + i % 2, C.alfaA = par[i][0], C.alfaB = par[i][1]);
      comparar(l ? "troca de arte com a luz" : "troca de arte", troca, 1, 1, 0);
    }
  }
  CENA(C.comLuz = 1, C.a = 1, C.alfaA = 0.7f); comparar("arte entrando sozinha", troca, 1, 1, 0);
  CENA(C.comLuz = 1, C.a = 1, C.b = 0, C.alfaA = 0.7f, C.alfaB = 1, C.y = -200.5f); comparar("troca com a pagina rolada", troca, 1, 1, 0);
  // No ultimo quadro da troca a arte ja e a parada: sem degrau ao trocar de programa.
  CENA(C.comLuz = 1, C.a = 1, C.b = 0, C.alfaA = 1.0f, C.alfaB = 0.0f);
  pintar(troca, 0, velho); pintar(parada, 0, novo);
  for (n = 0, i = 0; i < W * H * 4; i++) n += abs(velho[i] - novo[i]) > 1;
  assert(n == 0);
  for (i = 0; i < NARTES; i++) {
    CENA(C.a = i, C.raio = 0.05f); comparar("cartazes", cartazes, 1, 2, 1);
  }
  CENA(C.a = 2, C.raio = 0.16f, C.grupo = 0.6f); comparar("cartazes entrando (alfa)", cartazes, 1, 2, 1);
  CENA(C.a = 2, C.raio = 0.05f, C.giro = 0.05f); comparar("cartazes girados", cartazes, 1, 2, 1);
  CENA(C.a = 4, C.raio = 0.01f); comparar("cartazes de canto pequeno", cartazes, 1, 2, 1);
  CENA(C.a = 2, C.raio = 0.05f, C.cover = 1.0f); comparar("cartazes que preenchem a moldura", cartazes, 1, 2, 1);

  // O que o enxuto nao faz segue no programa de sempre, sem um ponto de diferenca.
  CENA(C.a = 2, C.raio = 0.05f, C.foco = 1.0f); comparar("cartaz em foco", cartazes, 0, 0, 0);
  CENA(C.a = 2, C.raio = 0.05f, C.veu = 0.8f); comparar("cartaz com veu", cartazes, 0, 0, 0);
  CENA(C.a = 2); comparar("cartaz de canto vivo", cartazes, 0, 0, 0);
  CENA(C.a = 0, C.desliza = 0.2f); comparar("arte deslizando", parada, 0, 0, 0);
  CENA(C.a = 0, C.leves = 1); comparar("efeitos leves", parada, 0, 0, 0);
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  char arq[700];
  SDL_Window *w;
  GLuint tex;
  GLint formatos = 0;
  int i, l, n;
  unsigned long long quer;
  setvbuf(stdout, NULL, _IOLBF, 0);
  assert(dir && !SDL_Init(SDL_INIT_VIDEO));
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  w = SDL_CreateWindow("enxutos", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w));
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glGenFramebuffers(1, &alvo); glBindFramebuffer(GL_FRAMEBUFFER, alvo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  gfx_tamanho_alvo(W, H);
  snprintf(arq, sizeof arq, "%s/efeitos.bin", dir);
  ajustes_dir(dir);
  ajustes_iniciar();
  assert(gfx_iniciar());
  for (i = 0; i < NARTES; i++) arte[i] = textura(TAM[i][0], TAM[i][1], i + 1);
  luz = textura(320, 180, 7);

  ruido(2);
  for (exata = 1; exata >= 0; exata--) {
    gfx_encerrar();
    assert(gfx_iniciar());
    vistas = 0;
    cenas();
  }
  exata = 1;
  ruido(0);
  gfx_encerrar();
  assert(gfx_iniciar());
  CENA(C.comLuz = 1, C.a = 1); comparar("arte parada, com ruido", parada, 1, 1, 0);
  CENA(C.comLuz = 1, C.b = 1, C.alfaA = 0.5f, C.alfaB = 1); comparar("troca de arte, com ruido", troca, 1, 3, 10);
  exata = 0;
  gfx_encerrar();
  gfx_efeitos_disco(arq, 1);
  assert(gfx_iniciar());

  // Do disco: a segunda abertura nao compila nenhum dos tres, e a imagem e a mesma.
  while (gfx_aquecer_shaders()) { }
  assert(gfx_shaders_falhos() == 0);
  glGetIntegerv(0x87FE, &formatos);   // GL_NUM_PROGRAM_BINARY_FORMATS
  while (glGetError() != GL_NO_ERROR) { }
  quer = retrato();
  for (i = 0; formatos > 0 && access(arq, R_OK) && i < 100; i++) usleep(50000);
  for (l = 0; l < 2; l++) {
    gfx_encerrar();
    compilados = 0;
    gfx_efeitos_disco(arq, l == 0);
    assert(gfx_iniciar());
    assert(retrato() == quer);
    n = compilados;
    while (gfx_aquecer_shaders()) { }
    assert(retrato() == quer && gfx_shaders_falhos() == 0);
    printf("%s: %d compilados ate a primeira tela, %d ao todo\n", l ? "sem confiar no arquivo" : "do disco", n, compilados);
    if (formatos > 0) assert(l ? compilados > 50 : compilados == 1);   // 1 = o shader de vertice comum
  }
  printf("PASS: efeitos enxutos (%d cenas%s)\n", vistas, formatos > 0 ? " e a volta do disco" : "; este GL nao devolve programa pronto");
  return 0;
}

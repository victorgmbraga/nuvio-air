// Regressao:
//  1) mkvass: contador incremental f->nEventos acompanha anexarEvento, despejar,
//     restaurarParcial e anexarTexto exatamente igual a contarEventosCorpo().
//  2) mkvass: relJaColhido() usa indice binario (cluster, rel) mesmo quando
//     f->pontos esta ordenado por tempo (e nao por cluster), refletindo mudancas
//     em colhido apos despejo.
//  3) legenda: legenda_atualizar_corpo_se() adia legenda_extrair() quando
//     assrender_ativo() == 1 e extrai sob demanda se legenda_cues() for chamado.
//   bash tests/mkvass_perf_indice.sh
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pgs.h"
#include "mkv.h"

// Stubs minimos exigidos por mkvass.c e legenda.c
static int fakeAssAtivo = 0;
static int assAtualizarChamadas = 0;
int assrender_ativo(void) { return fakeAssAtivo; }
int assrender_carregar(const char *c, size_t n, unsigned g) { (void)c; (void)n; (void)g; return 1; }
int assrender_carregar_texto(const char *c, size_t n, unsigned g) { (void)c; (void)n; (void)g; return 1; }
int assrender_atualizar(const char *c, size_t n, unsigned g) { (void)c; (void)n; (void)g; assAtualizarChamadas++; return 1; }
void assrender_limpar(void) {}
void assrender_limpar_fontes(void) {}
void assrender_geracao(unsigned g) { (void)g; }
int assrender_adicionar_fonte(const char *n, const void *d, size_t t) { (void)n; (void)d; (void)t; return 1; }
const char *assrender_diagnostico(void) { return "stub"; }
void imgsub_por(unsigned g, double i, double f, PgsQuadro *q) { (void)g; (void)i; (void)f; (void)q; }
void imgsub_limpar(void) {}
const char *i18n(const char *s) { return s; }
const char *dados_dir(void) { return "/tmp"; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 0; }
char *dados_ler(const char *n) { (void)n; return NULL; }
char *rede_baixar(const char *u, int s) { (void)u; (void)s; return NULL; }
char *rede_baixar_bin(const char *u, int s, long *n) { (void)u; (void)s; if (n) *n = 0; return NULL; }
char *rede_baixar_trecho_st(const char *u, int s, long long a, long long b, long *n, int *st, int *err, char *fin, unsigned fn) {
  (void)u; (void)s; (void)a; (void)b; if (n) *n = 0; if (st) *st = 0; if (err) *err = 0; if (fin && fn) fin[0] = 0; return NULL;
}
char *rede_baixar_trecho_cab(const char *u, int s, const char *c, long long a, long long b, long *n, int *st, int *err, char *fin, unsigned fn) {
  (void)u; (void)s; (void)c; (void)a; (void)b; if (n) *n = 0; if (st) *st = 0; if (err) *err = 0; if (fin && fn) fin[0] = 0; return NULL;
}
long rede_corte_host(const char *u) { (void)u; return 0; }
int rede_resto_recusado(void) { return 0; }
const char *video_url_atual(void) { return ""; }
int mkv_sondar_buf(const unsigned char *b, long n, MkvFaixa *f, int max) { (void)b; (void)n; (void)f; (void)max; return 0; }

#include "../src/mkvass.c"

static void testarContadorEDespejo(void) {
  Fio *f = calloc(1, sizeof *f);
  assert(f);
  f->escala = 1000000UL; // 1 ms
  const char *hdr = "[Script Info]\nScriptType: v4.00+\n";
  assert(montarCabecalho(f, (const unsigned char *)hdr, (long)strlen(hdr)));
  assert(f->nEventos == 0 && contarEventosCorpo(f) == 0);

  // Anexa 200 eventos ASS
  f->nPontos = 200;
  f->pontos = calloc((size_t)f->nPontos, sizeof *f->pontos);
  assert(f->pontos);
  for (int i = 0; i < 200; i++) {
    char blk[128];
    double t = (double)i * 5.0; // 0s..995s
    snprintf(blk, sizeof blk, "%d,0,Default,,0,0,0,,Fala %d", i, i);
    assert(anexarEvento(f, (const unsigned char *)blk, (long)strlen(blk), t, t + 2.0));
    f->pontos[i].tempo = (unsigned long)(t * 1000.0);
    f->pontos[i].cluster = (Off)(10000 + i * 4096);
    f->pontos[i].rel = 128;
    f->pontos[i].colhido = 1;
    f->nColhidos++;
  }
  assert(f->nEventos == 200);
  assert(f->nEventos == contarEventosCorpo(f));

  // Despeja eventos longe do playhead = 500s
  despejar(f, 500.0);
  assert(f->nEventos < 200 && f->nEventos > 0);
  assert(f->nEventos == contarEventosCorpo(f));

  // Restaura de um sidecar parcial sintetico
  char bits[201];
  memset(bits, '0', 200); bits[200] = 0;
  bits[0] = '1'; bits[1] = '1';
  char sc[1024];
  snprintf(sc, sizeof sc, "%s%s\n%s%s"
           "Dialogue: 0,0:00:01.00,0:00:02.00,Default,,0,0,0,,Um\n"
           "Dialogue: 0,0:00:03.00,0:00:04.00,Default,,0,0,0,,Dois\n",
           MARCA_PARCIAL, bits, hdr, CORPO_EVENTOS);
  assert(restaurarParcial(f, sc));
  assert(f->nEventos == 2 && contarEventosCorpo(f) == 2);

  free(f->relIdx); free(f->pontos); free(f->corpo); free(f);

  // Texto simples (SRT/UTF8)
  f = calloc(1, sizeof *f);
  assert(f);
  f->texto = 1;
  assert(anexarEvento(f, (const unsigned char *)"Ola mundo", 9, 1.0, 3.0));
  assert(anexarEvento(f, (const unsigned char *)"Segunda fala", 12, 4.0, 6.0));
  assert(f->nEventos == 2 && contarEventosCorpo(f) == 2);
  free(f->corpo); free(f);
}

static void testarRelJaColhido(void) {
  Fio *f = calloc(1, sizeof *f);
  assert(f);
  f->nPontos = 4096;
  f->pontos = calloc((size_t)f->nPontos, sizeof *f->pontos);
  assert(f->pontos);
  // Propositalmente fora de ordem de cluster (ordenado por tempo, clusters invertidos/misturados)
  for (int i = 0; i < f->nPontos; i++) {
    f->pontos[i].tempo = (unsigned long)(i * 100);
    f->pontos[i].cluster = (Off)((f->nPontos - 1 - i) / 4) * 65536LL + 4096LL;
    f->pontos[i].rel = (long)((i % 4) * 256 + 32);
    f->pontos[i].colhido = (unsigned char)((i % 3 == 0) ? 1 : 0);
  }
  // Primeira consulta constroi f->relIdx e todas devem casar exatamente com o estado
  for (int i = 0; i < f->nPontos; i++) {
    int esperado = (f->pontos[i].colhido == 1);
    assert(relJaColhido(f, f->pontos[i].cluster, f->pontos[i].rel) == esperado);
  }
  assert(f->relIdx != NULL && f->relIdxN == f->nPontos);
  // Nao encontrado
  assert(relJaColhido(f, 999999999LL, 32) == 0);
  assert(relJaColhido(f, f->pontos[0].cluster, 9999) == 0);
  // Alteracao dinamica em colhido (como despejar()) deve refletir imediatamente
  f->pontos[0].colhido = 0;
  assert(relJaColhido(f, f->pontos[0].cluster, f->pontos[0].rel) == 0);
  f->pontos[1].colhido = 1;
  assert(relJaColhido(f, f->pontos[1].cluster, f->pontos[1].rel) == 1);

  free(f->relIdx); free(f->pontos); free(f);
}

static void testarLegendaLazyAss(void) {
  const char *doc1 =
    "[Script Info]\nScriptType: v4.00+\n[Events]\n"
    "Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n"
    "Dialogue: 0,0:00:01.00,0:00:03.00,Default,,0,0,0,,Inicial\n";
  const char *doc2 =
    "[Script Info]\nScriptType: v4.00+\n[Events]\n"
    "Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n"
    "Dialogue: 0,0:00:01.00,0:00:03.00,Default,,0,0,0,,Inicial\n"
    "Dialogue: 0,0:00:05.00,0:00:07.00,Default,,0,0,0,,Lote Novo\n";
  fakeAssAtivo = 1;
  assAtualizarChamadas = 0;
  unsigned g = legenda_definir_corpo_se(doc1, legenda_geracao());
  assert(g > 0);
  assert(legenda_atualizar_corpo_se(doc2, g) == 1);
  assert(assAtualizarChamadas == 1);

  // Mesmo com o parse adiado, um consumidor de legenda_cues() extrai sob demanda e ve a fala nova.
  LegendaCue cue;
  assert(legenda_cues(6.0, 0, &cue, 1) == 1);
  assert(!strcmp(cue.texto, "Lote Novo"));

  // Tambem cobre legenda_atualizar_corpo()
  legenda_atualizar_corpo(doc1);
  assert(assAtualizarChamadas == 2);
  assert(legenda_cues(6.0, 0, &cue, 1) == 0);
  assert(legenda_cues(2.0, 0, &cue, 1) == 1);
  assert(!strcmp(cue.texto, "Inicial"));

  legenda_desligar();
  fakeAssAtivo = 0;
}

int main(void) {
  testarContadorEDespejo();
  testarRelJaColhido();
  testarLegendaLazyAss();
  puts("mkvass_perf_indice: ok");
  return 0;
}

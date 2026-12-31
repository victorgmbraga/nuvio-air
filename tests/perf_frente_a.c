/* Regressao e desempenho da Frente A:
 *  1. js_cadeia / js_cadeia_em em O(|string|) (sem strlen no documento inteiro).
 *  2. contapend_estado com indice hash O(1), fallback serie/ep==0 e gravacao fora da trava.
 *  3. androidcache scan/trim com crescimento exponencial de realloc.
 *  4. catalogo: liberacao de blocos aposentados apos >= 2 cat_quadro() e indice hash.
 */
#include "js.h"
#include "contapend.h"
#include "androidcache.h"
#include "catalogo.h"
#include "progresso.h"
#include "dados.h"
#include "nvtmp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* ---- dubles minimos para contapend.c e catalogo.c ---- */
static char testDir[512];
static long long relogioFake = 1760000000000LL;
static long long agoraFake(void) { return relogioFake; }

const char *dados_dir(void) { return testDir; }
const char *dados_cliente_id(void) { return "test-client"; }
int dados_gravar(const char *nome, const char *texto) {
  char p[768];
  snprintf(p, sizeof p, "%s/%s", testDir, nome);
  FILE *f = fopen(p, "wb");
  if (!f) return 0;
  int ok = fputs(texto, f) >= 0;
  return fclose(f) == 0 && ok;
}
char *dados_ler(const char *nome) {
  char p[768];
  snprintf(p, sizeof p, "%s/%s", testDir, nome);
  FILE *f = fopen(p, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  rewind(f);
  if (n < 0) { fclose(f); return NULL; }
  char *b = malloc((size_t)n + 1);
  if (!b) { fclose(f); return NULL; }
  size_t l = fread(b, 1, (size_t)n, f);
  b[l] = 0;
  fclose(f);
  return b;
}
int dados_apagar(const char *nome) {
  char p[768];
  snprintf(p, sizeof p, "%s/%s", testDir, nome);
  return unlink(p) == 0;
}
int sessao_logada(void) { return 1; }
const char *sessao_usuario(void) { return "perf-user"; }
char *sessao_rpc(const char *fn, const char *corpo, int *st) {
  (void)fn; (void)corpo; if (st) *st = 0; return NULL;
}
int perfis_ativo(void) { return 1; }
int ajustes_idioma_ingles(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int ajustes_fonte_biblioteca(void) { return 0; }
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
const char *desc_genero_pt(const char *g) { return g; }
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }
int prog_gravar_local(const char *imdb, int t, int e, double p, double d, int tocou) {
  (void)imdb; (void)t; (void)e; (void)p; (void)d; (void)tocou; return 0;
}
int prog_tocou(const char *imdb) { (void)imdb; return 0; }
int vistoep_estado(const char *imdb, int t, int e) { (void)imdb; (void)t; (void)e; return -1; }
int vistoep_fonte(const char *imdb, int t, int e, int v, long long ms, VistoFonte *f) {
  (void)imdb; (void)t; (void)e; (void)v; (void)ms; (void)f; return 0;
}
char *contacache_ler(int tipo, int perfil, const char *u, long *quando) {
  (void)tipo; (void)perfil; (void)u; if (quando) *quando = 0; return NULL;
}

static double agoraMs(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

static void testar_js_cadeia(void) {
  /* Buffer de 4 MiB com string curta no inicio: js_cadeia nao pode chamar strlen(). */
  size_t tam = 4u * 1024u * 1024u;
  char *buf = malloc(tam);
  assert(buf);
  memset(buf, 'a', tam - 1);
  buf[tam - 1] = 0;
  memcpy(buf, "\"Not\\u00edcias \\\"OK\\\"\"", 22);
  char out[64];
  double t0 = agoraMs();
  for (int i = 0; i < 5000; i++) {
    int ok = js_cadeia(buf, out, sizeof out);
    assert(ok == 1);
  }
  double dt = agoraMs() - t0;
  assert(!strcmp(out, "Not\xc3\xad""cias \"OK\""));
  /* Com strlen(4MB) x 5000 = 20 GB levaria segundos; sem strlen leva < 50 ms. */
  assert(dt < 500.0);
  /* js_cadeia_em respeita limite estreito */
  assert(!js_cadeia_em(buf, buf + 10, out, sizeof out));
  assert(js_cadeia_em(buf, buf + 22, out, sizeof out));
  assert(!strcmp(out, "Not\xc3\xad""cias \"OK\""));
  /* String truncada sem aspa final retorna 0 */
  buf[0] = '"'; buf[1] = 'x'; buf[2] = 0;
  assert(!js_cadeia(buf, out, sizeof out));
  free(buf);
  printf("ok  js_cadeia O(|string|) + js_cadeia_em (5000x sobre 4 MiB em %.2f ms)\n", dt);
}

static void testar_contapend_hash(void) {
  contapend_relogio(agoraFake);
  contapend_sem_fio(1);
  contapend_esquecer();

  /* Insere 1200 entradas (series + episodios + filmes) */
  for (int i = 0; i < 300; i++) {
    char id[24];
    snprintf(id, sizeof id, "tt%07d", 1000 + i);
    relogioFake += 10;
    assert(contapend_titulo(id, "series", i % 2 == 0) == 1);
    VistoPar pares[3] = { {1, 1}, {1, 2}, {1, 3} };
    relogioFake += 10;
    assert(contapend_episodios(id, "series", pares, 3, i % 2 != 0) == 3);
  }
  /* Valida semantica exata: episodio especifico vence serie antiga, fallback ep==0 funciona */
  assert(contapend_estado("tt0001000", "series", 1, 1, 1000, -1) == 0);
  assert(contapend_estado("tt0001000", "series", 1, 9, 1000, -1) == 1); /* fallback ep==0 */
  assert(contapend_estado("tt0001001", "series", 1, 2, 1000, -1) == 1);
  assert(contapend_estado("tt0001001", "series", 2, 1, 1000, -1) == 0); /* fallback ep==0 */
  assert(contapend_estado("tt9999999", "movie", 0, 0, 1000, 1) == 1);   /* miss preserva remoto */

  double t0 = agoraMs();
  int soma = 0;
  for (int r = 0; r < 50000; r++) {
    char id[24];
    snprintf(id, sizeof id, "tt%07d", 1000 + (r % 600));
    soma += contapend_estado(id, "series", 1, (r % 4) + 1, 1000, 0);
  }
  double dt = agoraMs() - t0;
  assert(soma > 0);
  assert(dt < 1000.0);
  printf("ok  contapend_estado hash O(1) (50000 lookups em 1200 entradas: %.2f ms)\n", dt);
}

static void testar_androidcache_escala(void) {
  char cdir[700];
  snprintf(cdir, sizeof cdir, "%s/acache", testDir);
  assert(mkdir(cdir, 0700) == 0);
  setenv("NUVIO_CACHE", cdir, 1);
  for (int i = 0; i < 400; i++) {
    char p[800];
    snprintf(p, sizeof p, "%s/epg-%04d.xml", cdir, i);
    FILE *f = fopen(p, "wb");
    assert(f);
    char blk[256];
    memset(blk, 'A', sizeof blk);
    assert(fwrite(blk, 1, sizeof blk, f) == sizeof blk);
    assert(fclose(f) == 0);
  }
  assert(nv_android_cache_size() == 400ULL * 256ULL);
  nv_android_cache_trim(100ULL * 256ULL);
  assert(nv_android_cache_size() <= 100ULL * 256ULL);
  assert(nv_android_cache_clear());
  assert(nv_android_cache_size() == 0);
  printf("ok  androidcache realloc exponencial + trim sobre 400 arquivos\n");
}

static void testar_catalogo_hash_e_quiescencia(void) {
  const int N = 1500;
  CatItem *v = calloc((size_t)N, sizeof *v);
  CatFileira f = {0};
  assert(v);
  for (int i = 0; i < N; i++) {
    snprintf(v[i].imdb, sizeof v[i].imdb, "tt%07d", 20000 + i);
    snprintf(v[i].tipo, sizeof v[i].tipo, "%s", (i % 2) ? "series" : "movie");
    snprintf(v[i].titulo, sizeof v[i].titulo, "Item %d", i);
  }
  /* Duplicata com sufixo de episodio para testar hash de ID base + menor indice */
  snprintf(v[10].imdb, sizeof v[10].imdb, "tt0020500:2:4");
  snprintf(v[10].tipo, sizeof v[10].tipo, "series");
  snprintf(v[500].imdb, sizeof v[500].imdb, "tt0020500");
  snprintf(v[500].tipo, sizeof v[500].tipo, "series");

  snprintf(f.chave, sizeof f.chave, "popular");
  f.ini = 0; f.n = N;
  cat_definir_tudo(v, N, &f, 1);
  cat_quadro();
  cat_definir_tudo(v, N, &f, 1);
  /* Apos 1 cat_quadro, bloco ainda pode estar retido; apos 2 cat_quadro(), libera tudo */
  cat_quadro();
  cat_quadro();
  assert(cat_blocos_aposentados() == 0);

  assert(cat_indice_por_imdb("tt0020500") == 10);
  assert(cat_indice_por_imdb("tt0020500:2:4") == 10);
  assert(cat_indice_por_imdb("tt0021499") == 1499);
  assert(cat_indice_por_imdb_tipo("tt0020500", "series") == 10);
  assert(cat_indice_por_imdb_tipo("tt0020500", "movie") == -1);

  double t0 = agoraMs();
  for (int r = 0; r < 20000; r++) {
    char id[24];
    int idx = r % N;
    snprintf(id, sizeof id, "tt%07d", 20000 + idx);
    if (idx == 10) assert(cat_indice_por_imdb(id) == -1);
    else assert(cat_indice_por_imdb(id) >= 0);
  }
  double dt = agoraMs() - t0;
  assert(dt < 1000.0);

  /* cat_mesclar_listas no-op rapido e insercao nova */
  CatItem novo = {0};
  snprintf(novo.imdb, sizeof novo.imdb, "tt9900001");
  snprintf(novo.tipo, sizeof novo.tipo, "movie");
  novo.naLista = 1; novo.listaFontes = 1u;
  assert(cat_mesclar_listas(&novo, 1) == 1);
  assert(cat_mesclar_listas(&novo, 1) == 0);
  assert(cat_indice_por_imdb("tt9900001") == N);
  cat_quadro();
  cat_quadro();
  assert(cat_blocos_aposentados() == 0);
  free(v);
  printf("ok  catalogo hash O(1) (20000 lookups em %.2f ms) + aposentados==0 apos 2 quadros\n", dt);
}

int main(void) {
  nvt_set(testDir, sizeof testDir, "/perf-fa-XXXXXX");
  assert(mkdtemp(testDir));
  testar_js_cadeia();
  testar_contapend_hash();
  testar_androidcache_escala();
  testar_catalogo_hash_e_quiescencia();
  puts("perf_frente_a: tudo ok");
  return 0;
}

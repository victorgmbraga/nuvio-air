/* Regressao de cancelamento imediato de busca e pool de legendas em addons.c. */
#define rede_baixar_medido_controle fixture_download_med
#define rede_baixar_st fixture_download_st
#define rede_baixar fixture_download
#define main addonslista_fixture_main
#include "addonslista.c"
#undef main
#undef rede_baixar
#undef rede_baixar_st
#undef rede_baixar_medido_controle
char *rede_baixar(const char *url, int seconds);
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status);
char *rede_baixar_medido_controle(const char *url, int seconds, const char *const *headers,
                                  const RedeControle *controle, RedeMedida *medida);
#include "../src/addons.c"
#include <assert.h>
#include <stdatomic.h>
#include <time.h>

static atomic_int tt1Chamadas, tt1CanceladoEmVoo, tt2Chamadas;
static atomic_int legConsultados, legAtivosMax, legAtivosAgora;

static double agoraMs(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

char *rede_baixar(const char *url, int seconds) {
  (void)seconds;
  if (strstr(url, "/manifest.json"))
    return strdup("{\"resources\":[\"stream\",\"subtitles\"],\"types\":[\"movie\",\"series\"]}");
  return NULL;
}
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status) {
  (void)headers;
  char *b = rede_baixar(url, seconds);
  if (status) *status = b ? 200 : 0;
  return b;
}
void fontecache_encerrar(void) {}
char *rede_baixar_trecho_st(const char *url, int segundos, long long ini, long long fim,
                            long *tam, int *status, int *erro,
                            char *final, unsigned tamFinal) {
  (void)segundos; (void)ini; (void)fim;
  if (erro) *erro = 0;
  if (final && tamFinal) final[0] = 0;
  if (strstr(url, "/subtitles/")) {
    int cur = atomic_fetch_add(&legAtivosAgora, 1) + 1;
    int prev = atomic_load(&legAtivosMax);
    while (cur > prev && !atomic_compare_exchange_weak(&legAtivosMax, &prev, cur)) {}
    atomic_fetch_add(&legConsultados, 1);
    usleep(40000);
    atomic_fetch_sub(&legAtivosAgora, 1);
    const char *resp = "{\"subtitles\":[{\"lang\":\"por\",\"url\":\"https://x/pt.srt\"}]}";
    if (tam) *tam = (long)strlen(resp);
    if (status) *status = 200;
    return strdup(resp);
  }
  if (tam) *tam = 0;
  if (status) *status = 404;
  return NULL;
}
char *rede_baixar_medido_controle(const char *url, int seconds, const char *const *headers,
                                  const RedeControle *controle, RedeMedida *medida) {
  (void)seconds; (void)headers;
  if (medida) memset(medida, 0, sizeof *medida);
  if (strstr(url, "/stream/movie/tt1111111")) {
    atomic_fetch_add(&tt1Chamadas, 1);
    for (int i = 0; i < 400; i++) {
      if (controle && controle->cancelado && *controle->cancelado) {
        atomic_store(&tt1CanceladoEmVoo, 1);
        if (medida) medida->cancelado = 1;
        return NULL;
      }
      usleep(5000);
    }
    if (medida) medida->status = 200;
    return strdup("{\"streams\":[{\"url\":\"https://x/old.mp4\"}]}");
  }
  if (strstr(url, "/stream/movie/tt2222222")) {
    atomic_fetch_add(&tt2Chamadas, 1);
    if (medida) medida->status = 200;
    return strdup("{\"streams\":[{\"url\":\"https://x/new.mp4\"}]}");
  }
  if (strstr(url, "/subtitles/")) {
    int cur = atomic_fetch_add(&legAtivosAgora, 1) + 1;
    int prev = atomic_load(&legAtivosMax);
    while (cur > prev && !atomic_compare_exchange_weak(&legAtivosMax, &prev, cur)) {}
    atomic_fetch_add(&legConsultados, 1);
    usleep(40000);
    atomic_fetch_sub(&legAtivosAgora, 1);
    if (medida) medida->status = 200;
    return strdup("{\"subtitles\":[{\"lang\":\"por\",\"url\":\"https://x/pt.srt\"}]}");
  }
  return NULL;
}

int main(void) {
  AddonRemoto acc = { .nome = "Slow", .url = "https://slow.test/manifest.json", .ativo = 1 };
  assert(addons_definir_lista(&acc, 1));
  addons_manifesto_lido(0, "{\"id\":\"slow.test\",\"resources\":[\"stream\"],\"types\":[\"movie\"]}");

  /* 1. Cancelamento imediato em voo + sem segundaChance para tt1111111 */
  double t0 = agoraMs();
  addons_buscar("tt1111111", "movie");
  while (atomic_load(&tt1Chamadas) == 0) usleep(2000);
  addons_buscar("tt2222222", "movie");
  while (addons_estado() == ADD_BUSCANDO) usleep(5000);
  double dt = agoraMs() - t0;
  assert(atomic_load(&tt1CanceladoEmVoo) == 1);
  assert(atomic_load(&tt1Chamadas) == 1); /* sem segundaChance! */
  assert(atomic_load(&tt2Chamadas) == 1);
  assert(addons_estado() == ADD_PRONTO);
  assert(dt < 1000.0);
  printf("ok  cancelamento imediato em voo e sem segundaChance (%.1f ms)\n", dt);

  /* 2. Pool de legendas: filtra nao-elegiveis antes de criar pthreads e limita a <= 6 workers */
  memset(addon, 0, sizeof addon);
  nAddon = 24;
  for (int i = 0; i < 24; i++) {
    snprintf(addon[i].base, sizeof addon[i].base, "https://sub%d.test", i);
    snprintf(addon[i].nome, sizeof addon[i].nome, "Sub%d", i);
    if (i < 12) {
      addon[i].ativo = 1; addon[i].sondado = 1; addon[i].legenda = 1;
    } else if (i < 18) {
      addon[i].ativo = 1; addon[i].sondado = 0; addon[i].legenda = 1; /* nao sondado */
    } else {
      addon[i].ativo = 0; addon[i].sondado = 1; addon[i].legenda = 1; /* desligado */
    }
  }
  ling_conta_legenda("pt"); ling_conta_legenda2(""); ling_local_legenda("");
  snprintf(legId, sizeof legId, "tt3333333");
  snprintf(legTipo, sizeof legTipo, "movie");
  legParar = 0; fioLegVivo = 1;
  buscarLegendas(NULL);
  assert(atomic_load(&legConsultados) == 12);
  assert(atomic_load(&legAtivosMax) <= 6);
  printf("ok  buscarLegendas filtrou 12/24 elegiveis com max concurrency=%d (<= 6)\n",
         atomic_load(&legAtivosMax));

  addons_encerrar();
  puts("perf_frente_a_addons: tudo ok");
  return 0;
}

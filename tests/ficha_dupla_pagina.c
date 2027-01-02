// A PAGINA DO TITULO COM AS DUAS FICHAS (NV_FICHA_DUPLA, build sem conta): a lista
// de episodios aparece com a do Cinemeta, a final e a do catalogo do Nuvio, e o
// portugues que passa do prazo troca so o texto. O fio de verdade (desc_episodios)
// com rede falsa; prazos do teste: 1 s e 200 ms (tests/ficha_dupla_pagina.sh).
#include <pthread.h>
#include <stdatomic.h>
static pthread_t pedidosFio[32];
static int nPedidosFio;
static int guardarPedido(pthread_t t) { pedidosFio[nPedidosFio++] = t; return 0; }
#define pthread_detach guardarPedido
#define main detalhe_main
#define rede_baixar detalhe_rede_baixar
#define SDL_GetTicks detalhe_ticks
#include "detalheanime.c"   // descoberta.c inteiro e os dubles do detalhe
#undef SDL_GetTicks
#undef rede_baixar
#undef main
#undef pthread_detach
#include <dirent.h>
#include <time.h>

static int falhas;
#define OK(c, ...) do { int ok_ = (c); printf("%s ", ok_ ? "ok  " : "ERRO"); \
  printf(__VA_ARGS__); putchar('\n'); if (!ok_) falhas++; } while (0)
static long agoraMs(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000L + t.tv_nsec / 1000000L;
}
Uint32 SDL_GetTicks(void) { return (Uint32)agoraMs(); }

// --- as duas fichas ----------------------------------------------------------
// Cinemeta: T1 com 3 e T2 com 2 episodios. Nuvio: os mesmos, mais T2E3; o T2E2
// dele estreou um mes depois do outro (e outro episodio com o mesmo numero).
static char serieEn[4096], seriePt[4096];
static const char *filmeEn = "{\"meta\":{\"id\":\"tt0000300\",\"type\":\"movie\",\"name\":\"The Odyssey\",\"poster\":\"https://p.test/a.jpg\","
  "\"description\":\"After the Trojan War\",\"cast\":[\"Matt Damon\"]}}";
static const char *filmePt = "{\"meta\":{\"id\":\"tt0000300\",\"type\":\"movie\",\"name\":\"A Odisseia\",\"poster\":\"https://p.test/a.jpg\","
  "\"description\":\"Depois da guerra de Troia\",\"cast\":[\"Matt Damon\"]}}";
static void fichaDeSerie(char *b, size_t n, const char *nome, const char *sin, const char *ep, int pt) {
  static const int par[6][2] = { {1,1}, {1,2}, {1,3}, {2,1}, {2,2}, {2,3} };
  size_t k = (size_t)snprintf(b, n, "{\"meta\":{\"id\":\"tt0000205\",\"type\":\"series\",\"name\":\"%s\","
                              "\"poster\":\"https://p.test/a.jpg\",\"description\":\"%s\",\"videos\":[", nome, sin);
  for (int i = 0; i < (pt ? 6 : 5); i++)
    k += (size_t)snprintf(b + k, n - k, "%s{\"id\":\"tt0000205:%d:%d\",\"season\":%d,\"episode\":%d,"
      "\"name\":\"%s %d.%d\",\"overview\":\"Sinopse %s\",\"released\":\"2026-%02d-10T00:00:00.000Z\"}",
      i ? "," : "", par[i][0], par[i][1], par[i][0], par[i][1], ep, par[i][0], par[i][1], ep,
      i + 1 + (pt && i == 4));
  snprintf(b + k, n - k, "]}}");
}

static atomic_int msNuvio, nNuvio, nCine;
static atomic_int nuvioCaiu;
char *rede_baixar(const char *u, int t) {
  (void)t;
  int filme = strstr(u, "/meta/movie/") != NULL;
  if (strstr(u, "addon.test"))
    return strdup(filme ? filmeEn : "{\"meta\":{\"id\":\"tt0000205\",\"type\":\"series\",\"name\":\"Do addon\","
      "\"description\":\"Texto do addon\",\"videos\":["
      "{\"id\":\"tt0000205:1:1\",\"season\":1,\"episode\":1,\"name\":\"Addon 1.1\"},"
      "{\"id\":\"tt0000205:1:2\",\"season\":1,\"episode\":2,\"name\":\"Addon 1.2\"},"
      "{\"id\":\"tt0000205:1:3\",\"season\":1,\"episode\":3,\"name\":\"Addon 1.3\"},"
      "{\"id\":\"tt0000205:2:1\",\"season\":2,\"episode\":1,\"name\":\"Addon 2.1\"},"
      "{\"id\":\"tt0000205:2:2\",\"season\":2,\"episode\":2,\"name\":\"Addon 2.2\"}]}}");
  if (strstr(u, METAPROV_CINEMETA_URL)) { nCine++; usleep(5000); return strdup(filme ? filmeEn : serieEn); }
  nNuvio++;
  usleep((useconds_t)msNuvio * 1000);
  return nuvioCaiu ? NULL : strdup(filme ? filmePt : seriePt);
}

static void juntar(void) {
  for (int i = 0; i < nPedidosFio; i++) pthread_join(pedidosFio[i], NULL);
  nPedidosFio = 0;
}
#define ESPERAR(c, ms) do { long ate_ = agoraMs() + (ms); while (!(c) && agoraMs() < ate_) usleep(2000); } while (0)
static CatItem visto;
static const CatItem *item(int i) { return cat_copiar_item(i, &visto) ? &visto : NULL; }
static int nomeEh(int i, int k, const char *s) {
  const CatEp *e = k < cat_n_episodios(i) ? cat_episodio(i, k) : NULL;
  return e && !strcmp(e->nome, s);
}
// Titulo sem origem, como o do "Continuar assistindo" e o do catalogo do Cinemeta.
static void titulos(const char *sinopse) {
  CatItem v[3];
  memset(v, 0, sizeof v);
  strcpy(v[0].imdb, "tt0000205"); strcpy(v[0].tipo, "series"); strcpy(v[0].titulo, "Black Clover");
  strcpy(v[1].imdb, "tt0000300"); strcpy(v[1].tipo, "movie");  strcpy(v[1].titulo, "The Odyssey");
  strcpy(v[2].imdb, "tt0000206"); strcpy(v[2].tipo, "series"); strcpy(v[2].titulo, "Outra");
  for (int i = 0; i < 3; i++) snprintf(v[i].sinopse, sizeof v[i].sinopse, "%s", sinopse);
  cat_definir_tudo(v, 3, NULL, 0);
}
static void limpar(const char *sinopse, int ms) {
  DIR *d;
  juntar();
  limparCacheMeta();
  metaprov_zerar_pausa();
  if ((d = opendir(fakeDados))) {
    struct dirent *e;
    char c[800];
    while ((e = readdir(d))) {
      if (e->d_name[0] == '.') continue;
      snprintf(c, sizeof c, "%s/%s", fakeDados, e->d_name); remove(c);
    }
    closedir(d);
  }
  titulos(sinopse);
  msNuvio = ms; nuvioCaiu = 0; nNuvio = nCine = 0;
}
// O que ficou no DISCO para este titulo (a memoria e esvaziada antes).
static int discoTem(const char *tipo, const char *id, const char *trecho) {
  char chave[96], *c;
  int r;
  limparCacheMeta();
  desc_meta_chave(chave, sizeof chave, tipo, id);
  c = metaCacheObter(chave);
  r = c ? strstr(c, trecho) != NULL : -1;
  free(c);
  return r;
}

int main(void) {
  char pasta[] = "/tmp/nuvio-ficha-XXXXXX";
  long a;
  fakeDados = mkdtemp(pasta);
  fichaDeSerie(serieEn, sizeof serieEn, "Black Clover", "In English", "Episode", 0);
  fichaDeSerie(seriePt, sizeof seriePt, "Black Clover", "Em portugues", "Episodio", 1);

  puts("--- o portugues chega depressa: so ele aparece");
  limpar("In English", 50);
  a = agoraMs(); desc_episodios(0, 1);
  ESPERAR(cat_n_episodios(0) > 0, 1500);
  OK(nomeEh(0, 0, "Episodio 1.1") && agoraMs() - a < 195, "primeira lista ja em portugues (%ld ms)", agoraMs() - a);
  juntar();
  OK(cat_n_episodios(0) == 6 && !item(0)->epsParciais, "lista final do Nuvio");
  OK(!strcmp(item(0)->sinopse, "Em portugues"), "a sinopse do cartaz, em ingles, deu lugar a da ficha");

  puts("--- o portugues demora 0,6 s: a lista em ingles aparece antes");
  limpar("In English", 600);
  a = agoraMs(); desc_episodios(0, 1);
  ESPERAR(cat_n_episodios(0) > 0, 1500);
  OK(agoraMs() - a < 450 && nomeEh(0, 0, "Episode 1.1") && item(0)->epsParciais,
     "lista provisoria em %ld ms", agoraMs() - a);
  OK(item(0)->nTemporadas == 2, "com as abas das temporadas");
  OK(!strcmp(item(0)->sinopse, "In English"), "a sinopse da tela nao muda enquanto espera");
  OK(!cat_episodio_existe_final(0, "tt0000205", 1, 2) && cat_episodio_toca_ja(0, "tt0000205", 1, 2) &&
     !cat_episodio_toca_ja(0, "tt0000205", 1, 9) && !cat_episodio_toca_ja(0, "tt0000206", 1, 2),
     "retomar ja pode usar o episodio dela");
  juntar();
  OK(cat_n_episodios(0) == 6 && nomeEh(0, 0, "Episodio 1.1") && nomeEh(0, 5, "Episodio 2.3") &&
     !item(0)->epsParciais, "a final e a do Nuvio, em portugues");
  OK(!strcmp(item(0)->sinopse, "Em portugues"), "com a sinopse em portugues");
  OK(nNuvio == 1 && nCine == 1, "um pedido para cada");
  OK(discoTem("series", "tt0000205", "Em portugues") == 1, "guardada no disco");

  puts("--- o portugues passa do prazo: entra por cima, so o texto");
  limpar("", 1600);
  a = agoraMs(); desc_episodios(0, 1);
  ESPERAR(cat_n_episodios(0) > 0 && !item(0)->epsParciais, 2000);
  OK(agoraMs() - a < 1350 && nomeEh(0, 0, "Episode 1.1") && cat_n_episodios(0) == 5,
     "pagina pronta com o Cinemeta em %ld ms", agoraMs() - a);
  OK(!desc_episodios_carregando(0), "e ela ja nao esta carregando");
  OK(!strcmp(item(0)->sinopse, "In English"), "sinopse em ingles por enquanto");
  { CatItem m = *item(0);   // o que mudou no meio do caminho tem de sobreviver
    m.progresso = 42; m.temporada = 1; m.episodio = 2;
    pthread_mutex_lock(&epPedidoTrava);
    cat_atualizar_item(0, &m);
    pthread_mutex_unlock(&epPedidoTrava); }
  juntar();
  OK(cat_n_episodios(0) == 5 && nomeEh(0, 0, "Episodio 1.1") && nomeEh(0, 3, "Episodio 2.1"),
     "os nomes viraram portugues, na mesma lista");
  OK(!strcmp(cat_episodio(0, 0)->sinopse, "Sinopse Episodio") && !strcmp(cat_episodio(0, 0)->vid, "tt0000205:1:1"),
     "a sinopse do episodio tambem; o id, nao");
  OK(nomeEh(0, 4, "Episode 2.2"), "mesmo numero com data distante e outro episodio: fica como estava");
  OK(!strcmp(item(0)->sinopse, "Em portugues") && item(0)->progresso == 42 && item(0)->episodio == 2 &&
     item(0)->nTemporadas == 2 && !strcmp(item(0)->titulo, "Black Clover"),
     "do titulo, so a sinopse mudou");
  OK(nNuvio == 1 && nCine == 1, "sem perguntar de novo");
  OK(discoTem("series", "tt0000205", "Em portugues") == 1, "e a proxima abertura ja sai em portugues");

  puts("--- saiu da pagina antes de o portugues chegar");
  limpar("In English", 1600);
  desc_episodios(0, 1);
  ESPERAR(cat_n_episodios(0) > 0 && !item(0)->epsParciais, 2000);
  desc_episodios(2, 1);                         // outro titulo assumiu
  juntar();
  OK(nomeEh(0, 0, "Episodio 1.1") && !strcmp(item(0)->sinopse, "Em portugues"),
     "o titulo anterior tambem ficou em portugues");
  limpar("In English", 1600);
  desc_episodios(0, 1);
  ESPERAR(cat_n_episodios(0) > 0, 1500);
  desc_episodios(2, 1);                         // e agora ainda com a lista provisoria
  juntar();
  OK(nomeEh(0, 0, "Episode 1.1") && item(0)->epsParciais, "pedido trocado no meio nao publica a final");
  desc_episodios(0, 1);
  juntar();
  OK(nomeEh(0, 0, "Episodio 1.1") && !item(0)->epsParciais, "a volta usa a ficha em portugues ja guardada");

  puts("--- filme");
  limpar("After the Trojan War", 300);
  desc_episodios(1, 0); juntar();
  OK(!strcmp(item(1)->sinopse, "Depois da guerra de Troia") && !strcmp(item(1)->titulo, "The Odyssey"),
     "a sinopse do cartaz vira a da ficha; o titulo fica");
  limpar("After the Trojan War", 1600);
  a = agoraMs(); desc_episodios(1, 0);
  ESPERAR(item(1)->nElenco > 0, 2000);
  OK(agoraMs() - a < 1350 && !strcmp(item(1)->sinopse, "After the Trojan War"), "atrasada: a pagina nao espera");
  juntar();
  OK(!strcmp(item(1)->sinopse, "Depois da guerra de Troia"), "e o portugues entra depois");

  puts("--- o catalogo do Nuvio falhou: a reserva nao fica");
  limpar("", 20); nuvioCaiu = 1;
  desc_episodios(0, 1); juntar();
  OK(nomeEh(0, 0, "Episode 1.1") && !item(0)->epsParciais, "pagina com a ficha do Cinemeta");
  titulos(""); nuvioCaiu = 0; msNuvio = 50;     // a Home foi refeita; ele voltou
  desc_episodios(0, 1); juntar();
  OK(nomeEh(0, 0, "Episodio 1.1"), "aberta de novo, pergunta outra vez e vem em portugues");
  limpar("", 20); nuvioCaiu = 1;
  desc_episodios(0, 1); juntar();
  OK(discoTem("series", "tt0000205", "") == -1, "ingles de reserva nao vai para o disco");

  puts("--- texto de um addon de fichas nao e trocado");
  limpar("", 1600);
  OK(desc_fichas_so_das_duas(), "sem addon de fichas a lista final e das duas");
  addonMeta = 1; fakeMetaExterno = 1;
  OK(!desc_fichas_so_das_duas(), "com um ligado, nao");
  desc_episodios(0, 1); juntar();
  OK(nomeEh(0, 0, "Addon 1.1") && !strcmp(item(0)->sinopse, "Texto do addon"), "o atrasado respeita o addon");
  addonMeta = 0; fakeMetaExterno = 0;

  puts("--- app em ingles: nada a trocar");
  fakeIdioma = "en-US";
  limpar("From the catalog", 1600);
  desc_episodios(0, 1); juntar();
  OK(nomeEh(0, 0, "Episode 1.1") && !strcmp(item(0)->sinopse, "From the catalog"), "fica a primeira ficha");
  fakeIdioma = "pt-BR";

  puts("--- destaque da Home");
  limpar("", 20); nuvioCaiu = 1;
  { CatItem h = *item(1);
    desc_sinopse_completar_item(&h, NULL, NULL);
    OK(!strcmp(h.sinopse, "After the Trojan War"), "sem o Nuvio, a do Cinemeta");
    OK(discoTem("movie", "tt0000300", "") == -1, "que tambem nao vai para o disco"); }

  limpar("", 0);
  rmdir(fakeDados);
  printf(falhas ? "%d FALHA(S)\n" : "ficha_dupla_pagina: tudo certo\n", falhas);
  return falhas != 0;
}

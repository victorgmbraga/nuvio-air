// A FICHA DAS DUAS FONTES AO MESMO TEMPO (metaprov_meta_dupla, NV_FICHA_DUPLA).
// Rede falsa com atraso por provedor; prazos do teste: 1 s de espera pelo
// portugues e 200 ms ate mostrar o Cinemeta (tests/ficha_dupla.sh).
#include "metaprov.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static int falhas;
#define OK(c, ...) do { int ok_ = (c); printf("%s ", ok_ ? "ok  " : "ERRO"); \
  printf(__VA_ARGS__); putchar('\n'); if (!ok_) falhas++; } while (0)

static long agoraMs(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000L + t.tv_nsec / 1000000L;
}
Uint32 SDL_GetTicks(void) { return (Uint32)agoraMs(); }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
char *rede_baixar(const char *u, int s) { (void)u; (void)s; return NULL; }
void marco(const char *m) { (void)m; }

#define PT "{\"meta\":{\"id\":\"tt1\",\"name\":\"Duna\",\"description\":\"Em portugues\"}}"
#define EN "{\"meta\":{\"id\":\"tt1\",\"name\":\"Dune\",\"description\":\"In English\"}}"
#define NADA "{\"meta\":{}}"
typedef struct { const char *nuvio, *cine; int msNuvio, msCine; atomic_int nNuvio, nCine, segNuvio; } Rede;
static char *baixar(const char *url, int seg, int *st, void *ctx) {
  Rede *r = ctx;
  int nuvio = strstr(url, METAPROV_NUVIO_HOST) == url;
  const char *c = nuvio ? r->nuvio : r->cine;
  if (nuvio) r->segNuvio = seg;
  if (nuvio) r->nNuvio++; else r->nCine++;
  usleep((useconds_t)(nuvio ? r->msNuvio : r->msCine) * 1000);
  *st = c ? 200 : 0;
  return c ? strdup(c) : NULL;
}

static int nCedo; static long msCedo; static pthread_t fioCedo; static char corpoCedo[200]; static long inicio;
static void cedo(const char *corpo, void *u) {
  (void)u;
  nCedo++; msCedo = agoraMs() - inicio; fioCedo = pthread_self();
  snprintf(corpoCedo, sizeof corpoCedo, "%s", corpo);
}

static char *pedir(Rede *r, const char *id, int *reserva, MetaDupla **tarde, long *ms) {
  char *c;
  nCedo = 0; msCedo = -1; corpoCedo[0] = 0;
  inicio = agoraMs();
  c = metaprov_meta_dupla("series", id, 10, baixar, r, cedo, NULL, reserva, tarde);
  *ms = agoraMs() - inicio;
  return c;
}
static int eh(const char *a, const char *b) { return a && b && !strcmp(a, b); }

int main(void) {
  int reserva; MetaDupla *tarde; long ms; char *c;

  puts("--- o portugues chega depressa: o ingles nem aparece");
  { Rede r = { PT, EN, 60, 5 };
    c = pedir(&r, "tt1", &reserva, &tarde, &ms);
    OK(eh(c, PT) && !reserva && !tarde, "ficha do Nuvio, sem pendencia (%ld ms)", ms);
    OK(nCedo == 0 && ms < 190, "a lista do Cinemeta nao piscou na tela");
    OK(r.nNuvio == 1 && r.nCine == 1, "um pedido para cada");
    OK(r.segNuvio == METAPROV_TARDE_S, "o pedido do Nuvio pode demorar mais que a espera");
    free(c); }

  puts("--- o portugues demora: a lista do Cinemeta aparece antes");
  { Rede r = { PT, EN, 600, 5 };
    c = pedir(&r, "tt1", &reserva, &tarde, &ms);
    OK(nCedo == 1 && eh(corpoCedo, EN) && msCedo >= 190 && msCedo < 450,
       "Cinemeta mostrado uma vez, em %ld ms", msCedo);
    OK(pthread_equal(fioCedo, pthread_self()), "no fio de quem pediu");
    OK(eh(c, PT) && !reserva && !tarde && ms >= 590 && ms < 900, "e a ficha final e a do Nuvio (%ld ms)", ms);
    free(c); }

  puts("--- o portugues passa do prazo: Cinemeta agora, Nuvio quando vier");
  { Rede r = { PT, EN, 1600, 5 };
    c = pedir(&r, "tt1", &reserva, &tarde, &ms);
    OK(eh(c, EN) && reserva && tarde && ms >= 980 && ms < 1350, "Cinemeta como reserva em %ld ms", ms);
    free(c);
    c = metaprov_dupla_esperar(tarde);
    ms = agoraMs() - inicio;
    OK(eh(c, PT) && ms >= 1590 && ms < 2000, "a ficha atrasada veio em %ld ms", ms);
    OK(r.nNuvio == 1, "sem perguntar de novo");
    free(c); }

  puts("--- titulo que o Nuvio nao conhece");
  { Rede r = { NADA, EN, 300, 5 };
    c = pedir(&r, "tt1", &reserva, &tarde, &ms);
    OK(eh(c, EN) && reserva && !tarde && ms < 600, "Cinemeta assim que ele diz que nao tem (%ld ms)", ms);
    free(c);
    Rede s = { NADA, EN, 1500, 5 };
    c = pedir(&s, "tt1", &reserva, &tarde, &ms);
    OK(eh(c, EN) && tarde != NULL, "se demora a dizer, a reserva ja foi entregue");
    free(c);
    c = metaprov_dupla_esperar(tarde);
    OK(!c, "e a ficha atrasada vem vazia"); free(c); }

  puts("--- o Cinemeta nao tem: espera o Nuvio ate o fim dele");
  { Rede r = { PT, NULL, 1400, 5 };
    c = pedir(&r, "tt1", &reserva, &tarde, &ms);
    OK(eh(c, PT) && !reserva && nCedo == 0 && ms >= 1390, "ficha do Nuvio depois do prazo (%ld ms)", ms);
    free(c);
    Rede s = { PT, NADA, 400, 5 };
    c = pedir(&s, "tt1", &reserva, &tarde, &ms);
    OK(eh(c, PT) && nCedo == 0, "resposta vazia do Cinemeta nao vira lista na tela");
    free(c); }

  puts("--- falha de rede do Nuvio: uma pausa que nao tira o portugues");
  { Rede r = { NULL, EN, 20, 5 };
    c = pedir(&r, "tt1", &reserva, &tarde, &ms);
    OK(eh(c, EN) && reserva && !tarde && ms < 190, "Cinemeta na hora (%ld ms)", ms);
    free(c);
    Rede s = { PT, EN, 500, 5 };
    c = pedir(&s, "tt1", &reserva, &tarde, &ms);
    OK(eh(c, EN) && reserva && tarde && ms < 190 && nCedo == 0, "em pausa nao espera (%ld ms)", ms);
    free(c);
    c = metaprov_dupla_esperar(tarde);
    OK(eh(c, PT), "mas pergunta assim mesmo, e o portugues entra depois"); free(c);
    Rede t = { PT, EN, 400, 5 };
    c = pedir(&t, "tt1", &reserva, &tarde, &ms);
    OK(eh(c, PT) && !reserva, "respondeu: a pausa acabou e ele volta a ser esperado (%ld ms)", ms);
    free(c); }

  puts("--- casos de borda");
  { Rede r = { NULL, NULL, 30, 30 };
    c = pedir(&r, "tt1", &reserva, &tarde, &ms);
    OK(!c && !reserva && !tarde && ms < 300, "sem rede: nada, sem travar (%ld ms)", ms);
    metaprov_zerar_pausa();
    Rede s = { PT, EN, 30, 5 };
    c = pedir(&s, "kitsu:41370", &reserva, &tarde, &ms);
    OK(eh(c, EN) && reserva && !tarde && s.nNuvio == 0 && s.nCine == 1, "id que o Nuvio nao atende: so o Cinemeta");
    free(c);
    OK(!metaprov_meta_dupla("series", "", 10, baixar, &s, cedo, NULL, &reserva, &tarde), "sem id, nada");
    Rede t = { PT, EN, 1400, 5 };
    c = pedir(&t, "tt1", &reserva, &tarde, &ms);
    OK(tarde != NULL, "ficha atrasada que ninguem vai esperar");
    free(c);
    metaprov_dupla_soltar(tarde);
    c = metaprov_meta_dupla("movie", "tt1", 10, baixar, &t, NULL, NULL, NULL, NULL);
    OK(eh(c, EN), "sem aviso e sem interesse na atrasada");
    free(c);
    usleep(1600 * 1000); }   // os fios soltos terminam antes de o processo sair

  printf(falhas ? "%d FALHA(S)\n" : "ficha_dupla: tudo certo\n", falhas);
  return falhas != 0;
}

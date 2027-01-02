// O PROXIMO EPISODIO COM O LINK PRONTO (NV_PROXIMO_PRONTO, src/semconta.h), no modulo de verdade
// (src/proximopreparo.c): addons, debrid e relogio sao dubles, sem rede, sem TV e sem video.
//
// Compilado duas vezes por tests/proximo_pronto.sh:
//   com -DNV_SEM_CONTA  o link e pedido mesmo com o ajuste "Fazer buffer" ausente, vale pelos creditos
//                       inteiros, e o que nao ficou pronto cai no caminho de sempre;
//   sem ela             o ajuste desligado continua nao pedindo nada.
#include "../src/proximopreparo.c"
#include <assert.h>
#include <unistd.h>

static _Atomic Uint32 relogio = 1000;
Uint32 SDL_GetTicks(void) { return atomic_load(&relogio); }
static int manual, addonMudo, fontesN = 3, resultadoResolver = 1;
static _Atomic int consultas, resolvidas, renovadas, guardadas, continuadas, seguraConsulta;

int ajustes_fonte_precarregar(void) { return 0; }   // so o Android tem
int ajustes_fonte_manual(void) { return manual; }

struct AddonsConsulta { int x; };
AddonsConsulta *addons_consulta_capturar(void) { return calloc(1, sizeof(AddonsConsulta)); }
int addons_consulta_atual(const AddonsConsulta *c) { return c != NULL; }
void addons_consulta_liberar(AddonsConsulta *c) { free(c); }
void addons_capturar_escopo(FontecacheEscopo *e) { memset(e, 0, sizeof *e); snprintf(e->conta, sizeof e->conta, "c"); }
static int consulta(void *saida) {
  Stream *l = calloc((size_t)fontesN, sizeof *l);
  atomic_fetch_add(&consultas, 1);
  while (atomic_load(&seguraConsulta)) usleep(500);
  for (int i = 0; i < fontesN; i++) {
    snprintf(l[i].rotulo, sizeof l[i].rotulo, "fonte %d", i);
    snprintf(l[i].infoHash, sizeof l[i].infoHash, "%040d", i);
  }
  *(Stream **)saida = l;
  return fontesN;
}
int addons_consulta_consultar(const AddonsConsulta *c, const char *id, const char *tipo, int fios,
                              int (*cancelado)(void *), void *ctx, void *saida) {
  (void)c; (void)id; (void)tipo; (void)fios; (void)cancelado; (void)ctx;
  *(Stream **)saida = NULL;
  return addonMudo ? -1 : consulta(saida);
}
#if NV_PROXIMO_PRONTO
int addons_consulta_consultar_parcial(const AddonsConsulta *c, const char *id, const char *tipo, int fios,
                                      int (*cancelado)(void *), void *ctx, void *saida, int *faltou) {
  (void)c; (void)tipo; (void)fios; (void)cancelado; (void)ctx;
  assert(!strcmp(id, "tt42:1:2"));
  *faltou = addonMudo;
  return consulta(saida);
}
#endif

int fontecache_vod_pegar(const char *id, const char *tipo, const char *origem, const FontecacheEscopo *e,
                         Stream **l, int *n, Uint32 *idade) {
  (void)id; (void)tipo; (void)origem; (void)e; *l = NULL; *n = 0; *idade = 0; return FC_NADA;
}
void fontecache_vod_guardar(const char *id, const char *tipo, const char *origem, const FontecacheEscopo *e,
                            const Stream *l, int n, Uint32 quando) {
  (void)id; (void)tipo; (void)origem; (void)e; (void)l; (void)n; (void)quando; guardadas++;
}

struct StreamPreparo { Stream *l; int n; FonteFalhaSessao *politica; };
struct FonteFalhaSessao { int x; };
void fontefalha_sessao_liberar(FonteFalhaSessao *s) { free(s); }
uint64_t stream_preparo_config_atual(void) { return 7; }
int stream_preparo_contexto_atual(const StreamPreparo *p) { return p != NULL; }
StreamPreparo *stream_preparo_criar_alvo(const Stream *f, int n, int pref, const char *alvo) {
  StreamPreparo *p = calloc(1, sizeof *p);
  assert(pref == -1 && !strcmp(alvo, "tt42:1:2"));
  p->l = malloc((size_t)n * sizeof *p->l); memcpy(p->l, f, (size_t)n * sizeof *p->l); p->n = n;
  p->politica = calloc(1, sizeof *p->politica);
  return p;
}
void stream_preparo_definir_episodio(StreamPreparo *p, int t, int e) { (void)p; assert(t == 1 && e == 2); }
#if NV_PROXIMO_PRONTO
static int conferidas;
const Stream *stream_preparo_lista(const StreamPreparo *p, int *n) { *n = p->n; return p->l; }
// O TorBox diz quais ele tem ANTES do primeiro pedido que gasta cota.
void stream_conferir_lista(const Stream *l, int n) { assert(l && n == fontesN && resolvidas == conferidas); conferidas++; }
#endif
void stream_preparo_liberar(StreamPreparo *p) { if (p) { free(p->l); free(p->politica); free(p); } }
int stream_preparo_resolver(StreamPreparo *p, int (*cancelado)(void *), void *ctx, Stream *fonte, int *indice,
                            FonteFalhaSessao **politica) {
  (void)cancelado; (void)ctx; atomic_fetch_add(&resolvidas, 1);
  *politica = p->politica; p->politica = NULL; *indice = -1;
  if (resultadoResolver != 1) return resultadoResolver;
  snprintf(p->l[1].url, sizeof p->l[1].url, "https://nexus.exemplo/dl/1");
  *fonte = p->l[1]; *indice = 1;
  return 1;
}
int stream_preparo_renovar(StreamPreparo *p, int i, int (*cancelado)(void *), void *ctx, Stream *fonte) {
  (void)cancelado; (void)ctx; atomic_fetch_add(&renovadas, 1);
  snprintf(p->l[i].url, sizeof p->l[i].url, "https://nexus.exemplo/dl/novo");
  *fonte = p->l[i];
  return 1;
}
int stream_preparo_continuar(StreamPreparo *p, FonteFalhaSessao **politica) {
  (void)p; (void)politica; continuadas++; return 0;
}
FonteFalhaSessao *stream_preparo_tomar_politica(StreamPreparo *p) { FonteFalhaSessao *s = p->politica; p->politica = NULL; return s; }
Stream *stream_preparo_tomar_lista(StreamPreparo *p, int *n) { Stream *l = p->l; *n = p->n; p->l = NULL; p->n = 0; return l; }

static int agendar(void) {
  FontecacheEscopo e;
  addons_capturar_escopo(&e);
  return proximopreparo_agendar(0, 1, 2, "tt42:1:1", "tt42:1:2", &e);
}
// O quadro do player, ate o preparo parar de trabalhar.
static void esperar(void) {
  for (int i = 0; i < 4000 && proximopreparo_em_curso("tt42:1:2"); i++) { proximopreparo_passo("tt42:1:1"); usleep(500); }
  proximopreparo_passo("tt42:1:1");
  assert(!proximopreparo_em_curso("tt42:1:2"));
}
#if NV_PROXIMO_PRONTO
static int consumir(ProximoPreparoResultado *r) { return proximopreparo_consumir("tt42:1:2", r); }
static void pronto(Uint32 depois) { assert(agendar()); esperar(); atomic_fetch_add(&relogio, depois); }
#endif

int main(void) {
#if NV_PROXIMO_PRONTO
  ProximoPreparoResultado r;

  pronto(0);
  assert(agendar() == 1 && consultas == 1 && resolvidas == 1 && guardadas == 1);   // de novo = observa o mesmo
  assert(consumir(&r) && r.indiceFonte == 1 && r.n == 3 && r.politica && r.temporada == 1 && r.episodio == 2);
  assert(!strcmp(r.fontes[1].url, "https://nexus.exemplo/dl/1"));
  proximopreparo_liberar_resultado(&r);
  assert(!consumir(&r));
  puts("ok  uma busca e um link, com o ajuste do Android desligado; entregue uma vez so");

  // A janela abre um minuto depois de o link ficar pronto, e os creditos ainda duram.
  pronto(61000);
  assert(!proximopreparo_renovar("tt42:1:1", "tt42:1:2") && !renovadas);
  assert(consumir(&r) && r.indiceFonte == 1);
  proximopreparo_liberar_resultado(&r);
  pronto(9 * 60 * 1000);
  assert(consumir(&r) && r.indiceFonte == 1);
  proximopreparo_liberar_resultado(&r);
  puts("ok  o link vale os creditos inteiros (1 e 9 minutos depois), sem pedir outro");

  // Pausa longa: perto do fim ele e pedido de novo; sem isso, o OK vai pelo caminho de sempre.
  pronto(11 * 60 * 1000);
  assert(proximopreparo_renovar("tt42:1:1", "tt42:1:2") == 1);
  esperar();
  assert(renovadas == 1 && consumir(&r) && r.indiceFonte == 1 && !strcmp(r.fontes[1].url, "https://nexus.exemplo/dl/novo"));
  proximopreparo_liberar_resultado(&r);
  pronto(11 * 60 * 1000);
  assert(!consumir(&r) && !r.fontes && !r.politica && !proximopreparo_em_curso("tt42:1:2"));
  puts("ok  vencido: renova perto do fim, e nunca segue para a fonte seguinte da fila");

  resultadoResolver = 0;
  pronto(0);
  assert(!consumir(&r) && !r.fontes);
  resultadoResolver = 1;
  puts("ok  nenhuma fonte boa naquela hora: o OK pergunta tudo de novo");

  guardadas = 0; addonMudo = 1;
  pronto(61000);
  assert(consumir(&r) && r.indiceFonte == 1 && r.n == 3 && !guardadas);
  proximopreparo_liberar_resultado(&r);
  addonMudo = 0;
  puts("ok  um addon mudo nao derruba o preparo, e a lista sem ele nao vai para o cache");

  atomic_store(&seguraConsulta, 1);
  assert(agendar() && proximopreparo_em_curso("tt42:1:2") && !consumir(&r));
  unsigned g = proximopreparo_geracao();
  proximopreparo_cancelar();
  atomic_store(&seguraConsulta, 0);
  assert(!proximopreparo_em_curso("tt42:1:2") && proximopreparo_geracao() != g && !consumir(&r));
  puts("ok  o OK no meio do preparo pode desistir dele sem esperar a rede");

  manual = 1; consultas = 0;
  assert(!agendar() && !consultas);
  manual = 0;
  puts("ok  com a escolha da fonte a mao, nada e pedido");
  assert(!continuadas);
#else
  assert(!agendar() && !consultas && !resolvidas);
  (void)resultadoResolver; (void)esperar;
  puts("ok  nas outras builds, sem o ajuste, nada e pedido");
#endif
  proximopreparo_encerrar();
  return 0;
}

// Ver o porque em passotela.h.
#ifdef NV_TPK
#include "passotela.h"
#include <dlfcn.h>
#include <poll.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <time.h>

#define PT_LENTA_US   17500     // periodo a partir do qual a tela e mais lenta que o GLView
#define PT_AMOSTRAS   9         // tempos entre avisos seguidos, por medida; vale o do meio
#define PT_MEDIR_MS   5000.0    // de quanto em quanto tempo a tela e medida de novo
#define PT_PULOU_MS   11.0      // do fim de um quadro a chamada seguinte: o GLView pulou uma vez
#define PT_CEDE_MS    1000.0    // no maximo uma atualizacao cedida neste tempo
#define PT_FALHAS     5         // esperas sem resposta, seguidas, antes de desistir desta medida

typedef struct { void *cliente, *vblank; int fd, noAr, chegou; double t; } Tela;
static void *(*cria)(int *), *(*acha)(void *, char *, int *), *(*criaVb)(void *, int *);
static int (*pegaFd)(void *, int *), (*pede)(void *, unsigned, void *, void *), (*trata)(void *);

static int periodo;          // us; 0 = nao se sabe. Os dois fios leem e gravam
static int fora;             // 1 = esta TV nao avisa: nada mais e tentado
static int iniciado;
static sem_t querMedir;

static double agoraMs(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static void sai(const char *porque) {
  __atomic_store_n(&periodo, 0, __ATOMIC_RELAXED);
  if (!__atomic_exchange_n(&fora, 1, __ATOMIC_RELAXED))
    printf("[passo] %s: ritmo do framework\n", porque);
  fflush(stdout);
}

static void aviso(void *vb, int erro, unsigned seq, unsigned s, unsigned us, void *u) {
  Tela *t = u;
  // `seq` nao conta atualizacoes: na S95D ele anda como se a tela fosse de 60 Hz.
  (void)vb; (void)seq;
  t->noAr = 0; t->chegou = !erro;
  t->t = s * 1e3 + us / 1e3;
}

static int carrega(void) {
  void *h = dlopen("libtdm-client.so.0", RTLD_NOW);
  if (!h) { sai("sem libtdm-client"); return 0; }
  *(void **)&cria = dlsym(h, "tdm_client_create");
  *(void **)&acha = dlsym(h, "tdm_client_get_output");
  *(void **)&criaVb = dlsym(h, "tdm_client_output_create_vblank");
  *(void **)&pegaFd = dlsym(h, "tdm_client_get_fd");
  *(void **)&pede = dlsym(h, "tdm_client_vblank_wait");
  *(void **)&trata = dlsym(h, "tdm_client_handle_events");
  if (cria && acha && criaVb && pegaFd && pede && trata) return 1;
  sai("libtdm-client diferente");
  return 0;
}

static int abre(Tela *t) {
  void *saida;
  int e = 0;
  if ((t->cliente = cria(&e)) && (saida = acha(t->cliente, (char *)"primary", &e)) &&
      (t->vblank = criaVb(saida, &e)) && !pegaFd(t->cliente, &t->fd) && t->fd >= 0) return 1;
  sai("a tela nao avisa");
  return 0;
}

static void pedeUm(Tela *t) {
  void (*fn)(void *, int, unsigned, unsigned, unsigned, void *) = aviso;
  if (!t->noAr && !pede(t->vblank, 1, *(void **)&fn, t)) t->noAr = 1;
}

// Le o que chegou, esperando ate `ms`. 0 = a conexao caiu.
static int le(Tela *t, int ms) {
  struct pollfd p = { t->fd, POLLIN, 0 };
  if (poll(&p, 1, ms) <= 0) return 1;
  if ((p.revents & (POLLERR | POLLHUP | POLLNVAL)) || trata(t->cliente)) { sai("conexao com a tela caiu"); return 0; }
  return 1;
}

// Espera o proximo aviso ate `ms`. 1 = chegou.
static int espera(Tela *t, double ms) {
  double agora = agoraMs(), ate = agora + ms;
  pedeUm(t);
  while (t->noAr && agora < ate) {
    if (!le(t, (int)(ate - agora) + 1)) return 0;
    agora = agoraMs();
  }
  return t->chegou;
}

// O periodo: tempo entre avisos pedidos um atras do outro. 0 = a tela nao respondeu.
static int mede(Tela *t) {
  double v[PT_AMOSTRAS], ant = 0.0, d;
  int i, j;
  for (i = -1; i < PT_AMOSTRAS; i++) {
    t->chegou = 0;
    if (!espera(t, 200.0)) { t->noAr = 0; return 0; }
    d = t->t - ant; ant = t->t;
    if (i < 0) continue;
    for (j = i; j > 0 && v[j - 1] > d; j--) v[j] = v[j - 1];
    v[j] = d;
  }
  d = v[PT_AMOSTRAS / 2];
  return d > 4.0 && d < 70.0 ? (int)(d * 1000.0) : 0;
}

// Fio proprio: medir pede avisos seguidos, e o fio de desenho nao pode parar para isso.
static void *medidor(void *a) {
  static Tela t;
  int dito = 0;
  (void)a;
  if (!carrega() || !abre(&t)) return NULL;
  while (!__atomic_load_n(&fora, __ATOMIC_RELAXED)) {
    int p = mede(&t);
    if (__atomic_load_n(&fora, __ATOMIC_RELAXED)) break;
    __atomic_store_n(&periodo, p, __ATOMIC_RELEASE);
    if (p && (p - dito > 300 || dito - p > 300)) {
      dito = p;
      printf("[passo] tela a %.2f Hz: %s\n", 1e6 / p,
             p > PT_LENTA_US ? "um quadro por atualizacao" : "ritmo do framework");
      fflush(stdout);
    }
    while (sem_wait(&querMedir) != 0) {}
  }
  return NULL;
}

// --- fio de desenho ---
static Tela tela;
static int aberta, falhas, trocouAnt;
static double fimAnt, medidaEm, avisoAnt, cedeuEm;

static void medeJa(double agora) { medidaEm = agora; sem_post(&querMedir); }

void passotela_antes(void) {
  double t = agoraMs(), ms;
  int p;
  if (!iniciado) {
    pthread_t f;
    iniciado = 1; medidaEm = t;
    sem_init(&querMedir, 0, 0);
    if (pthread_create(&f, NULL, medidor, NULL)) { sai("sem fio para medir"); return; }
    pthread_detach(f);
  }
  if (__atomic_load_n(&fora, __ATOMIC_RELAXED)) return;
  if (t - medidaEm > PT_MEDIR_MS) medeJa(t);
  p = __atomic_load_n(&periodo, __ATOMIC_ACQUIRE);
  if (p <= PT_LENTA_US) return;
  if (!aberta) { if (!abre(&tela)) return; aberta = 1; }
  ms = p / 1000.0;
  if (tela.noAr && !le(&tela, 0)) return;
  // Fila cheia: cede uma. Com a GPU atrasada o GLView tambem pula, e ceder nao adianta:
  // sem o limite, a troca de arte da Home na S95D caia de 49 para 38 quadros por segundo.
  if (trocouAnt && t - fimAnt > PT_PULOU_MS && t - cedeuEm > PT_CEDE_MS) { tela.chegou = 0; cedeuEm = t; }
  if (!tela.chegou && !espera(&tela, 2.0 * ms)) {
    // Tela apagada, mais lenta, ou o aviso se perdeu: ritmo de sempre ate a proxima medida.
    if (++falhas >= PT_FALHAS) { falhas = 0; tela.noAr = 0; __atomic_store_n(&periodo, 0, __ATOMIC_RELEASE); }
    return;
  }
  // Dois avisos mais juntos que o periodo: a tela acelerou.
  if (tela.t - avisoAnt < ms * 0.9) { __atomic_store_n(&periodo, 0, __ATOMIC_RELEASE); medeJa(t); }
  avisoAnt = tela.t;
  falhas = 0; tela.chegou = 0;
  pedeUm(&tela);
}

int passotela_lenta(void) { return __atomic_load_n(&periodo, __ATOMIC_ACQUIRE) > PT_LENTA_US; }

void passotela_depois(int trocou) {
  trocouAnt = trocou;
  fimAnt = agoraMs();
}
#endif

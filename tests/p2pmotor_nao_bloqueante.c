// Regressao: p2pmotor_usb_presente() e p2pmotor_usb_info() nunca podem bloquear
// a UI thread mesmo quando o scan de disco/USB demora >100 ms.
//   bash tests/p2pmotor_nao_bloqueante.sh
#include "p2pmotor.h"
#include "p2p.h"
#include "rede.h"
#include <assert.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static char dados[700];
int ajustes_p2p_ligado(void) { return 1; }
const char *ajustes_p2p_url(void) { return ""; }
void debrid_episodio(int *t, int *e) { *t = 0; *e = 0; }
const char *dados_dir(void) { return dados; }
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) { (void)u; (void)s; (void)c; if (st) *st = 0; return NULL; }
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) { (void)u; (void)s; (void)c; (void)b; if (st) *st = 0; return NULL; }
char *rede_baixar_trecho_st(const char *u, int s, long long a, long long b, long *t, int *st, int *e, char *f, unsigned n) {
  (void)u; (void)s; (void)a; (void)b; (void)t; (void)e; (void)f; (void)n; if (st) *st = 0; return NULL; }
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; r->erro = REDE_INDISPONIVEL; return 0; }
void rede_resposta_limpar(RedeResposta *r) { (void)r; }

static pthread_t uiThread;
static _Atomic int ioNaUi;
static _Atomic int scansLentos;
static char slowBase[700];

static int slowLstat(const char *path, struct stat *st) {
  if (slowBase[0] && !strcmp(path, slowBase)) {
    if (pthread_equal(pthread_self(), uiThread)) atomic_fetch_add(&ioNaUi, 1);
    atomic_fetch_add(&scansLentos, 1);
    usleep(120000); // 120 ms simulando pendrive/mount lento
  }
  return lstat(path, st);
}

#define lstat(path, st) slowLstat(path, st)
#include "../src/p2pmotor.c"
#undef lstat

static double monoMs(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

int main(int argc, char **argv) {
  char base[700], vol[760];
  P2pmUsbInfo info;
  double t0, dt;
  assert(argc > 1);
  uiThread = pthread_self();
  snprintf(dados, sizeof dados, "%s/dados", argv[1]);
  snprintf(base, sizeof base, "%s/mnt", argv[1]);
  snprintf(vol, sizeof vol, "%s/vol", base);
  assert(mkdir(dados, 0755) == 0);
  assert(mkdir(base, 0755) == 0);
  assert(mkdir(vol, 0755) == 0);
  assert(chmod(base, 0555) == 0);
  snprintf(slowBase, sizeof slowBase, "%s", base);

  p2pmotor_teste_usb_base(base);
  p2pmotor_definir_usb(1);

  // 1. Primeira chamada dispara o scan assincrono e volta imediatamente (<25 ms).
  t0 = monoMs();
  int p0 = p2pmotor_usb_presente();
  p2pmotor_usb_info(&info);
  dt = monoMs() - t0;
  assert(p0 == 0);
  assert(dt < 25.0);
  assert(atomic_load(&ioNaUi) == 0);

  // 2. Chamadas repetidas na UI enquanto o scan roda tambem nunca bloqueiam.
  t0 = monoMs();
  for (int i = 0; i < 20; i++) {
    (void)p2pmotor_usb_presente();
    p2pmotor_usb_info(&info);
  }
  dt = monoMs() - t0;
  assert(dt < 25.0);
  assert(atomic_load(&ioNaUi) == 0);

  // 3. Aguarda o worker terminar e valida o snapshot pronto.
  pthread_mutex_lock(&usbSnapTrava);
  while (usbEscaneando) pthread_cond_wait(&usbScanCond, &usbSnapTrava);
  pthread_mutex_unlock(&usbSnapTrava);

  assert(atomic_load(&scansLentos) == 1);
  assert(p2pmotor_usb_presente() == 1);
  p2pmotor_usb_info(&info);
  assert(info.estado == 1);
  assert(strstr(info.caminho, vol) != NULL);
  assert(info.gravavel == 1);
  assert(info.emUso == 1);

  // 4. Dentro do TTL de 2 s, novas leituras nao disparam outro scan.
  for (int i = 0; i < 50; i++) {
    assert(p2pmotor_usb_presente() == 1);
    p2pmotor_usb_info(&info);
  }
  assert(atomic_load(&scansLentos) == 1);
  assert(atomic_load(&ioNaUi) == 0);

  chmod(base, 0755);
  puts("p2pmotor_nao_bloqueante: ok");
  return 0;
}

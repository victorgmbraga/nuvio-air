// libtdm-client DE MENTIRA para tests/passotela.c: uma tela que atualiza a cada `tdm_us`.
#define _GNU_SOURCE
#include <fcntl.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#define CLIENTES 2
typedef void (*Fn)(void *, int, unsigned, unsigned, unsigned, void *);
volatile unsigned tdm_us = 20000, tdm_seq, tdm_pedidos;
volatile int tdm_muda, tdm_lidos;      // muda = tela apagada; lidos = avisos entregues
void (*volatile tdm_tique)(void);      // a cada atualizacao: o teste tira uma imagem da fila
// O contador mente como o da S95D: anda a 60 Hz (e sempre ao menos 1), seja qual for a tela.
typedef struct { int cano[2], pend; Fn fn; void *dado; unsigned seq; double t; } Cl;
static Cl cl[CLIENTES]; static int nCl;
static pthread_mutex_t tr = PTHREAD_MUTEX_INITIALIZER;
typedef struct { unsigned seq, s, us; } Ev;
static void *tela(void *a) {
  struct timespec t; int i;
  (void)a;
  clock_gettime(CLOCK_MONOTONIC, &t);
  for (;;) {
    t.tv_nsec += tdm_us * 1000L; if (t.tv_nsec >= 1000000000L) { t.tv_sec++; t.tv_nsec -= 1000000000L; }
    clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t, NULL);
    tdm_seq++;
    if (tdm_tique) tdm_tique();
    pthread_mutex_lock(&tr);
    for (i = 0; i < nCl; i++) if (cl[i].pend && !tdm_muda) {
      double x = t.tv_sec * 1e3 + t.tv_nsec / 1e6; unsigned n = (unsigned)((x - cl[i].t) / 16.667 + 0.5);
      cl[i].seq += n ? n : 1; cl[i].t = x; cl[i].pend = 0;
      { Ev e = { cl[i].seq, (unsigned)t.tv_sec, (unsigned)(t.tv_nsec / 1000) }; if (write(cl[i].cano[1], &e, sizeof e) < 0) {} }
    }
    pthread_mutex_unlock(&tr);
  }
  return NULL;
}
void *tdm_client_create(int *e) { pthread_t t; *e = 0; if (nCl == CLIENTES || pipe2(cl[nCl].cano, O_CLOEXEC)) return NULL; if (!nCl++) pthread_create(&t, NULL, tela, NULL); return &cl[nCl - 1]; }
void *tdm_client_get_output(void *c, char *n, int *e) { (void)n; *e = 0; return c; }
void *tdm_client_output_create_vblank(void *o, int *e) { *e = 0; return o; }
int tdm_client_get_fd(void *c, int *fd) { *fd = ((Cl *)c)->cano[0]; return 0; }
int tdm_client_vblank_wait(void *v, unsigned n, void *f, void *u) {
  Cl *c = v; (void)n;
  pthread_mutex_lock(&tr); c->fn = (Fn)f; c->dado = u; c->pend = 1; tdm_pedidos++; pthread_mutex_unlock(&tr);
  return 0;
}
int tdm_client_handle_events(void *c) {
  Cl *x = c; Ev e; if (read(x->cano[0], &e, sizeof e) != sizeof e) return -1;
  tdm_lidos++; x->fn(c, 0, e.seq, e.s, e.us, x->dado); return 0;
}
void tdm_cai(void) { int i; pthread_mutex_lock(&tr); for (i = 0; i < nCl; i++) { close(cl[i].cano[1]); cl[i].cano[1] = -1; } pthread_mutex_unlock(&tr); }

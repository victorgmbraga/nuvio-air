// UM QUADRO POR ATUALIZACAO DA TELA (src/passotela.c), com uma tela de mentira
// (tests/passotela_tdm.c) e o laco do GLView do DALi 9 refeito aqui: temporizador de
// 16,67 ms, fila de tres imagens, e a vez pulada inteira quando ela enche.
#include "passotela.h"
#include <assert.h>
#include <dlfcn.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define FILA 2   // duas esperando; a terceira esta na tela
static pthread_mutex_t tr = PTHREAD_MUTEX_INITIALIZER;
static int fila;
static void tira(void) { pthread_mutex_lock(&tr); if (fila) fila--; pthread_mutex_unlock(&tr); }
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void dorme(double x) { struct timespec t; if (x <= 0) return; t.tv_sec = (time_t)(x / 1e3); t.tv_nsec = (long)(fmod(x, 1e3) * 1e6); nanosleep(&t, NULL); }
static double ate;
typedef struct { double porSeg, fora, pior, fila; } R;
// O GLView por `dur` ms; o app gasta 3 ms. `fora` = quadros a mais de 3 ms do passo medio.
static R roda(double dur) {
  static double q[4000]; double ini = ms(), ant = 0, soma = 0, t; int n = 0, i; R r = {0}; long cheia = 0, voltas = 0;
  while (ms() - ini < dur) {
    int livre; pthread_mutex_lock(&tr); livre = fila < FILA; cheia += fila; voltas++; pthread_mutex_unlock(&tr);
    if (livre) {
      passotela_antes();
      t = ms(); if (ant) q[n++] = t - ant;
      ant = t; dorme(3);
      pthread_mutex_lock(&tr); fila++; pthread_mutex_unlock(&tr);
      passotela_depois(1);
    }
    ate = ate ? ate + 16.667 : ms() + 16.667;
    while (ms() > ate + 16.667) ate += 16.667;
    dorme(ate - ms());
  }
  for (i = 0; i < n; i++) soma += q[i];
  for (i = 0; i < n; i++) { if (fabs(q[i] - soma / n) > 3) r.fora++; if (q[i] > r.pior) r.pior = q[i]; }
  r.fora /= n; r.porSeg = n * 1000.0 / soma; r.fila = (double)cheia / voltas;
  printf("  %.1f quadros/s, fora do passo %.0f%%, pior %.0f ms, fila %.1f\n", r.porSeg, r.fora * 100, r.pior, r.fila);
  return r;
}
int main(int argc, char **argv) {
  void *h; volatile unsigned *us, *pedidos; volatile int *muda; void (*volatile *tique)(void); void (*cai)(void); R r; double a; unsigned p; int i;
  if (argc > 1 && !strcmp(argv[1], "sem")) {          // sem a biblioteca: nada espera
    a = ms(); for (i = 0; i < 1000; i++) { passotela_antes(); passotela_depois(1); }
    assert(ms() - a < 50); puts("PASS: sem a biblioteca, nada muda"); return 0;
  }
  h = dlopen("libtdm-client.so.0", RTLD_NOW); assert(h);
  us = dlsym(h, "tdm_us"); pedidos = dlsym(h, "tdm_pedidos"); muda = dlsym(h, "tdm_muda"); tique = dlsym(h, "tdm_tique"); *(void **)&cai = dlsym(h, "tdm_cai");
  *tique = tira;
  puts("50 Hz:"); roda(700); r = roda(2500);
  assert(r.porSeg > 49 && r.porSeg < 51 && r.fora < 0.05 && r.fila < 1.5);
  puts("60 Hz, no meio do caminho: volta ao ritmo do framework, quase sem pedidos");
  *us = 16667; roda(700); p = *pedidos; r = roda(2500);
  assert(r.porSeg > 58 && r.fora < 0.10 && *pedidos - p < 25);
  puts("50 Hz de novo:"); *us = 20000; roda(5500); r = roda(1500);
  assert(r.porSeg > 49 && r.fora < 0.05);
  puts("fila cheia (depois de um tranco): esvazia e o passo volta");
  pthread_mutex_lock(&tr); fila = FILA; pthread_mutex_unlock(&tr); roda(300); r = roda(1500);
  assert(r.fora < 0.05 && r.fila < 1.5);
  puts("24 Hz:"); *us = 41667; roda(5500); r = roda(2000);
  assert(r.porSeg > 23 && r.porSeg < 25 && r.fora < 0.05);
  *us = 20000; roda(1200);
  puts("tela sem resposta: no maximo cinco esperas, e o ritmo de sempre"); roda(1000);
  *muda = 1; roda(600); a = ms(); for (i = 0; i < 100; i++) { passotela_antes(); passotela_depois(1); } assert(ms() - a < 20);
  *muda = 0; roda(5500); r = roda(1500); assert(r.porSeg > 49 && r.fora < 0.05);
  puts("conexao caida: desliga"); cai(); roda(300);
  a = ms(); for (i = 0; i < 1000; i++) { passotela_antes(); passotela_depois(1); } assert(ms() - a < 50);
  puts("PASS: passo uniforme a 50 e 24 Hz, livre a 60, e sem tela presa");
  return 0;
}

// Regressao: ListaCorpo com atomic_int refs em src/partes.c evita strdup de
// varios MB a cada leitura do cache e mantem o buffer vivo mesmo se o cache for
// limpo enquanto leitores seguram uma referencia.
//   bash tests/partes_refcount.sh
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "../src/partes.c"

static unsigned account = 1;
static int requests;
static size_t corpoTam = 2u * 1024u * 1024u; // 2 MiB simulando lista grande TorBox

unsigned debrid_tb_geracao(void) { return account; }
int debrid_tb_disponivel(void) { return 1; }
char *debrid_tb_mylist(int u, int id, int p, int f, int *st) {
  (void)u; (void)id; (void)p; (void)f;
  requests++; *st = 200;
  char *buf = malloc(corpoTam + 1);
  assert(buf);
  memset(buf, 'A', corpoTam);
  memcpy(buf, "{\"data\":[]}", 11);
  buf[corpoTam] = 0;
  return buf;
}
int debrid_tb_link(int u, int id, int a, char *url, unsigned n) { (void)u; (void)id; (void)a; (void)url; (void)n; return 0; }
int debrid_tb_adicionar(const char *h) { (void)h; return 0; }
int debrid_tb_airlock(int u, int id, int l, char *det, unsigned n) { (void)u; (void)id; (void)l; (void)det; (void)n; return 0; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 0; }
char *dados_ler(const char *n) { (void)n; return NULL; }
char *rede_baixar_trecho64_final(const char *u, const char *h, int64_t a, int64_t b,
    long *s, int64_t *t, int *st, volatile int *c, char *f, int *x) {
  (void)u; (void)h; (void)a; (void)b; (void)s; (void)t; (void)st; (void)c; (void)f; (void)x;
  return NULL;
}

int main(void) {
  int st = 0, origem = -1;
  // 1. Primeira leitura vem da rede, entra no cache sem strdup (refs == 2: cache + leitor).
  ListaCorpo *a = listaConta(0, 0, 0, &st, &origem);
  assert(a && a->dados && st == 200 && origem == 0 && requests == 1);
  assert(atomic_load(&a->refs) == 2);

  // 2. Segunda e terceira leituras acertam o cache e devolvem o MESMO ponteiro sem copiar.
  ListaCorpo *b = listaConta(0, 0, 0, &st, &origem);
  assert(b == a && b->dados == a->dados && origem == 1 && requests == 1);
  assert(atomic_load(&a->refs) == 3);

  pthread_mutex_lock(&lcTrava);
  ListaCorpo *c = copiaCache(&lcache[0], 0, &st);
  pthread_mutex_unlock(&lcTrava);
  assert(c == a && c->dados == a->dados);
  assert(atomic_load(&a->refs) == 4);

  // 3. Limpar o cache enquanto leitores ainda retem referencias nao causa UAF.
  listaEsquecer();
  assert(atomic_load(&a->refs) == 3);
  assert(!strncmp(a->dados, "{\"data\":[]}", 11));
  assert(a->dados[corpoTam - 1] == 'A');

  listaSoltar(c);
  assert(atomic_load(&a->refs) == 2);
  listaSoltar(b);
  assert(atomic_load(&a->refs) == 1);
  assert(a->dados[corpoTam - 1] == 'A');
  listaSoltar(a); // refs -> 0: libera dados e struct

  // 4. Pagina > 0 nao fica no cache (refs == 1).
  ListaCorpo *p2 = listaConta(0, 1, 0, &st, &origem);
  assert(p2 && origem == 0 && atomic_load(&p2->refs) == 1);
  listaSoltar(p2);

  puts("partes_refcount: ok");
  return 0;
}

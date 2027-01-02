// O ENDERECO DE CADA SITE VALE MEIA HORA (NV_DNS_LEMBRA, src/rede.c), com a libcurl de verdade e um
// servidor local. O nome "teste.invalid" nao existe em DNS nenhum: se o pedido chega ao servidor, foi
// pelo endereco guardado; se da curl 6, o endereco saiu do cache e a pergunta foi feita de novo.
//
// Compilado nas duas builds por tests/rede_dns_lembra.sh: a normal continua com o minuto de fabrica.
#include <assert.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdatomic.h>
#include <sys/socket.h>
#include <unistd.h>
#include "../src/rede.c"

// O relogio da libcurl (time), adiantado pelo teste. Precisa de -rdynamic.
static _Atomic long adianta;
time_t time(time_t *t) {
  struct timespec a;
  clock_gettime(CLOCK_REALTIME, &a);
  time_t v = a.tv_sec + atomic_load(&adianta);
  if (t) *t = v;
  return v;
}

static int ouvir(int *porta) {
  struct sockaddr_in e = { .sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
  socklen_t n = sizeof e;
  int s = socket(AF_INET, SOCK_STREAM, 0), um = 1;
  assert(s >= 0);
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
  assert(!bind(s, (struct sockaddr *)&e, sizeof e) && !listen(s, 16) && !getsockname(s, (struct sockaddr *)&e, &n));
  *porta = ntohs(e.sin_port);
  return s;
}
static _Atomic int atendidos;
static void *servidor(void *u) {
  int s = *(int *)u, c;
  while ((c = accept(s, NULL, NULL)) >= 0) {
    char b[2048];
    if (read(c, b, sizeof b) > 0) {
      const char *r = "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nConnection: close\r\n\r\nok";
      atomic_fetch_add(&atendidos, 1);
      if (write(c, r, strlen(r)) < 0) {}
    }
    close(c);
  }
  return NULL;
}
static size_t fora(void *p, size_t t, size_t n, void *u) { (void)p; (void)u; return t * n; }
// Poe o endereco no cache comum como se a consulta tivesse acabado de responder ("+": com validade).
static int semear(const char *site, int porta) {
  char l[160], url[160];
  void *c = curl_init(), *s;
  int r;
  snprintf(l, sizeof l, "+%s:%d:127.0.0.1", site, porta);
  snprintf(url, sizeof url, "http://%s:%d/semente", site, porta);
  s = slist_append(NULL, l);
  curl_setopt(c, 10100, dnsShare); curl_setopt(c, 10203, s); curl_setopt(c, OPT_URL, url);
  curl_setopt(c, OPT_NOSIGNAL, 1L); curl_setopt(c, OPT_WRITEFUNCTION, fora);
  curl_setopt(c, 92, 1800L);          // senao ela mesma poda o cache com o minuto de fabrica
  r = curl_perform(c);
  curl_cleanup(c); slist_free(s);
  return r;
}
// "ok" = chegou ao servidor; "curl 6" = o nome foi perguntado de novo; "curl 7" = endereco morto.
static const char *pedir(const char *site, int porta) {
  static char fim[32];
  char url[160];
  snprintf(url, sizeof url, "http://%s:%d/x", site, porta);
  char *b = rede_baixar(url, 8);
  snprintf(fim, sizeof fim, "%.20s", b ? b : rede_ultimo_erro());
  free(b);
  return fim;
}
static void confere(const char *caso, const char *veio, const char *quero) {
  printf("%-4s %s: %s\n", strcmp(veio, quero) ? "NAO" : "ok", caso, veio);
  if (strcmp(veio, quero)) { fprintf(stderr, "esperado: %s\n", quero); exit(1); }
}

int main(void) {
  int porta, morta, s = ouvir(&porta), m = ouvir(&morta);
  pthread_t f;
  close(m);      // ninguem atende nesta
  assert(!pthread_create(&f, NULL, servidor, &s));
  assert(abrir() && dnsShare);

  assert(semear("teste.invalid", porta) == 0);
  confere("endereco guardado serve ao pedido seguinte", pedir("teste.invalid", porta), "ok");

  atomic_store(&adianta, 120);
  confere(NV_DNS_LEMBRA ? "dois minutos depois ainda vale" : "build normal: dois minutos depois pergunta de novo",
          pedir("teste.invalid", porta), NV_DNS_LEMBRA ? "ok" : "curl 6");
#if NV_DNS_LEMBRA
  atomic_store(&adianta, 1500);
  confere("vinte e cinco minutos depois ainda vale", pedir("teste.invalid", porta), "ok");
  atomic_store(&adianta, 2000);
  confere("passada a meia hora, pergunta de novo", pedir("teste.invalid", porta), "curl 6");
#endif

  // O site mudou de lugar: no endereco guardado ninguem atende.
  assert(semear("mudou.invalid", morta) == 7);
  confere(NV_DNS_LEMBRA ? "endereco morto sai do cache, e a repeticao pergunta de novo" : "build normal: insiste no endereco morto",
          pedir("mudou.invalid", morta), NV_DNS_LEMBRA ? "curl 6" : "curl 7");
#if NV_DNS_LEMBRA
  for (int i = 0; i < DNS_RUINS; i++) assert(!dnsRuim[i][0]);
  // Servidor lento nao e endereco errado, e uma resposta boa nao tira nada do cache.
  assert(semear("teste.invalid", porta) == 0);
  confere("os outros enderecos continuam guardados", pedir("teste.invalid", porta), "ok");
  puts("rede_dns_lembra: PASS");
#endif
  shutdown(s, SHUT_RDWR); close(s);
  pthread_join(f, NULL);
  return 0;
}

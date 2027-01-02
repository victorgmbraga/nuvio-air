// QUANDO O CERTIFICADO E CONFERIDO (tlsconf.h) e, com uma libcurl de verdade e um servidor local, que
// rede.c confere mesmo. Ver tests/tlsconf.sh.
//   teste regras <data do pacote de raizes>
//   teste rede <porta do certificado bom> <do autoassinado> <do de outro nome> <raiz.pem> <pasta>
#ifndef _GNU_SOURCE
#define _GNU_SOURCE   // RTLD_NEXT
#endif
#include "rede.h"
#include "tlsconf.h"
#include <arpa/inet.h>
#include <assert.h>
#include <dlfcn.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>

// Todo nome leva ao servidor local: "site.teste" faz o papel de um endereco publico.
int getaddrinfo(const char *nome, const char *serv, const struct addrinfo *h, struct addrinfo **r) {
  static int (*real)(const char *, const char *, const struct addrinfo *, struct addrinfo **);
  if (!real) *(void **)&real = dlsym(RTLD_NEXT, "getaddrinfo");
  return real(nome && strstr(nome, ".teste") ? "127.0.0.1" : nome, serv, h, r);
}
// O relogio da TV.
static time_t relogio;
time_t time(time_t *t) {
  static time_t (*real)(time_t *);
  time_t v;
  if (!real) *(void **)&real = dlsym(RTLD_NEXT, "time");
  v = relogio ? relogio : real(NULL);
  if (t) *t = v;
  return v;
}

static void regras(long long raizes) {
  static const char *const CASA[] = {
    "http://192.168.0.10:7000/manifest.json", "https://192.168.0.10/", "https://10.0.0.2:8443/a", "https://172.16.0.1/",
    "https://172.31.255.1/", "https://127.0.0.1:11470/", "https://169.254.3.4/", "https://100.100.1.2/x", "https://[::1]:80/",
    "https://[fe80::1%25eth0]/", "https://[fd12::9]/", "https://[::ffff:192.168.1.1]/", "https://localhost:8080/x", "https://nas/",
    "https://NAS.Local/x", "https://addon.lan:7000/", "https://tv.home.arpa", "https://x.internal?a=1", "https://app.localhost/",
    "https://usuario:senha@192.168.1.2/x", "https://nas.local.:8443/",
  };
  static const char *const FORA[] = {
    "https://v3-cinemeta.strem.io/manifest.json", "https://8.8.8.8/", "https://172.32.0.1/", "https://172.15.0.1/", "https://100.128.0.1/",
    "https://192.169.0.1/", "https://11.0.0.1/", "https://[2001:db8::1]/", "https://[::ffff:8.8.8.8]/", "https://[fec0::1]/",
    // nomes publicos que so parecem de casa
    "https://10.exemplo.com/", "https://192.168.0.1.exemplo.com/", "https://192-168-0-1.sslip.io/", "https://local.exemplo.com/",
    "https://exemplo.local.com/", "https://xlocal.net/",
    // o endereco de verdade vem depois do usuario, ou nao ha um so
    "https://192.168.0.1@exemplo.com/", "https://a@192.168.0.1@exemplo.com/", "https://exemplo.com\\@192.168.0.1/", "https://exemplo.com/@192.168.0.1",
    "https://exemplo.com?x=//192.168.0.1", "https://exemplo.com#@nas",
    // numero solto e um IP publico disfarcado
    "https://134744072/", "https://0x08080808/", "", "https://", "https:///x", "192.168.0.1", "https://[::1", "https://[]/", "https://:80/",
  };
  size_t i;
  for (i = 0; i < sizeof CASA / sizeof *CASA; i++) if (!tlsconf_isenta(CASA[i])) { printf("devia ser de casa: %s\n", CASA[i]); abort(); }
  for (i = 0; i < sizeof FORA / sizeof *FORA; i++) if (tlsconf_isenta(FORA[i])) { printf("devia ser conferido: %s\n", FORA[i]); abort(); }
  assert(!tlsconf_isenta(NULL));
  assert(TLSCONF_RAIZES == raizes);   // trocou o pacote, troca a data
  assert(!tlsconf_relogio(0) && !tlsconf_relogio(raizes - 1) && tlsconf_relogio(raizes) && tlsconf_relogio((long long)time(NULL)));
  assert(strcmp(tlsconf_motivo(10), tlsconf_motivo(18)) && tlsconf_motivo(12345)[0]);
}

static int pega(const char *nome, const char *porta) {   // o status HTTP, ou -1 se nem conectou
  char u[200], *c;
  int st = 0;
  snprintf(u, sizeof u, "https://%s:%s/ok", nome, porta);
  c = rede_baixar_st(u, 5, NULL, &st);
  free(c);
  return st ? st : -1;
}

int main(int argc, char **argv) {
  const char *bom, *proprio, *outro;
  char u[200], *c;
  int k, st;
  if (argc == 3 && !strcmp(argv[1], "regras")) { regras(atoll(argv[2])); puts("PASS: a quem conferir"); return 0; }
  assert(argc == 7 && !strcmp(argv[1], "rede"));
  bom = argv[2]; proprio = argv[3]; outro = argv[4];
  for (k = 0; k < 2; k++) {   // pelo arquivo unico e pela pasta de raizes
    rede_discord_ca(argv[5]);
    rede_ca_pasta(k ? argv[6] : "");
    assert(pega("site.teste", bom) == 200);
    assert(pega("site.teste", proprio) == -1 && pega("site.teste", outro) == -1);
    assert(pega("site.teste", bom) == 200);           // o fio segue util depois da recusa
    assert(pega("127.0.0.1", proprio) == 200 && pega("localhost", outro) == 200);   // a rede de casa
    snprintf(u, sizeof u, "https://site.teste:%s/x", proprio);
    assert(rede_certificado_recusado(u));
    snprintf(u, sizeof u, "https://site.teste:%s/x", bom);
    assert(k || !rede_certificado_recusado(u));       // na 2a volta ele ja redirecionou para um recusado
    assert(!rede_certificado_recusado("https://127.0.0.1/") && !rede_certificado_recusado(NULL));
    // POST, e o ultimo endereco de um redirecionamento: a mesma regra
    snprintf(u, sizeof u, "https://site.teste:%s/ok", proprio);
    st = 0; c = rede_postar_st(u, 5, NULL, "{}", &st); assert(!c && !st);
    snprintf(u, sizeof u, "https://site.teste:%s/vai/%s", bom, proprio);
    st = 0; c = rede_baixar_st(u, 5, NULL, &st); assert(!c);
    snprintf(u, sizeof u, "https://site.teste:%s/vai/%s", bom, bom);
    st = 0; c = rede_baixar_st(u, 5, NULL, &st); assert(c && st == 200); free(c);
  }
  // Uma pasta que nao serve nao pode virar "aceita tudo", nem um caminho cortado passar por pasta.
  rede_ca_pasta("/nao/existe"); assert(pega("site.teste", bom) == -1);
  { static char longo[900]; memset(longo, 'x', sizeof longo - 1); longo[0] = '/'; rede_ca_pasta(longo); }
  assert(pega("site.teste", bom) == 200 && pega("site.teste", proprio) == -1);   // voltou ao arquivo
  relogio = TLSCONF_RAIZES - 86400;
  assert(pega("site.teste", proprio) == 200);   // relogio atrasado: o app nao fica mudo
  relogio = 0;
  assert(pega("site.teste", proprio) == -1);
  puts("PASS: rede.c confere o certificado");
  return 0;
}

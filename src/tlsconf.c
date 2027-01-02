// Ver o porque em tlsconf.h.
#include "tlsconf.h"
#include <arpa/inet.h>
#include <ctype.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>

static int casaV4(const unsigned char *b) {
  return b[0] == 10 || b[0] == 127 || (b[0] == 169 && b[1] == 254) || (b[0] == 192 && b[1] == 168) ||
         (b[0] == 172 && b[1] >= 16 && b[1] <= 31) ||
         (b[0] == 100 && b[1] >= 64 && b[1] <= 127);   // 100.64/10: Tailscale e afins
}
static int casaV6(const unsigned char *b) {
  static const unsigned char UM[16] = { 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,1 }, V4[12] = { 0,0,0,0, 0,0,0,0, 0,0,0xFF,0xFF };
  return !memcmp(b, UM, 16) || (b[0] == 0xFE && (b[1] & 0xC0) == 0x80) || (b[0] & 0xFE) == 0xFC ||
         (!memcmp(b, V4, 12) && casaV4(b + 12));
}
static int terminaEm(const char *s, const char *fim) {
  size_t a = strlen(s), b = strlen(fim);
  return a > b && !strcmp(s + a - b, fim);
}

int tlsconf_isenta(const char *url) {
  // Nomes que nenhuma autoridade publica assina e nenhum registro vende.
  static const char *const NOMES[] = { ".local", ".localhost", ".lan", ".home.arpa", ".internal" };
  unsigned char b[16];
  char h[256];
  const char *p = url ? strstr(url, "://") : NULL, *fim, *at;
  size_t n, i;
  if (!p) return 0;
  p += 3;
  fim = p + strcspn(p, "/?#\\");
  // usuario:senha@host. Dois "@" e um endereco torto, que cada leitor le de um jeito: confere.
  if ((at = memchr(p, '@', (size_t)(fim - p))) != NULL) { p = at + 1; if (memchr(p, '@', (size_t)(fim - p))) return 0; }
  if (p < fim && *p == '[') {
    const char *f = memchr(p, ']', (size_t)(fim - p));
    if (!f) return 0;
    p++; n = (size_t)(f - p);
    if (n >= sizeof h) return 0;
    memcpy(h, p, n); h[n] = 0;
    h[strcspn(h, "%")] = 0;   // fe80::1%25eth0
    return inet_pton(AF_INET6, h, b) == 1 && casaV6(b);
  }
  n = (size_t)(fim - p);
  if ((at = memchr(p, ':', n)) != NULL) n = (size_t)(at - p);
  if (!n || n >= sizeof h) return 0;
  for (i = 0; i < n; i++) h[i] = (char)tolower((unsigned char)p[i]);
  h[n] = 0;
  if (h[n - 1] == '.') h[--n] = 0;
  if (inet_pton(AF_INET, h, b) == 1) return casaV4(b);
  if (!strchr(h, '.')) return h[0] >= 'a' && h[0] <= 'z';   // "nas", "localhost"; numero solto e IP disfarcado
  for (i = 0; i < sizeof NOMES / sizeof *NOMES; i++) if (terminaEm(h, NOMES[i])) return 1;
  return 0;
}

int tlsconf_relogio(long long agora) { return agora >= TLSCONF_RAIZES; }

const char *tlsconf_motivo(long codigo) {   // X509_V_ERR_*
  switch (codigo) {
    case 1: case 62: return "feito para outro nome";
    case 9:  return "ainda nao vale: confira a data da TV";
    case 10: return "vencido";
    case 18: return "autoassinado";
    case 19: return "raiz desconhecida";
    case 20: case 21: return "emissor desconhecido ou cadeia incompleta";
    default: return "invalido";
  }
}

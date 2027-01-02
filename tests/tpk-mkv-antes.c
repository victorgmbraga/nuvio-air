// EPISODIO ABERTO UMA VEZ SO (NV_MKV_ANTES, video_tpk.c): na build sem conta o cabecalho do MKV e
// lido antes de o player da TV abrir, e nao depois. Host e rede falsos, o servidor local de
// verdade (mkvfix.c). O que se guarda:
//   - MKV com legenda ASS: o player abre UMA vez, ja pelo servidor local;
//   - MKV sem ASS: uma vez, no link de verdade;
//   - MP4, HLS, canal e cabecalho ja lido: na hora, sem pedido nenhum;
//   - servidor que nao responde em 4 s: abre direto, e a legenda achada depois reabre, como antes;
//   - sair durante a leitura: nada abre.
// Os dubles do host vem de tpk-cdn.c.
#define main tpk_cdn_main
#define rede_baixar_trecho64_final trecho_do_tpk_cdn
#define rede_fluxo64 fluxo_do_tpk_cdn
#include "tpk-cdn.c"
#undef rede_baixar_trecho64_final
#undef rede_fluxo64
#undef main
int video_tpk_abertura_viva(Uint32 *leituraMs);

static unsigned char filme[4096];
static long filmeN;
static _Atomic int leituras;
static _Atomic int demora;                    // ms ate responder
static void montarFilme(int comAss) {
  static const unsigned char ebml[] = { 0x1A, 0x45, 0xDF, 0xA3, 0x80, 0x18, 0x53, 0x80, 0x67, 0xFF };
  unsigned char t[768];
  long n = 0;
  memset(filme, 0, sizeof filme);
  n += faixa(t + n, 1, 1, "V_MPEGH/ISO/HEVC", NULL, 0);
  n += faixa(t + n, 2, 2, "A_EAC3", "jpn", 6);
  n += faixa(t + n, 3, 17, comAss ? "S_TEXT/ASS" : "S_TEXT/UTF8", "por", 0);
  memcpy(filme, ebml, sizeof ebml);
  filmeN = (long)sizeof ebml;
  filmeN += el(filme + filmeN, 0x1654AE6B, 4, t, n);
  filmeN = (long)sizeof filme;
}
char *rede_baixar_trecho64_final(const char *u, const char *h, int64_t a, int64_t z, long *n, int64_t *total,
                                 int *st, volatile int *cancel, char *fin, int *cross) {
  (void)h;
  leituras++;
  for (int k = demora; k > 0 && !(cancel && *cancel); k -= 5) SDL_Delay(5);
  *n = 0; *st = 404; if (fin) fin[0] = 0; if (cross) *cross = 0;
  if (!filmeN || a < 0 || a >= filmeN) return NULL;
  if (z >= filmeN) z = filmeN - 1;
  *n = (long)(z - a + 1); *st = 206;
  if (total) *total = filmeN;
  if (fin) snprintf(fin, 8192, "%s", u);
  char *p = malloc((size_t)*n); memcpy(p, filme + a, (size_t)*n); return p;
}
static void abrir(const char *u, int mp4) {
  nAbriu = 0; leituras = 0; ultUrl[0] = 0; posMs = 0;
  video_definir_reconexao(1); video_definir_mp4(mp4); video_definir_cabecalhos("");
  video_tocar(u);
}
int rede_fluxo64(const char *u, const char *h, int64_t a, int (*sink)(void *, const char *, size_t), void *o,
                 int64_t *total, int *st, volatile int *cancel, char *fin, int *cross, long stall, int64_t *bytes) {
  (void)u; (void)h; (void)cancel; (void)fin; (void)cross; (void)stall;
  *total = filmeN; *st = 206; *bytes = filmeN - a;
  return sink(o, (const char *)filme + a, (size_t)*bytes) ? 0 : 1;
}
// O player da TV pedindo o arquivo ao servidor local.
static void entregar(const char *url) {
  int porta = 0, fd = socket(AF_INET, SOCK_STREAM, 0);
  char cam[256] = "", p[400], r[8192];
  struct sockaddr_in e = { 0 };
  sscanf(url, "http://127.0.0.1:%d/%255s", &porta, cam);
  e.sin_family = AF_INET; e.sin_port = htons((unsigned short)porta); e.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (!connect(fd, (struct sockaddr *)&e, sizeof e)) {
    int n = snprintf(p, sizeof p, "GET /%s HTTP/1.1\r\nRange: bytes=0-\r\n\r\n", cam);
    (void)!send(fd, p, (size_t)n, 0);
    while (recv(fd, r, sizeof r, 0) > 0) { }
  }
  close(fd);
}
static int local(void) { return !strncmp(ultUrl, "http://127.0.0.1:", 17); }

int main(void) {
  const char *U = "https://nexus-1.erth.tb-cdn.earth/dl/abc?token=x";
  SDL_Init(0);
  nv_tpk_video_registrar(hAbrir, hSem, hPausar, hBuscar, hInt, hJanela, hPos);
  nv_tpk_video_registrar_faixas(hEscolher);

  montarFilme(1);
  abrir(U, 0);
  ok(nAbriu == 0 && !video_pronto(), "MKV: o player espera o cabecalho");
  esperarAbrir(1);
  ok(nAbriu == 1 && local() && leituras == 1, "com ASS: uma leitura, e o player nasce no servidor local");
  { Uint32 ms = 0;
    ok(!video_tpk_abertura_viva(&ms) && ms < 1000, "prazo: o player ainda nao recebeu nada"); }
  { Uint32 ms = 0;
    entregar(ultUrl);
    ok(video_tpk_abertura_viva(&ms), "prazo: o servidor local entregou bytes ao player"); }
  playerPronto(); bombear(3); posMs = 4000; bombear(20);
  ok(nAbriu == 1, "com ASS: nao reabre depois de pronto");
  video_parar();

  montarFilme(0);
  abrir(U, 0); esperarAbrir(1);
  ok(nAbriu == 1 && !strcmp(ultUrl, U) && leituras == 1, "sem ASS: uma leitura, e o link de verdade");
  playerPronto(); bombear(3); posMs = 4000; bombear(20);
  ok(nAbriu == 1 && leituras == 1, "sem ASS: nem reabre nem le de novo");
  video_parar();

  abrir(U, 1);
  ok(nAbriu == 1 && !strcmp(ultUrl, U) && leituras == 0, "MP4 anunciado: na hora, sem leitura");
  video_parar();
  abrir("https://cdn.test/filme/Movie.MP4?t=1", 0);
  ok(nAbriu == 1 && leituras == 0, "endereco que termina em .mp4: na hora");
  video_parar();
  abrir("https://cdn.test/vod/index.m3u8?t=1", 0);
  ok(nAbriu == 1 && leituras == 0, "HLS: na hora");
  video_parar();
  nAbriu = 0; leituras = 0;
  video_definir_reconexao(0); video_definir_mp4(0); video_tocar(U);
  ok(nAbriu == 1 && leituras == 0, "sem reconexao (canal, trailer): na hora");
  video_parar();

  memset(filme, 0x47, sizeof filme);
  abrir(U, 0); esperarAbrir(1);
  ok(nAbriu == 1 && !strcmp(ultUrl, U) && leituras == 1, "nao e MKV: uma leitura e o link de verdade");
  video_parar();
  filmeN = 0;
  abrir(U, 0); esperarAbrir(1);
  ok(nAbriu == 1 && !strcmp(ultUrl, U), "leitura recusada: o link de verdade");
  video_parar();

  montarCabecalho(); cabPronto = 1;              // a pre-busca ja trouxe um cabecalho com ASS
  montarFilme(1);
  abrir(U, 0); esperarAbrir(1);
  ok(nAbriu == 1 && local(), "cabecalho com ASS ja lido: servidor local, como antes");
  video_parar(); cabPronto = 0;

  demora = 4300;
  { Uint32 t0 = SDL_GetTicks();
    abrir(U, 0);
    while (!nAbriu && SDL_GetTicks() - t0 < 6000) bombear(1);
    Uint32 t = SDL_GetTicks() - t0;
    ok(nAbriu == 1 && !strcmp(ultUrl, U) && t >= 3900 && t < 4290, "sem resposta em 4 s: abre direto"); 
    Uint32 ms = 0;
    ok(!video_tpk_abertura_viva(&ms) && ms >= 3900 && ms < 4290, "prazo: os 4 s de leitura sao descontados"); }
  playerPronto(); posMs = 1000;
  esperarAbrir(2);
  ok(nAbriu == 2 && local(), "a resposta atrasada com ASS: reabre uma vez, como antes");
  video_parar();

  demora = 120;
  abrir(U, 0); video_parar();
  SDL_Delay(200); bombear(5);
  ok(nAbriu == 0, "sair durante a leitura: nada abre");

  if (falhas) { printf("tpk-mkv-antes: %d falha(s)\n", falhas); return 1; }
  printf("tpk-mkv-antes: ok\n");
  return 0;
}

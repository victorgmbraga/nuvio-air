// O TORBOX EM DUAS ETAPAS (NV_TB_RAPIDO, debrid.c). A rede e falsa e CONTA os pedidos: o que
// este teste guarda e quantas viagens o OK custa, e que nenhum atalho esconde fonte boa.
//   - abrir o torrent e pedir a lista de arquivos ao mesmo tempo -> link;
//   - lista que atrasa, falha ou nao vem: o mylist de sempre responde;
//   - o mylist que ainda nao conhece o item (404) e "ainda nao", e nao "fonte ruim";
//   - lista inteira conferida de uma vez; o que esta fora nao gasta pedido nenhum;
//   - resposta estranha no lote nao marca nada como fora;
//   - link num servidor lento (NV_TB_TROCA): o mesmo arquivo por outro, sem nunca perder o que ja se tinha;
//   - conta premium com vencimento no futuro nao e perguntada de novo a cada 5 min.
#include "../src/debrid.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define K_TB "CHAVE-TB-SEGREDO-2"
#define OK(s) fprintf(stderr, "ok  %s\n", s)
static long agoraMs(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000 + t.tv_nsec / 1000000; }
#define H1 "deadbeefdeadbeefdeadbeefdeadbeefdeadbeef"

static _Atomic time_t agoraFalso = 1800000000;   // os fios do app tambem leem
time_t debrid_test_time(time_t *d) { time_t a = agoraFalso; if (d) *d = a; return a; }

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int nLote, nCriar, nLista, nLink, nConta, nArquivos, nArquivosFim, maiorLote;
static int lista404, link404, link500;     // quantos 404/500 antes de responder certo
static int semArquivos, foraDoCache, soBaixar;
static enum { LOTE_CERTO, LOTE_VAZIO, LOTE_NULO, LOTE_500 } modoLote;
static const char *dentro[260]; static int nDentro;
static char vencimento[40] = "2027-06-01T00:00:00Z";
static int plano = 2, demoraConta, demoraLote;
static int erroArquivos, demoraArquivos, demoraCriar;     // o pedido que vai junto com o createtorrent
static void esperarArquivos(void) {      // os fios soltos do caso anterior
  for (int i = 0; i < 1000; i++) {
    pthread_mutex_lock(&trava); int fim = nArquivosFim == nArquivos; pthread_mutex_unlock(&trava);
    if (fim) break;
    usleep(5000);
  }
  usleep(2000);
}
// NV_TB_TROCA: o servidor de cada requestdl. [0] sem user_ip, [1] Uruguai, [2] Chile; NULL = erro 500.
static const char *serv[3]; static int servDemora[3], comServ, nTroca, nTrocaFim, quer;
static void esperarTroca(void) {         // o segundo pedido pode sair depois da resposta do primeiro
  for (int i = 0; i < 1000; i++) {
    pthread_mutex_lock(&trava); int fim = nTrocaFim == quer && nTroca == quer; pthread_mutex_unlock(&trava);
    if (fim) break;
    usleep(5000);
  }
  usleep(2000);
}
static void zerar(void) {
  esperarTroca(); nTroca = nTrocaFim = comServ = quer = 0;
  esperarArquivos();
  nArquivos = nArquivosFim = 0;
  nLote = nCriar = nLista = nLink = nConta = maiorLote = 0;
  erroArquivos = demoraArquivos = demoraCriar = 0;
  lista404 = link404 = link500 = semArquivos = foraDoCache = soBaixar = 0; modoLote = LOTE_CERTO;
}
#define ARQUIVOS "\"files\":[" \
  "{\"id\":0,\"name\":\"Show S02/Show.S02E04.1080p.mkv\",\"size\":2000000000,\"short_name\":\"Show.S02E04.1080p.mkv\"}," \
  "{\"id\":1,\"name\":\"Show S02/Show.S02E05.1080p.mkv\",\"size\":1900000000,\"short_name\":\"Show.S02E05.1080p.mkv\"}," \
  "{\"id\":2,\"name\":\"Show S02/sample.txt\",\"size\":10}]"

char *rede_postar_st(const char *url, int s, const char *const *cab, const char *corpo, int *st) {
  (void)s;
  assert(strstr(url, "/v1/api/torrents/createtorrent"));
  assert(!strstr(url, K_TB) && strstr(cab[0], "Authorization: Bearer " K_TB));
  if (demoraCriar) usleep((useconds_t)demoraCriar * 1000);
  pthread_mutex_lock(&trava);
  nCriar++;
  int so = strstr(corpo, "name=\"add_only_if_cached\"\r\n\r\ntrue\r\n") != NULL;
  pthread_mutex_unlock(&trava);
  // multipart bem formado: uma parte por campo e o fecho no fim
  assert(!strncmp(corpo, "------nuvio-debrid\r\n", 20));
  assert(!strcmp(corpo + strlen(corpo) - 22, "------nuvio-debrid--\r\n"));
  assert(!strstr(corpo, "details"));         // medido: deixa o pedido 3 vezes mais lento
  soBaixar = !so;
  if (foraDoCache && so) {
    *st = 404;
    return strdup("{\"success\":false,\"error\":\"DOWNLOAD_NOT_CACHED\",\"detail\":\"Torrent is not cached.\",\"data\":null}");
  }
  *st = 200;
  return strdup("{\"success\":true,\"error\":null,\"detail\":\"Found Cached Torrent. Using Cached Torrent.\",\"data\":{"
                "\"hash\":\"" H1 "\",\"torrent_id\":77,\"auth_id\":\"z\"}}");
}

char *rede_baixar_st(const char *url, int s, const char *const *cab, int *st) {
  char *r = NULL;
  (void)s; *st = 200;
  if (!strstr(url, "requestdl")) assert(!strstr(url, K_TB) && strstr(cab[0], "Authorization: Bearer " K_TB));
  if (strstr(url, "/user/me")) {
    char b[300];
    if (demoraConta) usleep((useconds_t)demoraConta * 1000);
    pthread_mutex_lock(&trava); nConta++; pthread_mutex_unlock(&trava);
    snprintf(b, sizeof b, "{\"success\":true,\"error\":null,\"detail\":\"ok\",\"data\":{\"plan\":%d,\"premium_expires_at\":\"%s\"}}", plano, vencimento);
    return strdup(b);
  }
  if (strstr(url, "torrents/checkcached") && strstr(url, "list_files=true")) {
    const char *p = strstr(url, "&hash=");
    assert(p && strlen(p + 6) == 40 && strspn(p + 6, "0123456789abcdef") == 40);
    pthread_mutex_lock(&trava);
    nArquivos++;
    int demora = demoraArquivos, erro = erroArquivos, sem = semArquivos;
    pthread_mutex_unlock(&trava);
    if (demora) usleep((useconds_t)demora * 1000);
    if (erro) { *st = 500; r = strdup("{\"success\":false,\"error\":\"DATABASE_ERROR\",\"data\":null}"); }
    else r = strdup(sem ? "{\"success\":true,\"error\":null,\"detail\":\"ok\",\"data\":[]}"
                        : "{\"success\":true,\"error\":null,\"detail\":\"ok\",\"data\":[{\"name\":\"Show S02\",\"size\":3900000000,"
                          "\"hash\":\"" H1 "\"," ARQUIVOS "}]}");
    pthread_mutex_lock(&trava); nArquivosFim++; pthread_mutex_unlock(&trava);
    return r;
  }
  if (comServ && strstr(url, "/requestdl?")) {
    const char *ip = strstr(url, "&user_ip=");
    int q = !ip ? 0 : !strcmp(ip, "&user_ip=164.73.1.1") ? 1 : !strcmp(ip, "&user_ip=200.7.7.3") ? 2 : -1;
    char b[300];
    assert(q >= 0 && strstr(url, "token=" K_TB) && strstr(url, "_id=77&file_id=") && strstr(url, "&redirect=false"));
    pthread_mutex_lock(&trava);
    if (q) nTroca++; else nLink++;
    const char *h = serv[q]; int d = servDemora[q];
    pthread_mutex_unlock(&trava);
    if (d) usleep((useconds_t)d * 1000);
    if (h) snprintf(b, sizeof b, "{\"success\":true,\"data\":\"https://%s/dl/arquivo?token=LINKSEGREDO\"}", h);
    else { *st = 500; snprintf(b, sizeof b, "{\"success\":false,\"error\":\"UNKNOWN_ERROR\",\"data\":null}"); }
    if (q) { pthread_mutex_lock(&trava); nTrocaFim++; pthread_mutex_unlock(&trava); }
    return strdup(b);
  }
  if (demoraLote && strstr(url, "torrents/checkcached")) usleep((useconds_t)demoraLote * 1000);
  pthread_mutex_lock(&trava);
  if (strstr(url, "torrents/checkcached")) {
    const char *p = strstr(url, "hash=");
    int q = 0;
    char *c = malloc(20000); size_t o = 0;
    assert(p && strstr(url, "format=list"));
    nLote++;
    o += (size_t)sprintf(c, "{\"success\":true,\"error\":null,\"detail\":\"ok\",\"data\":[");
    int postos = 0;
    for (p += 5; *p && *p != '&'; p += p[40] == ',' ? 41 : 40) {
      assert(strspn(p, "0123456789abcdef") == 40);      // minusculas, sem outra coisa no endereco
      q++;
      for (int i = 0; i < nDentro; i++) if (!strncmp(dentro[i], p, 40))
        o += (size_t)sprintf(c + o, "%s{\"name\":\"n\",\"size\":1,\"hash\":\"%.40s\"}", postos++ ? "," : "", p);
    }
    sprintf(c + o, "]}");
    if (q > maiorLote) maiorLote = q;
    if (modoLote == LOTE_CERTO) r = c;
    else {
      free(c);
      if (modoLote == LOTE_500) { *st = 500; r = strdup("{\"success\":false,\"error\":\"DATABASE_ERROR\",\"data\":null}"); }
      else r = strdup(modoLote == LOTE_VAZIO ? "{\"success\":true,\"data\":[]}" : "{\"success\":true,\"error\":null,\"data\":null}");
    }
  } else if (strstr(url, "torrents/mylist")) {
    nLista++;
    assert(strstr(url, "id=77"));
    if (lista404 > 0) { lista404--; *st = 404; r = strdup("{\"success\":false,\"error\":\"ITEM_NOT_FOUND\",\"data\":null}"); }
    else if (soBaixar) r = strdup("{\"success\":true,\"data\":{\"id\":77,\"download_finished\":false,\"progress\":0.37," ARQUIVOS "}}");
    else r = strdup("{\"success\":true,\"data\":{\"id\":77,\"download_finished\":true," ARQUIVOS "}}");
  } else if (strstr(url, "torrents/requestdl")) {
    nLink++;
    assert(strstr(url, "token=" K_TB) && strstr(url, "torrent_id=77"));
    if (link404 > 0) { link404--; *st = 404; r = strdup("{\"success\":false,\"error\":\"ITEM_NOT_FOUND\",\"data\":null}"); }
    else if (link500 > 0) { link500--; *st = 500; r = strdup("{\"success\":false,\"error\":\"UNKNOWN_ERROR\",\"data\":null}"); }
    else r = strdup(strstr(url, "file_id=1&") ? "{\"success\":true,\"data\":\"https://nexus-1.cdn/dl/E05\"}"
                                              : "{\"success\":true,\"data\":\"https://nexus-1.cdn/dl/E04\"}");
  } else assert(!"rota desconhecida");
  pthread_mutex_unlock(&trava);
  return r;
}
char *rede_colocar_st(const char *u, int s, const char *const *c, const char *b, int *st) { (void)u; (void)s; (void)c; (void)b; *st = 404; return NULL; }
unsigned long long badges_detectar(const char *t) { (void)t; return 0; }
unsigned long long badges_bit(const char *id) { (void)id; return 0; }

static void contaPronta(void) {          // a conta ja conferida: os casos abaixo contam so o torrent
  char url[512]; int f;
  debrid_resolver_cache(H1, -1, url, sizeof url, &f);
  zerar();
}
static int espera(int *oque, int quanto) {
  for (int i = 0; i < 400; i++) {
    pthread_mutex_lock(&trava); int v = *oque; pthread_mutex_unlock(&trava);
    if (v >= quanto) { usleep(20000); return 1; }   // o fio ainda guarda o resultado
    usleep(5000);
  }
  return 0;
}
static char hx[260][41];
static const char *px[260];
static void hashes(void) {
  for (int i = 0; i < 260; i++) { snprintf(hx[i], 41, "%08x%08x%08x%08x%08x", i + 1, 7, 7, 7, 7); px[i] = hx[i]; }
}

static void direto(void) {
  char url[512]; int fora = 9;
  debrid_definir_episodio(2, 5);
  assert(debrid_resolver_cache("DEADBEEFDEADBEEFDEADBEEFDEADBEEFDEADBEEF", -1, url, sizeof url, &fora));
  assert(!strcmp(url, "https://nexus-1.cdn/dl/E05") && !fora);
  assert(nLote == 0 && nCriar == 1 && nArquivos == 1 && nLista == 0 && nLink == 1);
  debrid_definir_episodio(0, 0);
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && !strcmp(url, "https://nexus-1.cdn/dl/E04"));
  OK("em cache: abrir com a lista de arquivos ao lado, e o link; episodio pelo nome, filme pelo maior");
  // As duas perguntas saem juntas: 200 ms cada uma custam 200, e nao 400.
  zerar(); demoraArquivos = demoraCriar = 200; debrid_definir_episodio(2, 5);
  long t = agoraMs();
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && !strcmp(url, "https://nexus-1.cdn/dl/E05"));
  t = agoraMs() - t;
  assert(nLista == 0 && t >= 190 && t < 380);
  OK("as duas vao ao mesmo tempo");
}
static void semLista(void) {
  char url[512]; int fora = 9;
  zerar(); semArquivos = 1; lista404 = 2; debrid_definir_episodio(2, 5);
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && !strcmp(url, "https://nexus-1.cdn/dl/E05"));
  assert(nCriar == 1 && nLista == 3 && nLink == 1);
  OK("sem a lista: mylist, e o 404 logo apos criar e tentado de novo (Home Alone)");
  zerar(); erroArquivos = 1;
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && nLista == 1 && nLink == 1);
  zerar(); demoraArquivos = 2200;
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && nLista == 1 && nLink == 1);
  OK("lista com erro ou atrasada: o mylist responde");
  zerar(); demoraArquivos = 1700; lista404 = 99;
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && !strcmp(url, "https://nexus-1.cdn/dl/E05") && nLista == 1);
  OK("lista que chega enquanto o mylist diz 'ainda nao': serve");
  zerar(); debrid_definir_episodio(0, 3);      // especial que o pacote nao tem
  assert(!debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && !fora && nLista == 1 && !nLink);
  debrid_definir_episodio(2, 5);
  OK("lista sem o episodio: o mylist confirma uma vez, e passa a outra fonte");
  zerar(); semArquivos = 1; lista404 = 99;
  assert(!debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && !fora && nLista == 5 && !nLink);
  OK("mylist que nunca acha o item: desiste em 5 olhadas, e nao e 'fora de cache'");
  zerar(); link404 = 1;
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && nLink == 2);
  zerar(); link500 = 1;
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && nLink == 2);
  zerar(); link500 = 9;
  assert(!debrid_resolver_cache(H1, -1, url, sizeof url, &fora) && nLink == 2 && !fora);
  OK("requestdl: 404 logo apos criar tenta de novo; erro do servidor, uma vez so");
}
static void fora(void) {
  char url[512]; int f = 0;
  zerar(); foraDoCache = 1;
  assert(!debrid_resolver_cache(H1, -1, url, sizeof url, &f) && f == 1);
  assert(nCriar == 1 && !nLista && !nLink && !nLote);
  OK("fora de cache sem lote: a resposta do createtorrent vale como fora");
  f = 0; assert(!debrid_resolver_cache(H1, -1, url, sizeof url, &f) && f == 1 && nCriar == 1);
  agoraFalso += 601; f = 0; demoraArquivos = 900;
  long t = agoraMs();
  assert(!debrid_resolver_cache(H1, -1, url, sizeof url, &f) && f == 1 && nCriar == 2 && agoraMs() - t < 500);
  OK("fora de cache: nao pergunta de novo por dez minutos, e nao espera a lista de arquivos");
}
static void lote(void) {
  char url[512]; int f = 0;
  zerar(); debrid_definir_episodio(2, 5);
  nDentro = 0; dentro[nDentro++] = hx[1]; dentro[nDentro++] = hx[90]; dentro[nDentro++] = hx[199];
  assert(debrid_tb_conferir_lote(px, 200) == 200);
  assert(espera(&nLote, 3) && nLote == 3 && maiorLote == 80);
  foraDoCache = 1;     // se perguntasse por um de fora, contaria em nCriar
  assert(!debrid_resolver_cache(hx[0], -1, url, sizeof url, &f) && f == 1);
  f = 0; assert(!debrid_resolver_cache(hx[150], -1, url, sizeof url, &f) && f == 1);
  assert(nCriar == 0 && nLista == 0 && nLink == 0);
  foraDoCache = 0;
  assert(debrid_resolver_cache(hx[90], -1, url, sizeof url, &f) && !f && nCriar == 1 && nLink == 1);
  OK("lote: 200 torrents em 3 pedidos de ate 80; os de fora nao gastam nenhum");
  zerar();
  assert(debrid_tb_conferir_lote(px, 200) == 0);
  assert(debrid_tb_conferir_lote(px + 190, 20) == 10 && espera(&nLote, 1) && nLote == 1);
  agoraFalso += 601;
  assert(debrid_tb_conferir_lote(px, 3) == 3 && espera(&nLote, 2));
  OK("lote: so os que faltam, e de novo depois de 10 min");
  { const char *ruins[] = { "", "xyz", "DEADBEEFDEADBEEFDEADBEEFDEADBEEFDEADBEE", "zzadbeefdeadbeefdeadbeefdeadbeefdeadbeef", NULL };
    assert(debrid_tb_conferir_lote(ruins, 4) == 0 && debrid_tb_conferir_lote(NULL, 3) == 0); }
  OK("lote: so infohash de 40 digitos vai no endereco");
}
static void loteEstranho(void) {
  static const int modos[] = { LOTE_NULO, LOTE_500 };
  char url[512]; int f;
  for (int i = 0; i < 2; i++) {
    agoraFalso += 601;
    zerar(); modoLote = modos[i];
    assert(debrid_tb_conferir_lote(px + 20, 5) == 5 && espera(&nLote, 1));
    f = 9;
    assert(debrid_resolver_cache(hx[21], -1, url, sizeof url, &f) && !f && nCriar == 1);
  }
  agoraFalso += 601; zerar(); modoLote = LOTE_VAZIO;
  assert(debrid_tb_conferir_lote(px + 20, 5) == 5 && espera(&nLote, 1));
  assert(!debrid_resolver_cache(hx[21], -1, url, sizeof url, &f) && f == 1 && nCriar == 0);
  OK("lote: resposta sem a lista nao esconde fonte; lista vazia e resposta");
}
static int resolve(int i, int *f) { char url[512]; *f = 0; return debrid_resolver_cache(hx[i], -1, url, sizeof url, f); }
static void loteNoAr(void) {
  int f;
  agoraFalso += 601; zerar(); nDentro = 0; dentro[nDentro++] = hx[60]; demoraLote = 150;
  assert(debrid_tb_conferir_lote(px + 60, 2) == 2);
  assert(resolve(60, &f) && nCriar == 1);          // quem aperta OK nao espera por ele
  debrid_tb_conferir_esperar(3000);                // quem prepara o proximo episodio, sim
  assert(nLote == 1 && !resolve(61, &f) && f && nCriar == 1);
  demoraLote = 0;
  OK("lote no ar: o OK nao espera; o preparo do proximo episodio espera e pula os de fora");
  foraDoCache = 1;
  assert(!resolve(60, &f) && f && nCriar == 2);
  assert(!resolve(60, &f) && f && nCriar == 2);
  foraDoCache = 0;
  OK("saiu do cache depois do lote: um pedido, nao dois");
}
static void manual(void) {
  char url[512], serv[32]; int pct = 0;
  agoraFalso += 601; zerar(); nDentro = 0;
  assert(debrid_tb_conferir_lote(px, 1) == 1 && espera(&nLote, 1));
  assert(debrid_resolver_escolhido(hx[0], -1, url, sizeof url, serv, sizeof serv, &pct) == DEBRID_BAIXANDO);
  assert(!strcmp(serv, "TorBox") && pct == 37 && nCriar == 1 && nArquivos == 0);
  OK("escolha manual de um fora de cache: vai direto ao pedido de baixar");
}
static void conta(void) {
  char url[512]; int f;
  debrid_esquecer(); debrid_definir_chave("torbox", K_TB); debrid_definir_episodio(2, 5);
  zerar(); demoraConta = 120;
  debrid_adiantar_conta(); debrid_adiantar_conta();
  usleep(20000);                                     // o Play no meio da pergunta espera por ela
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &f) && nConta == 1);
  demoraConta = 0;
  agoraFalso += 3600;
  debrid_adiantar_conta(); usleep(50000);
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &f) && nConta == 1);
  agoraFalso += 6 * 3600;
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &f) && nConta == 2);
  OK("conta premium: perguntada antes do Play e valida por horas");
  // O vencimento que ja se sabe manda: passou, pergunta de novo.
  snprintf(vencimento, sizeof vencimento, "2027-01-16T00:00:00Z");
  debrid_esquecer(); debrid_definir_chave("torbox", K_TB); debrid_definir_episodio(2, 5);
  agoraFalso = 1800003600; zerar();                  // 15/01/2027 09:00 UTC, longe do H1 marcado em fora()
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &f) && nConta == 1);
  agoraFalso += 4 * 3600;
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &f) && nConta == 1);
  agoraFalso += 13 * 3600;
  assert(!debrid_resolver_cache(H1, -1, url, sizeof url, &f) && nConta == 2 && debrid_sem_plano());
  // Conta sem plano continua sendo perguntada a cada 5 min, como antes.
  agoraFalso += 301; snprintf(vencimento, sizeof vencimento, "2027-06-01T00:00:00Z");
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &f) && nConta == 3);
  OK("conta vencida: reconhecida no vencimento, e a renovacao em 5 min");
}

// O link que saiu, so o servidor; `ms` = quanto levou.
static int fuso3;
static void fuso(const char *tz) { setenv("TZ", tz, 1); tzset(); fuso3 = tz[0] == '<'; }
static const char *servidorDe(const char *a, const char *uy, const char *cl, int dUy, int dCl, long *ms) {
  static char h[200];
  char url[512]; int f; long t;
  zerar(); comServ = 1; serv[0] = a; serv[1] = uy; serv[2] = cl; servDemora[1] = dUy; servDemora[2] = dCl;
  t = agoraMs();
  assert(debrid_resolver_cache(H1, -1, url, sizeof url, &f) && !f);
  if (ms) *ms = agoraMs() - t;
  quer = fuso3 && strstr(a, ".tb-cdn.") && !strstr(a, ".latm.") ? 2 : 0;
  esperarTroca();
  assert(nTroca == quer);
  assert(!strncmp(url, "https://", 8) && strstr(url, "/dl/arquivo?token=LINKSEGREDO"));
  snprintf(h, sizeof h, "%.*s", (int)strcspn(url + 8, "/"), url + 8);
  return h;
}
static void troca(void) {
#define ERTH "nexus.erth.tb-cdn.earth"
#define SP1  "nexus-082.latm.tb-cdn.cx"
#define SP2  "nexus-268.latm.tb-cdn.cx"
#define STORE "store-022.weur.tb-cdn.st"
  char url[512], sv[32]; int pct; long ms;
  fuso("<-03>3");
  assert(!strcmp(servidorDe(SP1, SP2, SP2, 0, 0, NULL), SP1) && nLink == 1);
  assert(!strcmp(servidorDe("nexus-1.cdn", SP2, SP2, 0, 0, NULL), "nexus-1.cdn"));
  OK("troca: servidor de Sao Paulo, ou que nao e do TorBox, fica: nenhum pedido a mais");
  assert(!strcmp(servidorDe(ERTH, SP1, ERTH, 0, 0, NULL), SP1) && nLink == 1);
  assert(!strcmp(servidorDe(ERTH, ERTH, SP2, 0, 0, NULL), SP2));
  assert(!strcmp(servidorDe(STORE, NULL, SP2, 0, 0, NULL), SP2));
  assert(!strcmp(servidorDe("nexus-338.wnam.tb-cdn.io", SP1, NULL, 0, 0, NULL), SP1));
  assert(!strcmp(servidorDe(ERTH, SP1, SP2, 900, 0, &ms), SP2) && ms < 500);
  OK("troca: servidor de longe sai pelo de Sao Paulo, e vale a primeira resposta boa");
  assert(!strcmp(servidorDe(ERTH, ERTH, STORE, 0, 0, &ms), ERTH) && ms < 500);
  assert(!strcmp(servidorDe(ERTH, NULL, NULL, 0, 0, &ms), ERTH) && ms < 500);
  assert(!strcmp(servidorDe(ERTH, "nexus-9.latm.outro.example", "nexus-x.latm.tb-cdn.cx", 0, 0, NULL), ERTH));
  OK("troca: sem outro melhor fica o link que ja se tinha, sem esperar");
  assert(!strcmp(servidorDe(ERTH, SP1, ERTH, 1500, 0, NULL), SP1));
  assert(!strcmp(servidorDe(ERTH, SP1, ERTH, 3300, 0, &ms), ERTH) && ms >= 2450 && ms < 3000);
  OK("troca: resposta lenta ainda serve; a que nao vem custa no maximo 2,5 s");
  fuso("UTC0");
  assert(!strcmp(servidorDe(ERTH, SP1, SP2, 0, 0, NULL), ERTH));
  fuso("<-03>3");
  OK("troca: fora do fuso de Brasilia nao mexe");
  zerar(); comServ = 1; quer = 2; serv[0] = ERTH; serv[1] = SP1; serv[2] = NULL; servDemora[1] = servDemora[2] = 0;
  assert(debrid_tb_link(0, 77, 1, url, sizeof url) && strstr(url, "//" SP1 "/"));
  zerar(); comServ = 1; quer = 2; agoraFalso += 601;
  assert(debrid_tb_link(1, 77, 1, url, sizeof url) && strstr(url, "//" SP1 "/"));
  zerar(); comServ = 1; quer = 2;
  assert(debrid_resolver_escolhido(H1, -1, url, sizeof url, sv, sizeof sv, &pct) == 1 && strstr(url, "//" SP1 "/"));
  OK("troca: vale tambem para a lista de arquivos e para a fonte escolhida a mao");
  zerar();
}

int main(void) {
  hashes();
  debrid_definir_chave("torbox", K_TB);
  contaPronta();
  direto(); semLista(); troca(); fora(); lote(); loteEstranho(); loteNoAr(); manual(); conta();
  esperarArquivos(); esperarTroca();
  // Nada do que foi impresso leva a chave: o .sh confere a saida.
  return 0;
}

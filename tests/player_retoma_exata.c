// O VIDEO VOLTA NO SEGUNDO EM QUE PAROU (NV_RETOMA_EXATA, src/semconta.h). Fluxo real do player, do
// catalogo e do progresso gravado; so o pipeline de video e falso. Nao abre janela, rede ou TV.
#include "player.h"
#include "catalogo.h"
#include "perfis.h"
#include "progresso.h"
#include "linguas.h"
#include "dados.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int buscas, ativo, pronto, tocando;
static double posicao, duracao = 9959;
static char fonte[4096];
int video_tocar(const char *url) {
  posicao = 0; ativo = tocando = 1; pronto = 0;
  snprintf(fonte, sizeof fonte, "%s", url); return 1;
}
void video_parar(void) { ativo = pronto = tocando = 0; fonte[0] = 0; }
void video_pausar(int p) { tocando = !p; }
void video_buscar(double pos) { buscas++; posicao = pos; }
int video_pausa_confirmada(void) { return ativo && pronto && !tocando; }
int video_tocando(void) { return tocando; }
int video_pronto(void) { return pronto; }
int video_ativo(void) { return ativo; }
int video_falhou(void) { return 0; }
int video_conflito_recurso(void) { return 0; }
double video_pos(void) { return posicao; }
double video_duracao(void) { return duracao; }
const char *video_url_atual(void) { return fonte; }

static void quadro(void) { player_atualizar(.016f, SDL_GetTicks()); }
static void abrir(const char *id, const char *tipo, int pct, int t, int e) {
  CatItem c = {0};
  SDL_Delay(300);      // o fio do "Continuar assistindo" refaz a fileira depois de cada gravacao
  snprintf(c.imdb, sizeof c.imdb, "%s", id);
  snprintf(c.titulo, sizeof c.titulo, "Fixture");
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  c.progresso = pct; c.temporada = t; c.episodio = e;
  cat_definir(&c, 1);
  player_abrir(0, NULL); player_definir_episodio(t, e);
}
// Toca e devolve onde o video foi parar (-1 = nenhum seek).
static double tocar(double dur) {
  int antes = buscas;
  duracao = dur;
  player_definir_fonte("https://example.invalid/fixture.mkv");
  quadro(); assert(buscas == antes);            // antes de pronto, nada de seek
  pronto = 1; quadro(); quadro(); quadro();
  assert(buscas - antes <= 1);
  double onde = buscas > antes ? posicao : -1;
  player_encerrar();
  return onde;
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("");
  perfis_definir_ativo(1); ling_local_legenda("none");

  // 5026 s de 9959 s: o catalogo so guarda 50%, e 50% e 4979,5 s.
  assert(prog_gravar_local("tt0000001", 0, 0, 5026.0, 9959.0, -1));
  abrir("tt0000001", "movie", 50, 0, 0);
  assert(fabs(tocar(9959.0) - 5026.0) < .001);
  puts("ok filme: volta no segundo em que parou, num seek so");

  assert(prog_gravar_local("tt0000002", 0, 0, 5026.0, 9959.0, -1));
  abrir("tt0000002", "movie", 50, 0, 0);
  assert(fabs(tocar(11000.0) - 5551.36) < .1);
  puts("ok outra versao, mais comprida: a mesma fracao do titulo");

  abrir("tt0000003", "movie", 34, 0, 0);
  assert(fabs(tocar(1800.0) - 612.0) < .01);
  puts("ok sem registro nesta TV: o percentual de sempre");

  assert(prog_gravar_local("tt0000004", 0, 0, 5026.0, 9959.0, -1));
  abrir("tt0000004", "movie", 50, 0, 0); player_do_inicio(); player_definir_episodio(0, 0);
  assert(tocar(9959.0) < 0);
  puts("ok assistir do comeco nao busca");

  assert(prog_gravar_local("tt0000005", 2, 4, 1012.0, 2710.0, -1));
  abrir("tt0000005", "series", 37, 2, 4); player_definir_episodio(2, 5);
  assert(tocar(2710.0) < 0);
  assert(prog_gravar_local("tt0000006", 2, 4, 1012.0, 2710.0, -1));
  abrir("tt0000006", "series", 37, 2, 4);
  assert(fabs(tocar(2710.0) - 1012.0) < .001);
  puts("ok serie: so o episodio parado, no segundo dele");
  return 0;
}

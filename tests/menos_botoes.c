// MENOS BOTOES NA BUILD SEM CONTA (semconta.h): o player sem proporcao, sempre em "Original"; o "..."
// da pagina do titulo sem "Trocar arte" e sem "Ler sinopse"; uma legenda so, com brilho em vez de
// opacidade; Ajustes so em Painel; sem P2P; de debrid, so o TorBox; o menu sempre no alto.
// Na build normal tudo continua la. Cada -DT_* inclui o arquivo que quer ver por dentro.
#ifdef T_PLAYER
#include "text.h"
#include "gfx.h"
#include "faixas.h"
// A letra da legenda, espiada: com que transparencia e com que brilho ela sai.
static float espiaAlfa, espiaBrilho; static int espiaN, previa;
#define txt_desenhar_alpha(l, x, y, a) (espiaAlfa = (a), espiaBrilho = gfx_hdr_ui, espiaN++, (void)(l))
#define faixas_estilo_topo() previa
#include "../src/player.c"
#undef faixas_estilo_topo
#elif defined(T_DETALHE)
#include "../src/detail.c"
#elif defined(T_LEGENDA)
#include "../src/legendasui.c"
#else
#include "../src/ajustes.c"
#include "p2p.h"
#endif
#include <stdio.h>
#include <string.h>

static int falhas;
#define CHECK(c, nome) do { int ok_ = (c); printf("%s  %s\n", ok_ ? "ok" : "FALHOU", nome); falhas += !ok_; } while (0)

#ifdef T_PLAYER
static int temBotao(int id) {
  PlrAcao a[PLR_NBTNS]; int n = transporteAcoes(a), r = 0;
  for (int i = 0; i < n; i++) r |= a[i].id == id;
  return r;
}
static void tecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; player_evento(&e);
}
#endif

#ifdef T_LEGENDA
static int linhaDoTipo(LuiTipo t) { int r = 0; for (int i = 0; i < nLinhasV; i++) r += linhas[i].tipo == t; return r; }
static int linhaDoSlot(int s) { int r = 0; for (int i = 0; i < nLinhasV; i++) r += linhas[i].slot == s; return r; }
static void aperta(SDL_Keycode k, int longo) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; legendasui_evento(&e);
  if (longo) { SDL_Delay(NV_HOLD_MS + 30); legendasui_atualizar(0.016f); }
  e.type = SDL_KEYUP; legendasui_evento(&e);
}
#endif
#ifdef T_AJUSTES
static int naTela(int op) { for (int i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) return ajOpcaoDisponivel(op) && !foraDestaPlataforma(op); return 0; }
#endif

int main(void) {
  static CatItem v[1];
  CatFileira f[1];
  SDL_Init(0);
  memset(v, 0, sizeof v); memset(f, 0, sizeof f);
  snprintf(v[0].imdb, sizeof v[0].imdb, "tt1160419");
  snprintf(v[0].titulo, sizeof v[0].titulo, "Dune");
  snprintf(v[0].tipo, sizeof v[0].tipo, "movie");
  snprintf(v[0].sinopse, sizeof v[0].sinopse, "Um texto qualquer.");
  snprintf(f[0].chave, sizeof f[0].chave, "populares"); f[0].n = 1;
  cat_definir_tudo(v, 1, f, 1);
#ifdef T_PLAYER
  snprintf(dirPrefs, sizeof dirPrefs, "%s", getenv("NUVIO_DADOS"));
  { FILE *p = fopen(prefsArquivo(), "w");      // o que a TV ja tinha gravado
    if (!p) { puts("FALHOU  gravar o arquivo do player"); return 1; }
    fprintf(p, "aspecto %d\n", PLR_ASP_ESTICAR); fclose(p); }
  player_abrir(0, NULL);
  CHECK(temBotao(PLR_ASPECTO) == !NV_SEM_PROPORCAO, "o botao de proporcao");
  CHECK(temBotao(PLR_CC) && temBotao(PLR_AUDIO) && temBotao(PLR_FONTES), "os outros botoes ficam");
  CHECK(player_aspecto() == (NV_SEM_PROPORCAO ? PLR_ASP_ORIGINAL : PLR_ASP_ESTICAR), "o modo gravado antes");
  { int antes = player_aspecto();
    tecla(SDLK_0);
    CHECK((player_aspecto() == antes && !toastAte) == NV_SEM_PROPORCAO, "a tecla 0"); }
  player_aspecto_definir(PLR_ASP_ZOOM_CINEMA);
  CHECK((player_aspecto() == PLR_ASP_ORIGINAL) == NV_SEM_PROPORCAO, "nada tira do Original");
  botao = PLR_PLAY;                            // o foco anda por todos e nao para num que nao existe
  { int passou = 0;
    for (int i = 0; i < PLR_NBTNS * 2; i++) { transporteMover(1); passou |= botao == PLR_ASPECTO; }
    CHECK(passou == !NV_SEM_PROPORCAO, "o foco"); }
  for (int nivel = 0; nivel < 4; nivel++) {    // a folha de legendas aberta mostra uma fala de exemplo
    static const float N[4] = { 1, .75f, .5f, .25f };
    char nome[40]; snprintf(nome, sizeof nome, "a letra no nivel %d", nivel);
    previa = 1; entrada = 1; gfx_hdr_ui = 1; gfx_osd_mult = .6f; espiaN = 0; espiaAlfa = espiaBrilho = -1;
    legEstilo.opacidade = nivel;
    desenharLegendaExterna();
    CHECK(espiaN && fabsf(espiaAlfa - (NV_LEG_BRILHO ? 1 : N[nivel])) < .001f &&
          fabsf(espiaBrilho - (NV_LEG_BRILHO ? N[nivel] : 1)) < .001f && gfx_hdr_ui == 1 && gfx_osd_mult == .6f, nome);
  }
#elif defined(T_LEGENDA)
  ling_local_legenda("pt"); ling_local_legenda2("en");
  CHECK(!ling_legenda2()[0] == NV_SEM_LEG2, "o idioma da segunda");
  legendasui_abrir();
  mais = 1; montarLinhas();
  CHECK(linhaDoTipo(LR_ALVO) == !NV_SEM_LEG2, "\"Usar como\" na lista inteira");
  CHECK(linhaDoTipo(LR_ATRASO) == 1 && linhaDoTipo(LR_NENHUMA) == 1, "Atraso e Desligada ficam");
  aperta(SDLK_RIGHT, 0); montarLinhas();       // na build normal a seta passa para a secundaria
  CHECK(!NV_SEM_LEG2 || !linhaDoSlot(1), "nenhuma linha da segunda");
  CHECK(linhas[LU_PRIMEIRA - 1].tipo == LR_NENHUMA, "a lista comeca depois de Desligada");
  { LuiLinha l = { .tipo = LR_CAND }, nada = { .tipo = LR_NENHUMA };
    CHECK(temMenu(&l) && temMenu(&nada) == !NV_SEM_LEG2, "segurar OK"); }
  memset(&menuCand, 0, sizeof menuCand); snprintf(menuCand.id, sizeof menuCand.id, "x");
  menu = 1; menuFoco = 0; menuTipo = LR_CAND;
  { int passou = 0;
    for (int i = 0; i < 4; i++) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_DOWN; legendasui_evento(&e); passou |= menuFoco == 1; }
    CHECK(passou == !NV_SEM_LEG2 && menuFoco == 2, "o menu do segurar OK"); }
#elif defined(T_AJUSTES)
  // O que a TV ja tinha gravado antes, ao contrario do que esta build faz.
  valor[AJ_LAYOUT_AJUSTES] = 1; valor[AJ_MENU_TOPO] = 0; valor[AJ_P2P_LIGADO] = 0; valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_MODERNA;
  snprintf(p2pEndereco, sizeof p2pEndereco, "http://192.0.2.1:11470");
  CHECK(ajustes_layout_lista() == !NV_SEM_LISTA, "Ajustes em lista");
  CHECK(aj2TopoVisivel(AJ2_T_LAYOUT) == !NV_SEM_LISTA, "a pilula Painel | Lista");
  CHECK(ajustes_menu_topo() == NV_SO_NO_TOPO, "o menu no alto");
  CHECK(ajustes_p2p_ligado() == !NV_SEM_P2P && p2p_ativo() == !NV_SEM_P2P, "P2P");
  { static const int SAI[] = { AJ_LEG_LINGUA2, AJ_LEG2_TAMANHO, AJ_LEG2_RESTAURAR, AJ_LEG2_POS, AJ_LAYOUT_AJUSTES, AJ_P2P_LIGADO, AJ_P2P_URL,
      AJ_DEBRID_RD, AJ_DEBRID_PM, AJ_DEBRID_AD, AJ_DEBRID_RD_TESTAR, AJ_MENU_TOPO, AJ_RAIL, AJ_RAIL_MODERNA };
    static const int FICA[] = { AJ_LEG_LINGUA, AJ_LEG1_OPACIDADE, AJ_LEG1_RESTAURAR, AJ_LEG1_COR_BORDA, AJ_DEBRID_TB, AJ_DEBRID_TB_TESTAR,
      AJ_TAMANHO_AJUSTES, AJ_MENU_AGENDA, AJ_FALHA_PROVEDOR_ORDEM };
    int s = 0, f = 0;
    for (unsigned i = 0; i < sizeof SAI / sizeof *SAI; i++) s += naTela(SAI[i]);
    for (unsigned i = 0; i < sizeof FICA / sizeof *FICA; i++) f += naTela(FICA[i]);
    CHECK(NV_LOCAL ? !s : s == (int)(sizeof SAI / sizeof *SAI), "as opcoes que saem");
    CHECK(f == (int)(sizeof FICA / sizeof *FICA), "as que ficam"); }
  CHECK(!strcmp(rotuloOpcao(AJ_LEG1_OPACIDADE), NV_LEG_BRILHO ? "Brilho" : "Opacidade"), "o nome do brilho");
  debrid_definir_chave_local("realdebrid", "chave-de-teste-rd");
  CHECK(debrid_ativo() == !NV_SO_TORBOX && !debrid_origem("realdebrid") == NV_SO_TORBOX, "chave de outro debrid");
  debrid_definir_chave_local("torbox", "chave-de-teste-tb");
  CHECK(debrid_ativo() && debrid_servico_disponivel(DEBRID_TB) && debrid_origem("torbox") == 2, "a do TorBox");
  if (NV_SO_TORBOX) {
    focoOp = AJ_FALHA_PROVEDOR_ORDEM; faAbrir(1); faAbrirLimite(0);
    CHECK(uxEditor && uxOp == AJ_FALHA_TB_LIMITE && !frAberta, "o limite do TorBox abre direto"); uxCancelar();
  }
  frAberta = 4; faMontar();
  CHECK(faN == (NV_SO_TORBOX ? 1 : 4) && (!NV_SO_TORBOX || faItem[0].servico == DEBRID_TB), "a folha de limites");
#else
  { int d[DMAIS_N];
    idx = 0; maisDisponiveis(d);
    CHECK(d[DMAIS_ARTE] == !NV_SEM_ARTE, "Trocar arte");
    CHECK(d[DMAIS_SINOPSE] == !NV_SEM_SINOPSE, "Ler sinopse");
    if (NV_SEM_ARTE) CHECK(temMais() == (temTrailer() || temRecomendar()), "sem nada dentro, o \"...\" some"); }
#endif
  return falhas != 0;
}

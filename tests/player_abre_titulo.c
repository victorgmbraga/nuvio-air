// O PROXIMO EPISODIO ABRE O MESMO TITULO (player_abrir_titulo). MEDIDO na S95D em 02/01/2027: Black
// Clover tocando, botao "proximo", e abriu o Dune. Fechar o player manda um fio refazer o "Continuar
// assistindo"; ele reordena o catalogo entre a conta do indice e a copia que player_abrir faz.
// Aqui um fio troca os dois titulos de lugar sem parar enquanto o player abre e fecha.
#include "../src/player.c"          // itemFixo: o titulo que o player guarda
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

static atomic_int parar, trocas;
static int falhas;
#define CHECK(c, nome) do { int ok_ = (c); printf("%s  %s\n", ok_ ? "ok" : "FALHOU", nome); falhas += !ok_; } while (0)

static CatItem umItem(const char *imdb, const char *titulo, const char *tipo) {
  CatItem c;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "%s", imdb);
  snprintf(c.titulo, sizeof c.titulo, "%s", titulo);
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  return c;
}
static void *embaralhar(void *u) {
  CatItem *v = u, w[3];
  for (int k = 0; !atomic_load(&parar); k++) {
    for (int i = 0; i < 3; i++) w[i] = v[(i + k) % 3];
    cat_trocar_continuar(w, 3);
    atomic_fetch_add(&trocas, 1);
  }
  return NULL;
}
static const char *tituloAberto(void) { return temFixo ? itemFixo.titulo : ""; }

int main(void) {
  static CatItem v[4];
  CatFileira f[2];
  pthread_t fio;
  int velho = 0, novo = 0, i;
  SDL_Init(0);
  v[0] = umItem("tt7441658", "Black Clover", "series");
  v[1] = umItem("tt1160419", "Dune", "movie");
  v[2] = umItem("tt33043892", "Dexter", "series");
  v[3] = umItem("tt0000005", "Outro", "movie");
  memset(f, 0, sizeof f);
  snprintf(f[0].chave, sizeof f[0].chave, "continue_watching"); f[0].n = 3;
  snprintf(f[1].chave, sizeof f[1].chave, "populares"); f[1].ini = 3; f[1].n = 1;
  cat_definir_tudo(v, 4, f, 2);

  // O caso medido, sem corrida: o indice 0 ja e de outro quando o player abre.
  player_abrir(0, NULL); player_definir_episodio(1, 3);
  { CatItem w[3] = { v[1], v[2], v[0] }; cat_trocar_continuar(w, 3); }
  player_abrir_titulo(0, "tt7441658");
  CHECK(!strcmp(tituloAberto(), "Black Clover"), "indice velho: abre o titulo pedido");
  CHECK(player_indice() == 2, "indice velho: o player acha o lugar novo");

  // Saiu do catalogo ao fechar (ultimo episodio visto): a copia do player vale.
  { CatItem w[2] = { v[1], v[2] }; cat_trocar_continuar(w, 2); }
  player_abrir_titulo(0, "tt7441658");
  CHECK(!strcmp(tituloAberto(), "Black Clover"), "fora do catalogo: abre a copia que o player tinha");
  CHECK(player_indice() >= 0 && !strcmp(cat_item(player_indice())->imdb, "tt7441658"), "fora do catalogo: o titulo volta a ele");

  player_abrir_titulo(1, "");
  CHECK(tituloAberto()[0] != 0, "sem imdb: abre o do indice, como sempre");

  cat_definir_tudo(v, 4, f, 2);
  player_abrir_titulo(0, "tt7441658");
  pthread_create(&fio, NULL, embaralhar, v);
  for (i = 0; i < 400; i++) {
    player_abrir(cat_indice_vivo(player_indice(), "tt7441658"), NULL);
    velho += strcmp(tituloAberto(), "Black Clover") != 0;
    player_abrir_titulo(player_indice(), "tt7441658");
    novo += strcmp(tituloAberto(), "Black Clover") != 0;
  }
  atomic_store(&parar, 1); pthread_join(fio, NULL);
  printf("    %d aberturas, %d trocas de ordem: titulo errado pelo indice %d, pelo imdb %d\n", i, (int)trocas, velho, novo);
  CHECK(trocas > 50 && !novo, "com o catalogo mudando o tempo todo: sempre o titulo pedido");
  return falhas != 0;
}

#include "player.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void) {
  assert(player_regra_retomada_inicial(612.345, 1800, 34, 90) == 612.345);
  assert(player_regra_retomada_inicial(1224, 3600, 34, 90) == 1224);
  assert(!player_regra_retomada_inicial(0, 1800, 34, 90));
  assert(!player_regra_retomada_inicial(612, 0, 34, 90));
  assert(!player_regra_retomada_inicial(612, 1, 34, 90));
  assert(!player_regra_retomada_inicial(612, 1800, 50, 90));
  assert(!player_regra_retomada_inicial(1620, 1800, 90, 90));
  assert(!player_regra_retomada_inicial(1800, 1800, 89, 90));
  assert(!player_regra_retomada_inicial(1801, 1800, 89, 90));
  assert(!player_regra_retomada_inicial(-1, 1800, 34, 90));
  assert(!player_regra_retomada_inicial(NAN, 1800, 34, 90));
  assert(!player_regra_retomada_inicial(612, INFINITY, 34, 90));
  assert(!player_regra_retomada_inicial(INFINITY, 1800, 34, 90));
  assert(!player_regra_retomada_inicial(2147484, 5000000, 43, 90));
  puts("retomada regra: PASS (posicao exata, duracao, percentual e limites)");
#if NV_RETOMA_EXATA
  // A mesma fonte, ou outra da mesma duracao: no segundo em que parou, e nao no comeco do ponto
  // percentual (Dune: 26 s antes; Cliff Booth: 56 s antes, medido na TV em 01/01/2027).
  assert(player_regra_ponto_retomada(5026.0, 9959.0, 9959.0, 50) == 5026.0);
  assert(player_regra_ponto_retomada(612.345, 1800, 1817, 34) == 612.345);
  // Outra versao do titulo: a mesma fracao, sem o arredondamento do percentual inteiro.
  assert(fabs(player_regra_ponto_retomada(5026.0, 9959.0, 11000.0, 50) - 5551.36) < 0.1);
  assert(fabs(player_regra_ponto_retomada(3600, 7200, 6912, 50) - 3456) < 0.1);   // 24 -> 25 quadros/s
  assert(player_regra_ponto_retomada(1795, 1800, 1790, 99) < 1790);               // nunca depois do fim
  // Sem o segundo guardado (ou sem a duracao dele), o percentual de sempre.
  assert(player_regra_ponto_retomada(0, 9959.0, 10000, 50) == 5000);
  assert(player_regra_ponto_retomada(5026, 0, 10000, 50) == 5000);
  assert(player_regra_ponto_retomada(NAN, 9959, 10000, 50) == 5000);
  puts("retomada regra: PASS (o segundo em que parou, na build sem conta)");
#endif
}

#!/bin/bash
# REPOUSO (src/repouso.h): com a tela parada o laco desenha um quadro a cada 83 ms, e
# nenhum medidor le isso como lentidao. So existe na build sem conta (NV_REPOUSO).
#   bash tests/repouso.sh
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# O arredondamento de verdade, recortado de gfx.c.
{ echo 'static unsigned digital = 2166136261u;'
  grep '^static void dig(unsigned v)' src/gfx.c
  sed -n '/^static void digF(/,/^}/p' src/gfx.c; } > "$tmp/digital.inc"
cat > "$tmp/check.c" <<'C'
#include "repouso.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
typedef float GLfloat;
#include "digital.inc"

static unsigned numero(float v) { digital = 2166136261u; digF(&v, 1); return digital; }

// `n` quadros iguais de `ms`; devolve em que ms o repouso foi liberado (0 = nunca).
static unsigned libera(Repouso *r, unsigned t, double ms, int n) {
  double agora = t;
  int i;
  for (i = 0; i < n; i++, agora += ms)
    if (repouso_quadro(r, (unsigned)agora, 7, 0, ms, REPOUSO_FLUIDO_MS)) return (unsigned)agora;
  return 0;
}

int main(void) {
  const double Q60 = 1000.0 / 60.0;
  Repouso r = {0};
  unsigned t;
  int i;

  // Parado a 60 Hz e a 50 Hz: descansa 1,5 s depois do ultimo quadro diferente.
  assert(!repouso_quadro(&r, 1000, 7, 0, Q60, REPOUSO_FLUIDO_MS));   // numero novo
  t = libera(&r, 1016, Q60, 600);
  assert(t >= 2500 && t < 2520);
  r = (Repouso){0}; repouso_quadro(&r, 1000, 7, 0, 20.0, REPOUSO_FLUIDO_MS);
  t = libera(&r, 1020, 20.0, 600);
  assert(t >= 2500 && t < 2525);
  // 30 quadros por segundo com a tela parada: nunca, e a escada de efeitos ve tudo.
  r = (Repouso){0}; repouso_quadro(&r, 1000, 7, 0, 33.3, REPOUSO_FLUIDO_MS);
  assert(!libera(&r, 1033, 33.3, 600));
  // Um tranco no meio so atrasa: a media volta e ele descansa.
  r = (Repouso){0}; repouso_quadro(&r, 1000, 7, 0, Q60, REPOUSO_FLUIDO_MS);
  repouso_quadro(&r, 1016, 7, 0, 900.0, REPOUSO_FLUIDO_MS);
  t = libera(&r, 1916, Q60, 600);
  assert(t > 2520 && t < 6000);

  // Numero novo, textura ou texto novo, evento: recomeca do zero.
  r = (Repouso){0}; repouso_quadro(&r, 1000, 7, 0, Q60, REPOUSO_FLUIDO_MS);
  assert(libera(&r, 1016, Q60, 600));
  r.parado = 1;
  assert(!repouso_quadro(&r, 5000, 8, 0, Q60, REPOUSO_FLUIDO_MS) && !r.parado && !r.n);
  assert(!repouso_quadro(&r, 5016, 8, 1, Q60, REPOUSO_FLUIDO_MS) && r.desde == 5016);
  r.parado = 1; repouso_acorda(&r, 6000);
  assert(!r.parado && r.desde == 6000 && !repouso_falta(&r, 6001));

  // COBERTO PELO PROTETOR DE TELA DA TV o app cai para 19 por segundo. Quem ja passou no
  // teste volta a descansar depois que o minuto do relogio o acorda...
  r = (Repouso){0}; repouso_quadro(&r, 1000, 7, 0, Q60, REPOUSO_FLUIDO_MS);
  assert(libera(&r, 1016, Q60, 600) && r.fluido);
  assert(!repouso_quadro(&r, 60000, 8, 0, -1.0, REPOUSO_FLUIDO_MS) && r.fluido);
  assert(!repouso_quadro(&r, 60052, 7, 0, 52.0, REPOUSO_FLUIDO_MS));
  t = libera(&r, 60104, 52.0, 600);
  assert(t >= 61552 && t < 61660);
  // ...e a tecla seguinte mede a TV de novo: lenta com a pessoa na frente, nao descansa.
  r.parado = 1; repouso_evento(&r, 70000);
  assert(!r.parado && !r.fluido && r.desde == 70000);
  assert(!libera(&r, 70052, 52.0, 600));

  // A espera: so em repouso, conta do comeco do ultimo quadro, e nunca passa de 83 ms.
  r = (Repouso){0}; r.desenhou = 1000;
  assert(repouso_falta(&r, 1010) == 0);
  r.parado = 1;
  assert(repouso_falta(&r, 1000) == REPOUSO_MS && repouso_falta(&r, 1010) == REPOUSO_MS - 10);
  assert(repouso_falta(&r, 1000 + REPOUSO_MS) == 0 && repouso_falta(&r, 9000) == 0);
  r.desenhou = 0xfffffff0u;   // o relogio de 32 bits vira sem prender nem soltar a tela
  assert(repouso_falta(&r, 4) == REPOUSO_MS - 20 && repouso_falta(&r, 200) == 0);

  // O FPS DA JANELA. Tres segundos descansando a 12 por segundo valem os 60 de antes.
  r = (Repouso){0}; repouso_quadro(&r, 1000, 7, 0, Q60, REPOUSO_FLUIDO_MS);
  assert(libera(&r, 1016, Q60, 600));
  { double vale = 0, ms = 0; int quadros = 0;
    for (i = 0; i < 36; i++) {
      double dt = 3000.0 / 36.0;
      quadros++; ms += dt; vale += repouso_vale(&r, dt) - 1.0;
      assert(repouso_quadro(&r, 5000u + (unsigned)ms, 7, 0, -1.0, REPOUSO_FLUIDO_MS));
    }
    assert(fabs((quadros + vale) * 1000.0 / ms - 60.0) < 0.5); }
  r = (Repouso){0};
  assert(repouso_vale(&r, 83.0) == 1.0);   // sem medida: um quadro e um quadro

  // A IMPRESSAO DIGITAL. O ultimo bit de uma mola que ja chegou nao e tela nova...
  assert(numero(510.5502f) == numero(nextafterf(510.5502f, 600.0f)));
  assert(numero(1.0f) == numero(nextafterf(1.0f, 0.0f)) && numero(1.0f) == numero(nextafterf(1.0f, 2.0f)));
  assert(numero(-440.0f) == numero(nextafterf(-440.0f, 0.0f)));
  assert(numero(0.0f) == numero(-0.0f) && numero(0.0f) == numero(3e-9f) && numero(0.0f) == numero(-1e-20f));
  // ...mas um pixel, um tom de cor e um sinal trocado sao.
  assert(numero(1760.0f) != numero(1761.0f) && numero(1760.0f) != numero(1760.5f));
  assert(numero(0.5f) != numero(0.5f + 1.0f / 255.0f) && numero(0.0f) != numero(1.0f / 255.0f));
  assert(numero(12.0f) != numero(-12.0f));
  // Uma mola de verdade chegando a 104: acorda enquanto anda e para de acordar.
  { float x = 0.0f, v = 0.0f; unsigned ant = 0; int ultimo = 0;
    for (i = 1; i < 2000; i++) {
      float dt = i % 120 ? 1.0f / 60.0f : 0.083f;   // com um quadro de repouso no meio
      unsigned n;
      v += (81.0f * (104.0f - x) - 18.0f * v) * dt; x += v * dt;
      n = numero(x); if (n != ant) ultimo = i; ant = n;
    }
    assert(ultimo > 30 && ultimo < 180); }
  puts("PASS: repouso, FPS da janela e impressao digital");
  return 0;
}
C
cc -std=gnu99 -Wall -Wextra -Werror -Isrc -I"$tmp" "$tmp/check.c" -o "$tmp/check" -lm
"$tmp/check"
python3 - <<'PY'
import re
from pathlib import Path
m = Path('src/main.c').read_text()
g = Path('src/gfx.c').read_text()
s = Path('src/semconta.h').read_text()
assert re.search(r'#define NV_REPOUSO\s+NV_LOCAL', s)          # so na build sem conta
# Um quadro que esperou nao e jank, nem pior quadro, nem medida da escada de efeitos.
assert 'if (nvPrimeiroQuadroFeito && !descansou) {' in m
assert 'if (!descansou) gpun_medir(' in m
assert 'swapInt.ult = 0.0;' in m
assert 'descansou ? -1.0 : dtms, repousoLimite) &&' in m
# A tecla zera tambem a medida da TV; um quadro diferente, so a contagem.
assert 'if (ultEntrada == frameStarted) repouso_evento(&repouso, frameStarted);' in m
# Um FPS so, com a espera descontada, para todos os leitores.
assert m.count('(quadros + repousoVale) * 1000.0') == 1
assert not re.search(r'[^)]\bquadros \* 1000\.0', m)
# O numero so vale se todo desenho passa por gfx.c, e todo uniform por ele.
for f in Path('src').rglob('*.c'):
    if f.name != 'gfx.c':
        assert not re.search(r'\bglDraw(Arrays|Elements)\s*\(', f.read_text(errors='replace')), f
corpo = g[g.index('#define glDrawArrays'):]
for nome in set(re.findall(r'\b(glUniform\w+|glDraw\w+|glBindTexture|glUseProgram|glScissor)\s*\(', corpo)):
    assert re.search(r'#define %s\s+d\w+' % nome, g), nome
# O quadro seguinte de um GIF usa a mesma textura: quem avisa e gfx_vidro_sujar.
assert 'dig(++vezes)' in g and 'gfx_vidro_sujar();' in Path('src/gif.c').read_text()
print('PASS: laco, medidores e cobertura da impressao digital')
PY

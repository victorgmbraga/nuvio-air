#!/bin/bash
# JPEG e WebP no .tpk sem dlopen, e as outras decisoes desta build que so existem no fonte.
# Ver tests/imagens_tpk.c.
#   bash tests/imagens_tpk.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-imagens.XXXXXX")
trap 'rm -rf "$work"' EXIT
cc tests/imagens_tpk.c src/webp.c src/jpegrapido.c -std=gnu11 -O1 -g -Isrc -DNV_TPK \
  $(pkg-config --cflags --libs sdl2 SDL2_image libwebp) -ljpeg -lpthread -o "$work/test"
"$work/test"
python3 - <<'PY'
import re
from pathlib import Path
le = lambda p: Path(p).read_text()
# As duas .so (6+ e 4/5) e a do emulador ligam a libjpeg; quem falta no cache manda refazer.
assert le('tools/tpk.sh').count('-lsharpyuv -ljpeg') == 2
assert le('tools/tpk/x64.sh').count('-lsharpyuv -ljpeg') == 1
for p in ('tools/tpk.sh', 'tools/tpk/x64.sh'):
    assert 'prefix/lib/libjpeg.a' in le(p) and 'libjpeg-turbo-2.1.5.1.tar.gz' in le(p)
assert '#define THREAD_LOCAL\n' in le('tools/tpk/deps.sh')      # a .so do 4/5 nao pode ter TLS
# Sem o canal do projeto original, e com o destaque parado sob o protetor de tela da TV.
s = le('src/semconta.h')
assert re.search(r'#define NV_SEM_CANAL\s+NV_LOCAL', s) and re.search(r'#define NV_PAUSA_COBERTO\s+NV_LOCAL', s)
assert 'if (!NV_SEM_CANAL && agora >= canalProximo && !canalVivo)' in le('src/avisos.c')
assert 'if (tpk_coberto()) heroTrocaEm = agora + NV_HERO_INTERVALO_MS;' in le('src/home.c')
h = le('tizen-tpk/Program.cs')
assert 'if (JanelaUnica) { try { nv_tpk_foco(e.FocusGained ? 1 : 0); }' in h
assert 'if (apertou) { semFoco = 0;' in le('src/tpk.c')         # a tecla solta o destaque
print('PASS: ligacao das bibliotecas, canal de avisos e pausa do destaque')
PY

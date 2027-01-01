#!/bin/bash
# UM QUADRO POR ATUALIZACAO DA TELA (src/passotela.h). Leva uns 35 s: mede tempo de verdade.
# Mede milissegundos: rode sozinho, sem compilar nada ao mesmo tempo.
#   bash tests/passotela.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-passo.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir "$work/lib"
cc -shared -fPIC -O1 -Wall -Wextra tests/passotela_tdm.c -o "$work/lib/libtdm-client.so.0" -lpthread
cc -std=gnu11 -O1 -g -Wall -Wextra -Werror -DNV_TPK -Isrc tests/passotela.c src/passotela.c -o "$work/test" -ldl -lpthread -lm
"$work/test" sem
LD_LIBRARY_PATH="$work/lib" "$work/test"
python3 - <<'PY'
import re
from pathlib import Path
le = lambda p: Path(p).read_text()
assert re.search(r'#define NV_PASSO_TELA\s+NV_LOCAL', le('src/semconta.h'))           # so na build sem conta
assert 'if (JanelaUnica) { try { nv_tpk_passo_tela(); }' in le('tizen-tpk/Program.cs')   # so com GLView
assert 'if (!passoTela) return quadro();' in le('src/tpk.c')
assert 'if (JanelaUnica) VigiaTaxa(arq);' in le('tizen-tpk/Program.cs')
# O clipe mudo: a trilha de video tem escala 30000 e passo 1001 (29,97). Com 25 a tela cai para 50 Hz.
import struct
d = Path('tizen-tpk/silencio.mp4').read_bytes()
i = d.index(b'vide')                                   # hdlr da trilha de video
j = d.rindex(b'mdhd', 0, i); k = d.index(b'stts', i)
escala = struct.unpack('>I', d[j + 16:j + 20])[0]
n, qtd, passo = struct.unpack('>III', d[k + 8:k + 20])
assert n == 1 and abs(escala / passo - 29.97) < 0.01, (escala, n, passo)
print('PASS: ligado so no GLView da build sem conta')
PY

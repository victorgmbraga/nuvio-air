#!/bin/bash
# Programas de desenho guardados em disco (src/efeitodisco.h). Nao precisa de janela.
#   bash tests/efeitodisco.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-efdisco.XXXXXX")
trap 'rm -rf "$work"' EXIT
gl=(); [[ "$(uname -s)" == Darwin ]] || gl=(-DNV_LINUX_DESKTOP)
cc -std=gnu11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined "${gl[@]}" -Isrc tests/efeitodisco.c src/efeitodisco.c -o "$work/test" -lpthread
"$work/test" "$work" > "$work/saida" || { cat "$work/saida"; exit 1; }
tail -1 "$work/saida"
python3 - <<'PY'
import re
from pathlib import Path
le = lambda p: Path(p).read_text()
assert re.search(r'#define NV_EFEITO_DISCO\s+NV_LOCAL', le('src/semconta.h'))   # so na build sem conta
m = le('src/main.c')
assert m.index('gfx_efeitos_disco(ef, !avisos_sessao_anterior_caiu())') < m.index('if (!gfx_iniciar())')
assert m.index('avisos_iniciar();   //') < m.index('gfx_efeitos_disco(')        # ja se sabe se a anterior caiu
print('PASS: ligado so na build sem conta, e uma queda recomeca do zero')
PY

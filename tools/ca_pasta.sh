#!/bin/bash
# AS RAIZES DE CERTIFICADO, UMA POR ARQUIVO (rede_ca_pasta, src/rede.h): o pacote da Mozilla dividido, cada
# certificado com o nome que o OpenSSL procura (<hash do dono>.0, .1 se dois donos dao o mesmo).
#
# POR QUE. Com o arquivo unico a libcurl le as 121 raizes na primeira conexao de cada fio e as guarda na
# memoria dele; com a pasta, abre so a do site. Sao certificados publicos, os mesmos do arquivo.
# Sem openssl na maquina nao ha como dar os nomes: a pasta nao e criada e o app segue no arquivo unico.
#   bash tools/ca_pasta.sh <pacote.pem> <pasta>
set -euo pipefail
pem=$1; pasta=$2
if ! command -v openssl >/dev/null; then echo "ca_pasta.sh: sem openssl, o app usa o arquivo unico" >&2; exit 0; fi
rm -rf "$pasta"; mkdir -p "$pasta"
awk -v d="$pasta" '/-----BEGIN CERTIFICATE-----/ { n++; f = d "/" n ".pem"; on = 1 }
  on { print > f } /-----END CERTIFICATE-----/ { on = 0; close(f) }' "$pem"
for f in "$pasta"/*.pem; do
  h=$(openssl x509 -noout -subject_hash -in "$f"); i=0
  while [ -e "$pasta/$h.$i" ]; do i=$((i + 1)); done
  mv "$f" "$pasta/$h.$i"
done
echo "ca_pasta.sh: $(find "$pasta" -type f | wc -l | tr -d ' ') raizes em $pasta" >&2

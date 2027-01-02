#!/bin/bash
# A conferencia do certificado da build sem conta (src/tlsconf.h, NV_TLS_CONFERE): a quem ela vale, a
# pasta de raizes que vai no pacote, e rede.c com uma libcurl de verdade contra um servidor local com
# certificado bom, autoassinado e de outro nome. Sem internet.
#   bash tests/tlsconf.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tlsconf.XXXXXX"); srv=""
trap '[ -z "$srv" ] || kill "$srv" 2>/dev/null || true; rm -rf "$work"' EXIT
pem=deploy/app/art/discord-ca.pem
libs=(-rdynamic -pthread); [ "$(uname -s)" = Darwin ] || libs+=(-ldl)
cc -O1 -g -std=gnu11 -Wall -Wextra -Werror -DNV_SEM_CONTA -Isrc tests/tlsconf.c src/tlsconf.c src/rede.c src/redeurl.c "${libs[@]}" -o "$work/teste"
data=$(python3 -c "import re,calendar,time;print(calendar.timegm(time.strptime(re.search(r'as of: (.*) GMT',open('$pem').read()).group(1),'%a %b %d %H:%M:%S %Y')))")
"$work/teste" regras "$data"

# A pasta: todas as raizes do pacote, cada uma achada pelo nome que o OpenSSL calcula.
bash tools/ca_pasta.sh "$pem" "$work/todas" 2>/dev/null
n=$(grep -c 'BEGIN CERTIFICATE' "$pem")
[ "$(find "$work/todas" -type f | wc -l | tr -d ' ')" = "$n" ]
find "$work/todas" -type f -print0 | xargs -0 -n 1 -P 4 openssl verify -no_check_time -CApath "$work/todas" > "$work/verifica" 2>&1 || { tail -5 "$work/verifica"; exit 1; }
[ "$(grep -c ': OK$' "$work/verifica")" = "$n" ]
echo "PASS: pasta com as $n raizes"

if [ "$(uname -s)" != Darwin ]; then   # no Mac o teste nao consegue trocar o DNS da libcurl
  cd "$work"
  {
    openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:prime256v1 -nodes -days 2 -subj "/CN=Raiz de teste" -addext basicConstraints=critical,CA:TRUE -keyout raiz.key -out raiz.pem
    for nome in site outro; do
      openssl req -newkey ec -pkeyopt ec_paramgen_curve:prime256v1 -nodes -subj "/CN=$nome.teste" -keyout $nome.key -out $nome.csr
      printf 'subjectAltName=DNS:%s.teste\n' $nome > $nome.ext
      openssl x509 -req -in $nome.csr -CA raiz.pem -CAkey raiz.key -CAcreateserial -days 2 -extfile $nome.ext -out $nome.pem
    done
    openssl req -x509 -newkey ec -pkeyopt ec_paramgen_curve:prime256v1 -nodes -days 2 -subj "/CN=site.teste" -addext subjectAltName=DNS:site.teste -keyout proprio.key -out proprio.pem
  } > certificados.log 2>&1
  bash "$OLDPWD/tools/ca_pasta.sh" raiz.pem raizes 2>/dev/null
  python3 - portas <<'PY' &
import http.server,ssl,sys,threading
class H(http.server.BaseHTTPRequestHandler):
    protocol_version='HTTP/1.1'
    def log_message(self,*a): pass
    def do_POST(self): self.rfile.read(int(self.headers.get('Content-Length',0))); self.do_GET()
    def do_GET(self):
        vai=self.path.startswith('/vai/')
        self.send_response(302 if vai else 200)
        if vai: self.send_header('Location','https://site.teste:%s/ok'%self.path[5:])
        self.send_header('Content-Length','2'); self.end_headers(); self.wfile.write(b'ok')
portas=[]
for nome in ('site','proprio','outro'):
    s=http.server.ThreadingHTTPServer(('127.0.0.1',0),H); s.handle_error=lambda *a: None
    c=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain(nome+'.pem',nome+'.key')
    s.socket=c.wrap_socket(s.socket,server_side=True,do_handshake_on_connect=False); portas.append(str(s.server_address[1]))
    threading.Thread(target=s.serve_forever,daemon=True).start()
open(sys.argv[1]+'.novo','w').write(' '.join(portas))
import os; os.rename(sys.argv[1]+'.novo',sys.argv[1]); threading.Event().wait()
PY
  srv=$!
  for _ in $(seq 100); do [ -s portas ] && break; sleep 0.1; done
  # shellcheck disable=SC2046
  ./teste rede $(cat portas) raiz.pem raizes > saida || { cat saida; exit 1; }
  grep -q 'certificado recusado: https://site.teste:[0-9]* (autoassinado)' saida
  grep -q 'certificado recusado: https://site.teste:[0-9]* (feito para outro nome)' saida
  [ "$(grep -c 'relogio da TV atrasado' saida)" = 1 ]
  tail -1 saida
  cd "$OLDPWD"
fi
python3 - <<'PY'
import re
from pathlib import Path
le = lambda p: Path(p).read_text()
assert re.search(r'#define NV_TLS_CONFERE\s+NV_LOCAL', le('src/semconta.h'))   # so na build sem conta
r = le('src/rede.c')
assert not re.search(r'opcoesComuns\(c, [^,]+\);', r)                          # todo pedido diz para onde vai
assert r.count('OPT_SSL_VERIFYPEER, (long)0') == 1                             # um so lugar desliga
assert 'NUVIO_TPK_SEM_CONTA:-0}" = 1 ]; then bash tools/ca_pasta.sh' in le('tools/tizen-art.sh')
tela = le('src/ajustes_ux_ilha.inc').split('ajAddonFornece(int i) {')[1].split('\n}')[0]   # a lista de addons diz o motivo
assert tela.index('rede_certificado_recusado(addons_base(i))) return i18n(NV_LOCAL_TXT_CERT);') < tela.index('demorou')
print('PASS: ligado so na build sem conta')
PY

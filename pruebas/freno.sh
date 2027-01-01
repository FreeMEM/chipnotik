#!/bin/bash
# Si Modland dice que se le pide demasiado, se le deja en paz, y a los demás sitios se les dice quién llama. Contra dos webs de
# mentira en este ordenador; tarda unos doce segundos.
cd "$(dirname "$0")" || exit 1
D=$(mktemp -d) || exit 1; trap 'kill $w 2> /dev/null; rm -rf "$D"' EXIT
p=${PUERTO:-3700}
# shellcheck disable=SC2046
${CC:-clang} -std=gnu17 -g -Wall -Wextra -DPAUSA=2 -fsanitize=address,undefined freno.c -o "$D/freno" $(pkg-config --cflags --libs libcurl) || exit 1
python3 -I - "$p" "$D/log" <<'P' & w=$!
import sys, threading, time
from email.utils import formatdate
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlsplit, parse_qs
puerto, log = int(sys.argv[1]), open(sys.argv[2], 'a', buffering=1)
class W(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_GET(self):
        log.write(f"{self.server.server_port - puerto} {self.path} [{self.headers.get('User-Agent')}]\n")
        u = urlsplit(self.path); q = {k: v[0] for k, v in parse_qs(u.query).items()}
        que = u.path[1:]; cuerpo = b'x' * int(q.get('largo', 2))
        self.send_response(int(que) if que.isdigit() else 200)
        if 'ra' in q: self.send_header('Retry-After', q['ra'])
        if 'fecha' in q: self.send_header('Retry-After', formatdate(time.time() + int(q['fecha']), usegmt=True))
        self.send_header('Content-Length', str(len(cuerpo))); self.end_headers()
        try: self.wfile.write(cuerpo)
        except OSError: pass
for i in range(3): threading.Thread(target=ThreadingHTTPServer(('127.0.0.1', puerto + i), W).serve_forever).start()
P
for _ in {1..50}; do (exec 3<> "/dev/tcp/127.0.0.1/$((p + 2))") 2> /dev/null && break; sleep .1; done
CHIPNOTIK_WEB="http://127.0.0.1:$p" timeout 60 "$D/freno" $((p + 1)) $((p + 2)); fin=$?
mal() { echo "MAL $1"; fin=1; }
grep -q calla "$D/log" && mal 'ha llamado a quien pedía descanso'
grep '^0 ' "$D/log" | grep -qv '\[Chipnotik\]$' && mal 'a la web de Chipnotik va con otro nombre'
grep '^[12] ' "$D/log" | grep -qv '\[Chipnotik (Linux; +https://chipnotik.freemem.space)\]$' && mal 'a los demás no les dice quién es'
[ "$(grep -c '^0 ' "$D/log")" = 2 ] || mal 'la web de Chipnotik tenía que recibir dos'
[ $fin = 0 ] && echo 'todo correcto'
exit $fin

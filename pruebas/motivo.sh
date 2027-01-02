#!/bin/bash
# Cuando la red falla, el programa dice por qué. Contra webs de mentira en este ordenador; tarda unos cinco segundos.
cd "$(dirname "$0")" || exit 1
D=$(mktemp -d) || exit 1; trap 'kill $w 2> /dev/null; rm -rf "$D"' EXIT
p=${PUERTO:-3720}
# shellcheck disable=SC2046
${CC:-clang} -std=gnu17 -g -Wall -Wextra -DCALLADO=2 -fsanitize=address,undefined motivo.c -o "$D/motivo" $(pkg-config --cflags --libs libcurl) || exit 1
certificado() { openssl req -x509 -newkey rsa:2048 -nodes -subj /CN=127.0.0.1 -addext subjectAltName=IP:127.0.0.1 -keyout "$D/$1.pem" -out "$D/$1.crt" "${@:2}" 2> /dev/null && cat "$D/$1.crt" >> "$D/$1.pem"; }
certificado propio -days 2 && certificado viejo -not_before 20200101000000Z -not_after 20200201000000Z || { echo 'no he podido hacer los certificados'; exit 1; }
python3 -I - "$p" "$D" <<'P' & w=$!
import ssl, sys, threading, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
puerto, d = int(sys.argv[1]), sys.argv[2]
class W(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_GET(self):
        que = self.path[1:]
        if que == 'corta': return self.connection.close()
        if que == 'basura': return self.wfile.write(b'esto no es una web\r\n\r\n')
        if que == 'calla': return time.sleep(5)
        self.send_response(302 if que == 'vueltas' else int(que) if que.isdigit() else 200)
        if que == 'vueltas': self.send_header('Location', '/vueltas')
        if que != '204': self.send_header('Content-Length', {'medias': '500', 'mucho': '9000'}.get(que, '4'))
        self.end_headers()
        if que != '204': self.wfile.write(b'x' * (9000 if que == 'mucho' else 4))
for i in range(4):
    s = ThreadingHTTPServer(('127.0.0.1', puerto + i), W); s.handle_error = lambda *a: None
    if i > 1:
        c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain(f"{d}/{'propio' if i == 2 else 'viejo'}.pem"); s.socket = c.wrap_socket(s.socket, server_side=True)
    threading.Thread(target=s.serve_forever).start()
P
for _ in {1..50}; do (exec 3<> "/dev/tcp/127.0.0.1/$((p + 3))") 2> /dev/null && break; sleep .1; done
CHIPNOTIK_WEB="http://127.0.0.1:$p" timeout 60 "$D/motivo" "http://127.0.0.1:$((p + 1))" "https://127.0.0.1:$((p + 2))/" "https://127.0.0.1:$((p + 3))/" "$D/viejo.crt"; fin=$?
# Sin red ninguna, si este sistema deja quitársela a un programa.
if unshare -rn true 2> /dev/null; then env -u CHIPNOTIK_WEB unshare -rn timeout 60 "$D/motivo" nada || fin=1; else echo 'sin red no se ha podido probar'; fi
[ $fin = 0 ] && echo 'todo correcto'
exit $fin

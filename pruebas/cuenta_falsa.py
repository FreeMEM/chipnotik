#!/usr/bin/env python3
# Una web de mentira en 127.0.0.1 que contesta mal de todas las maneras, para ver qué hace el programa y quién recibe la llave.
# falsa.py MODO PUERTO REGISTRO SEGUNDOS: escucha en PUERTO, y en PUERTO+1 hace de sitio ajeno al que se desvía.
import http.server, socketserver, sys, threading, time
MODO=sys.argv[1]; P=int(sys.argv[2]); LOG=open(sys.argv[3],'a')
BUENA='a'*40
class H(http.server.BaseHTTPRequestHandler):
    protocol_version='HTTP/1.1'
    def log_message(self,*a): pass
    def da(self,c,b=b'',**h):
        self.send_response(c)
        for k,v in h.items(): self.send_header(k.replace('_','-'),v)
        self.send_header('Content-Length',str(len(b))); self.end_headers(); self.wfile.write(b)
    def todo(self):
        n=int(self.headers.get('Content-Length') or 0); cuerpo=self.rfile.read(n)
        LOG.write(f"{self.server.server_address[1]} {self.command} {self.path[:90]} [{self.headers.get('Authorization','')}] {cuerpo[:80]!r}\n"); LOG.flush()
        r=self.path
        if r.endswith('/conecta'):
            return self.da(200,{'vacia':b'','basura':b'\xff\xfe\0\0\t\t\t','codigo-raro':b'A&x=1;rm\t'+b's'*40+b'\t1200\t3\n','secreto-raro':b'ABCD-EFGH\tcon espacios y\\\t1200\n','enorme':b'x'*5000000,'caduca':b'ABCD-EFGH\t'+b's'*40+b'\t1\t3\n'}.get(MODO,b'ABCD-EFGH\t'+b's'*40+b'\t1200\t3\t/conectar\n'))
        if r.endswith('/mira'):
            if MODO=='llave-rara': return self.da(200,b'llave\t../../../etc/x\tPepe\n')
            if MODO=='llave-larga': return self.da(200,b'llave\t'+b'k'*5000+b'\tPepe\n')
            if MODO=='salta': return self.da(302,b'',Location=f'http://127.0.0.1:{P+1}/robo')
            if MODO=='rechaza': return self.da(404)
            if MODO=='mira-vacia': return self.da(200,b'')
            return self.da(200,b'llave\t'+BUENA.encode()+b'\tPepe \xc3\xb1\n')
        if MODO=='salta-luego' : return self.da(302,b'',Location=f'http://127.0.0.1:{P+1}/robo')
        if MODO=='fuera': return self.da(401)
        if r.endswith('/yo'):
            if MODO=='yo-raro': return self.da(200,b'Pepe\n../x\tMala\t9\n'*900+b'\t\t\nabc123\t\t\nabc123\tUna\t2\nabc123\tOtra vez\t-4\nzz\t'+b'N'*40000+b'\t1\n\xff\xfe\t\xff\t\xff\n')
            if MODO=='yo-vacio': return self.da(200,b'')
            return self.da(200,b'Pepe\nabc123\tUna\t2\n')
        if '/filtros/' in r: return self.da(200,b'=maquina\tM\xc3\xa1quina\n\ttodas\n')
        if '/mias' in r:
            if MODO=='mias-raras': return self.da(200,b'99999999999999999999\t-5\n../../x\ta\tb\nd\tx\n12\n\t\t\t\t\t\t\t\t\t\n7\t'+b'T'*90000+b'\ta\tb\tc\td\t1\textra\n')
            return self.da(200,b'2\t50\n11\tuna\tPepe\tMOD\tAmiga\t\t1\n12\tdos\tPepe\tMOD\tAmiga\t\t1\n')
        if MODO=='no-cabe' and r.endswith('/lista'): return self.da(422)
        if '/favorita/' in r or '/lista' in r: return self.da(500 if MODO=='falla' else 200,b'nueva1\n' if r.endswith('/lista') else b'true\n')
        self.da(200,b'0\t50\n')
    do_GET=do_POST=todo
class S(socketserver.ThreadingTCPServer): allow_reuse_address=True; daemon_threads=True
for p in (P,P+1): threading.Thread(target=S(('127.0.0.1',p),H).serve_forever,daemon=True).start()
time.sleep(float(sys.argv[4]))

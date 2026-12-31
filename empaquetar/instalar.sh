#!/bin/sh
# instalar.sh [DESTINO]: pone Chipnotik ya construido en DESTINO/usr. Sin destino, en /usr/local (pide permisos).
set -e
cd "$(dirname "$0")/.."
[ -x chipnotik ] || { echo "falta construirlo: ./construir.sh" >&2; exit 1; }
u="${1:+$1/usr}"; u="${u:-/usr/local}"
install -Dm755 chipnotik "$u/lib/chipnotik/chipnotik"
[ ! -x chipnotik-video ] || install -Dm755 chipnotik-video "$u/lib/chipnotik/chipnotik-video"
install -Dm755 empaquetar/chipnotik "$u/bin/chipnotik"
install -Dm644 empaquetar/chipnotik.desktop "$u/share/applications/chipnotik.desktop"
install -Dm644 empaquetar/chipnotik.svg "$u/share/icons/hicolor/scalable/apps/chipnotik.svg"
install -Dm644 README.md "$u/share/doc/chipnotik/README.md"
install -Dm644 LICENSE-MIT "$u/share/licenses/chipnotik/LICENSE-MIT"
install -Dm644 LICENSE-APACHE "$u/share/licenses/chipnotik/LICENSE-APACHE"

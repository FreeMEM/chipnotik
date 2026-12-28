#!/bin/sh
# Hace el .deb en salida/ con lo ya construido.
set -e
cd "$(dirname "$0")/.."
v=$(cat VERSION); a=$(dpkg --print-architecture); t=$(mktemp -d); chmod 755 "$t"; mkdir -p salida
empaquetar/instalar.sh "$t"
strip "$t/usr/lib/chipnotik/"*
mkdir -p "$t/DEBIAN"
cat > "$t/DEBIAN/control" <<FIN
Package: chipnotik
Version: $v
Architecture: $a
Maintainer: FreeMEM <devel@freemem.space>
Homepage: https://github.com/FreeMEM/chipnotik
Section: sound
Priority: optional
Depends: libc6 (>= 2.41), libsdl3-0, libfluidsynth3, libsqlite3-0, libfreetype6, libfontconfig1, libsystemd0, libcurl4t64
Recommends: fluid-soundfont-gm, libwebkit2gtk-4.1-0
Installed-Size: $(du -sk "$t/usr" | cut -f1)
Description: Reproductor de música de ordenadores de 8 y 16 bits
FIN
dpkg-deb --build --root-owner-group "$t" "salida/chipnotik_${v}_$a.deb"

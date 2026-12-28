#!/bin/sh
# Construye Chipnotik en esta carpeta. Pide el compilador de Pacto (https://github.com/FreeMEM/pacto) y clang;
# PACTO dice dónde está el compilador si no está en el PATH.
set -e
cd "$(dirname "$0")"
"${PACTO:-pacto}" build chipnotik.pacto -o chipnotik
# La ventana de los vídeos va aparte y no es obligatoria: sin WebKitGTK, los vídeos se abren en el navegador.
if pkg-config --exists webkit2gtk-4.1; then
    # shellcheck disable=SC2046
    ${CC:-clang} -std=gnu17 -O2 -Wall -Wextra bibliotecas/video.c -o chipnotik-video $(pkg-config --cflags --libs webkit2gtk-4.1 gio-unix-2.0)
else
    echo "sin webkit2gtk-4.1: los vídeos se abrirán en el navegador" >&2
fi

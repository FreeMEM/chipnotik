#!/bin/bash
# La ventana en muchos tamaños, de un punto a más grande que la pantalla, parada y con una canción sonando: ninguno la cierra.
# Sin ventana, sin sonido y sin tocar la configuración de quien la pasa. Antes: pacto build pruebas/maneja.pacto -o maneja
#   pruebas/tamanos.sh ./maneja cancion.mod
M=$(realpath "${1:?falta el programa maneja}"); D=$(mktemp -d) || exit 1; trap 'rm -r "$D"' EXIT
mkdir "$D/mus"; cp "${2:?falta una canción}" "$D/mus/"
# La biblioteca vacía, la carpeta, su primera canción sonando, su menú y la cola.
sale=$(cd "$D/mus" && printf '%s\n' barre 'clic 200 186' 'espera 600' barre 'clic 200 214' intro 'espera 1000' dice barre 'derecho 200 214' barre escape 'control k' barre |
    env -u DISPLAY -u WAYLAND_DISPLAY XDG_CONFIG_HOME="$D" CHIPNOTIK_WEB=http://127.0.0.1:9 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 60 "$M" 2>&1); fin=$?
n=$(grep -c '^pintada en' <<< "$sale")
if [ $fin = 0 ] && [ "$n" = 5 ] && grep -q '  suena,' <<< "$sale"; then echo "bien: $(grep -m 1 '^pintada' <<< "$sale"), cinco veces"; else echo "MAL (acaba con $fin, $n de 5)"; tail -n 5 <<< "$sale"; exit 1; fi

#!/bin/bash
# Pintar solo lo que se mueve da la misma ventana que pintarlo todo, punto por punto: con la canción sonando, en pausa, con el ratón encima
# de las ondas y de los botones, con su letrero delante de las ondas, en la cola, sin la partitura, tras cambiar de canción, con solo texto y
# en otros tamaños.
# Sin ventana, sin sonido y sin tocar la configuración de quien la pasa. Antes: pacto build pruebas/maneja.pacto -o maneja
#   pruebas/repinta.sh ./maneja CANCION OTRA
M=$(realpath "${1:?falta el programa maneja}"); D=$(mktemp -d) || exit 1; trap 'rm -r "$D"' EXIT
mkdir "$D/mus"; cp "${2:?falta una canción}" "${3:?falta otra canción}" "$D/mus/"
sale=$(cd "$D/mus" && printf '%s\n' 'clic 200 186' 'espera 900' 'doble 120 214' 'espera 400' 'compara 100' dice 'raton 700 400' 'compara 40' 'raton 900 680' 'compara 40' \
    'raton 380 240' 'compara 20' espacio 'compara 20' espacio 'control k' 'espera 200' 'compara 30' 'control k' siguiente 'espera 300' 'compara 60' \
    'clic 1060 70' 'espera 100' 'compara 40' 'control f' 'compara 20' 'derecho 120 214' 'compara 10' escape 'tamano 700 420' 'raton 400 300' 'compara 80' 'tamano 1500 1000' 'compara 40' \
    'tamano 1120 720' 'control ,' 'espera 50' 'clic 950 298' escape 'compara 60' dice 'control p' 'espera 300' 'compara 40' |
    env -u DISPLAY -u WAYLAND_DISPLAY XDG_CONFIG_HOME="$D" CHIPNOTIK_WEB=http://127.0.0.1:9 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 90 "$M" 2>&1); fin=$?
n=$(grep -c '^compara: 0 cuadros distintos' <<< "$sale"); todas=$(grep -c '^compara:' <<< "$sale")
if [ $fin = 0 ] && [ "$n" = 14 ] && [ "$todas" = 14 ] && grep -q 'sin ondas, sin notas' <<< "$sale"; then echo "bien: iguales las 14 veces"; else echo "MAL (acaba con $fin, $n de $todas)"; grep -A3 'cuadro\|compara' <<< "$sale" | tail -n 20; exit 1; fi

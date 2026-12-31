#!/bin/bash
# La cuenta de la web contra una web de mentira que contesta mal: ni se cae, ni guarda una llave rara, ni se la da a otro sitio.
# Sin ventana, sin sonido y sin tocar la configuración de quien la pasa. Antes: pacto build pruebas/maneja.pacto -o maneja
#   pruebas/cuenta.sh ./maneja
M=$(realpath "${1:?falta el programa maneja}"); Q=$(realpath "$(dirname "$0")"); D=$(mktemp -d) || exit 1
mkdir "$D/bin" "$D/mus"; printf '#!/bin/sh\nexit 0\n' > "$D/bin/xdg-open"; chmod +x "$D/bin/xdg-open"
uno() { # MODO PUERTO ¿GUARDA?
    local d=$D/$1; mkdir -m 700 -p "$d/chipnotik"
    case $1 in filtros-raros|mias-raras|falla|fuera|salta-luego) (umask 077; printf 'a%.0s' {1..40} > "$d/chipnotik/cuenta-de-pruebas") ;; esac
    python3 "$Q/cuenta_falsa.py" "$1" "$2" "$d/log" 26 2> /dev/null & local w=$!; sleep .6
    (cd "$D/mus" && printf '%s\n' 'control e' 'espera 500' 'tab' 'tab' 'espera 300' 'clic 100 257' 'espera 1200' 'clic 100 257' 'espera 4500' 'control f' 'suprime' 'espera 900' 'tab' 'espera 400' 'tab' 'tab' 'espera 600' 'dice' |
        env -u DISPLAY -u WAYLAND_DISPLAY PATH="$D/bin:$PATH" XDG_CONFIG_HOME="$d" CHIPNOTIK_WEB="http://127.0.0.1:$2" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 25 "$M" > "$d/sale" 2>&1); local fin=$?
    kill $w 2> /dev/null; wait $w 2> /dev/null
    local mal=''; [ $fin = 0 ] || mal+=" acaba con $fin;"; [ -s "$d/log" ] || mal+=" no ha llegado a preguntar;"
    grep "^$(($2 + 1)) " "$d/log" | grep -q Bearer && mal+=' ha dado la llave a otro sitio;'
    grep -v '\[Bearer' "$d/log" | grep -q 'aaaaaaaa\|ssssssss' && mal+=' la llave va en la dirección;'
    local hay=no; [ -e "$d/chipnotik/cuenta-de-pruebas" ] && hay=si; [ $hay = "$3" ] || mal+=" llave guardada: $hay;"
    [ $hay = no ] || [ "$(stat -c %a "$d/chipnotik/cuenta-de-pruebas")" = 600 ] || mal+=' la puede leer cualquiera;'
    echo "${mal:+MAL }$1${mal:+:$mal}"
}
p=${PUERTO:-3600}; n=0
for m in bien:si vacia:no basura:no codigo-raro:no secreto-raro:no enorme:no caduca:no llave-rara:no llave-larga:no salta:no rechaza:no mira-vacia:no \
         filtros-raros:si mias-raras:si falla:si fuera:no salta-luego:si; do
    uno "${m%:*}" $p "${m#*:}" & p=$((p + 2)); n=$((n + 1)); [ $((n % 6)) = 0 ] && wait
done > "$D/todo"; wait; cat "$D/todo"; echo "lo que ha pasado queda en $D"; ! grep -q MAL "$D/todo"

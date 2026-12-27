#!/bin/bash
# Prueba el Chipnotik construido (./chipnotik) con su lanzador, sin ventana ni sonido: arrastrar canciones, ficheros que no lo
# son y carpetas, y elegir otra carpeta de música. Uso: pruebas/arrastra.sh CANCION OTRA_CANCION [PROGRAMA]
# Necesita cc, pkg-config y sqlite3. Sale con 0 si todo va bien.
cd "$(dirname "$0")/.." || exit 2
una=$(realpath "$1") otra=$(realpath "$2") programa=$(realpath "${3:-chipnotik}")
[ -f "$una" ] && [ -f "$otra" ] && [ -x "$programa" ] || { sed -n 2,5p "$0"; exit 2; }
t=$(mktemp -d)
trap 'kill $pid 2>/dev/null; rm -rf "$t"' EXIT
mkdir -p "$t/usr/bin" "$t/usr/lib/chipnotik" "$t/casa" "$t/uno" "$t/dos música" "$t/cerrada" "$t/fuera/mismo"
cp empaquetar/chipnotik "$t/usr/bin/"; ln -s "$programa" "$t/usr/lib/chipnotik/chipnotik"
cc -shared -fPIC -o "$t/arrastra.so" pruebas/arrastra.c $(pkg-config --cflags sdl3) -ldl || exit 2
chmod 555 "$t/cerrada"
n1=$(basename "$una") n2=$(basename "$otra")
cp "$una" "$t/fuera/$n1"; cp "$otra" "$t/dos música/$n2"; cp "$otra" "$t/fuera/mismo/$n1"
echo "hola" > "$t/fuera/nota.txt"; echo "x" > "$t/fuera/foto.jpg"
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy HOME="$t/casa" XDG_CONFIG_HOME="$t/casa/.config" MANDA="$t/manda" DBUS_SESSION_BUS_ADDRESS=unix:path=/no/hay
fallos=0
bien() { echo "ok     $1"; }
mal() { echo "FALLA  $1"; fallos=$((fallos + 1)); }
manda() { printf '%s\n' "$@" > "$MANDA.t"; mv "$MANDA.t" "$MANDA"; }
# espera "qué" orden…: hasta diez segundos a que se cumpla.
espera() { local que=$1; shift; for _ in $(seq 100); do "$@" && { bien "$que"; return; }; sleep 0.1; done; mal "$que"; }
abre() { LD_PRELOAD="$t/arrastra.so" "$t/usr/bin/chipnotik" "$@" & pid=$!; }
suena() { [ "$(sqlite3 "$1/coleccion.db" "select valor from ajustes where clave='ultima'" 2>/dev/null)" = "$2" ]; }
hay() { [ "$(sqlite3 "$1/coleccion.db" "select count(*) from canciones" 2>/dev/null)" = "$2" ]; }
apuntada() { [ "$(cat "$XDG_CONFIG_HOME/chipnotik/carpeta" 2>/dev/null)" = "$1" ]; }
en() { pgrep -f -- "chipnotik/chipnotik --root $1\$" >/dev/null; }

unset ELIGE
abre "$t/uno"
espera "se abre en su carpeta" en "$t/uno"
manda "suelta $t/fuera/$n1"
espera "una canción arrastrada suena" suena "$t/uno" "añadidas/$n1"
cmp -s "$una" "$t/uno/añadidas/$n1" && bien "y se ha copiado entera en añadidas" || mal "y se ha copiado entera en añadidas"
manda "suelta $t/fuera/$n1"; sleep 0.6
[ "$(find "$t/uno" -name "$n1" | wc -l)" = 1 ] && bien "arrastrada otra vez, no se repite" || mal "arrastrada otra vez, no se repite"
manda "suelta $t/fuera/mismo/$n1"
espera "otra distinta con el mismo nombre va aparte" suena "$t/uno" "añadidas 2/$n1"
cmp -s "$una" "$t/uno/añadidas/$n1" && bien "sin pisar la primera" || mal "sin pisar la primera"
manda "suelta $t/uno/añadidas/$n1"
espera "una que ya es de la colección suena" suena "$t/uno" "añadidas/$n1"
[ ! -e "$t/uno/añadidas 3" ] && [ "$(find "$t/uno" -name "$n1" | wc -l)" = 2 ] && bien "y no se copia" || mal "y no se copia"
manda "suelta $t/fuera/foto.jpg" "suelta $t/fuera/nota.txt" "suelta $t/fuera/no-existe"; sleep 0.8
[ ! -e "$t/uno/añadidas/foto.jpg" ] && bien "una foto no se copia" || mal "una foto no se copia"
hay "$t/uno" 2 && en "$t/uno" && bien "lo que no es una canción no se apunta, y sigue abierto" || mal "lo que no es una canción no se apunta, y sigue abierto"
manda "tecla o"; sleep 0.5
en "$t/uno" && bien "sin diálogo en el sistema, sigue abierto" || mal "sin diálogo en el sistema, sigue abierto"
manda "suelta $t/cerrada" "suelta $HOME" "suelta /"; sleep 0.6
en "$t/uno" && bien "no se muda a una carpeta sin permiso, a la personal ni al disco entero" || mal "no se muda a una carpeta sin permiso, a la personal ni al disco entero"
manda "suelta $t/dos música"
espera "una carpeta arrastrada se abre" en "$t/dos música"
espera "con sus canciones" hay "$t/dos música" 1
apuntada "$t/dos música" && bien "y se acuerda de ella" || mal "y se acuerda de ella"
manda "cierra"; wait $pid; c=$?
[ $c = 0 ] && bien "se cierra bien" || mal "se cierra bien ($c)"

export ELIGE=no
abre
espera "sin decir nada, vuelve a la última" en "$t/dos música"
manda "clic 380 30"; sleep 0.5
en "$t/dos música" && bien "cancelar el diálogo no cambia nada" || mal "cancelar el diálogo no cambia nada"
manda "cierra"; wait $pid
export ELIGE="$t/uno"
abre
espera "se abre otra vez" en "$t/dos música"
manda "clic 380 30"
espera "el botón \"Elegir carpeta\" lleva a la elegida" en "$t/uno"
apuntada "$t/uno" && bien "y también se acuerda" || mal "y también se acuerda"
manda "cierra"; wait $pid
[ $fallos = 0 ] && echo "todo correcto" || echo "$fallos fallan"
[ $fallos = 0 ]

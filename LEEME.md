# Chipnotik

**Un reproductor para la música de los ordenadores de 8 y 16 bits.**

*[Read it in English](README.md)*

![Chipnotik con un módulo de Amiga](docs/ventana.png)

Amiga, Commodore 64, ZX Spectrum, Atari ST, MSX, Amstrad CPC, PC-98, Sharp X68000, VIC-20, SAM Coupé, Archimedes, Apple IIGS
y los PC de entonces. Y también las consolas de 8 y 16 bits.

Los formatos los lee y los toca código escrito en [Pacto](https://github.com/FreeMEM/pacto), un lenguaje que escribe una IA y
revisa una persona. También están imitados en Pacto los chips de sonido y los procesadores: SID, Paula, AY, POKEY, VIC, OPL2, OPL3,
OPLL, YM2151, YM2203, YM2608, SCC, SAA1099, Ensoniq 5503, 6502, Z80 y 68000.

## Instalar

Baja el paquete de [Releases](https://github.com/FreeMEM/chipnotik/releases):

- **Arch, CachyOS, Manjaro:** `sudo pacman -U ./chipnotik-*.pkg.tar.zst`
- **Debian 13, Ubuntu 25.04 o posteriores:** `sudo apt install ./chipnotik_*.deb`

De momento, solo Linux en x86-64.

## Usarlo

`chipnotik CARPETA` lo abre con una carpeta de canciones y se acuerda de ella. Sin carpeta usa la última o, la primera vez,
`Chipnotik` dentro de tu carpeta de música. Viene sin canciones: hay miles en [Modland](https://modland.com) y en
[Aminet](https://aminet.net).

Para cambiar de carpeta desde la ventana, elige otra en las tres rayas de arriba a la derecha, o arrastra la carpeta a la ventana: se cierra y se
vuelve a abrir en ella. Si arrastras canciones sueltas, las copia en `añadidas`, dentro de tu carpeta, y toca la primera. Las que
guardan sus muestras aparte (TFMX, por ejemplo) necesitan todos sus ficheros: arrástralos juntos.

### Buscar y Tu biblioteca

Arriba a la izquierda hay dos sitios. "Buscar" es la web entera: canciones y demos, con sus filtros. "Tu biblioteca" es lo tuyo:

- **Favoritas**: lo que marcas con el corazón.
- **En este ordenador**: la música de tu carpeta, con un filtro por cada carpeta que haya dentro: `amiga`, `c64`, `msx`…
- **Lo último que has escuchado**: las últimas doscientas que han sonado al menos cinco segundos. La lista se queda en este ordenador, y se borra
  desde sus tres puntos. Las seis primeras están también en la pantalla de inicio.
- **Tus listas**: las que haces con "Nueva lista". Caben juntas canciones de la web y de tu carpeta.

Con el ratón encima de una canción salen el corazón y tres puntos. En los tres puntos, o con el botón derecho, está todo lo que se puede
hacer con ella: a la cola, a favoritas o a una lista. La que suena se guarda con el corazón y "+ Lista", abajo. Con el ratón encima de
una lista sale el botón de escucharla entera sin abrirla.

Para ordenar una de tus listas, o la cola, arrastra las canciones arriba o abajo.

Todo esto funciona sin cuenta y sin conexión. Si conectas tu cuenta, las favoritas y las listas son las mismas en la web y en tus otros
equipos: lo que cambies sin conexión se manda cuando vuelva. Las canciones de tu carpeta que no están en la web se quedan en este
ordenador.

Lee los ficheros de esa carpeta y escribe en ella `coleccion.db`, con tus favoritas, tus listas y lo que has escuchado, y lo que arrastres.

| Tecla | Qué hace |
| --- | --- |
| escribir | busca |
| Intro, Espacio | toca la elegida; para y sigue. Recién abierto, Espacio sigue con lo último que escuchaste |
| Izquierda, Derecha | 10 segundos atrás o adelante |
| Mayús + Izquierda, Derecha | otra canción del mismo fichero |
| Control + flechas | otro fichero; volumen |
| Control + F | favorita |
| botón derecho | lo que se puede hacer con una canción o con una lista |
| Escape, botón lateral del ratón | volver a la biblioteca |
| Control + L | añadirla a una lista |
| Supr | quitarla de la lista que se ve |
| Control + K | la cola, lo que va a sonar; Intro salta a una, Supr la quita y Control + Mayús + flechas la mueve |
| Control + N | añadir a la cola |
| Control + O | elegir otra carpeta de música |
| Control + E | cambiar entre Buscar y Tu biblioteca |
| Tabulador | el filtro siguiente: la carpeta o, en Buscar, canciones o demos |
| Control + S, R, G | al azar, repetir, todas igual de fuerte |
| Control + P | enseñar o quitar los patrones, como en un tracker; si la canción no los tiene, las notas que toca cada voz |
| Control + , | las preferencias |
| F11, Control + Q | pantalla completa, salir |
| F1 | ver los atajos; también están en las preferencias |

### Preferencias

Las tres rayas de arriba a la derecha. Unas son iguales en todos los sistemas: que todo suene igual de fuerte, ver los patrones y si se
cuenta en la web lo que escuchas de ella. Otras son de tu sistema. En Linux, por dónde sale el sonido y un aviso en el escritorio al
cambiar de canción, que solo sale si no tienes la ventana a la vista. Si eliges unos auriculares y los desenchufas, suena por la salida
del sistema hasta que vuelvan. Se guardan en `~/.config/chipnotik/preferencias`.

Las ondas y los patrones se quitan por separado, o todo de golpe con "Solo texto", que deja los datos de la canción. Suena igual y gasta
menos procesador: viene bien en un equipo justo.

### Vídeos

Los vídeos que haya en la carpeta (MP4, WebM, MKV, AVI, MOV, OGV y MPEG) salen en la lista como una pieza más y tienen su propio
filtro, "vídeos". Se ven dentro de la ventana, a pantalla completa con F11, y al acabar uno sigue lo siguiente de la cola. Hace
falta `webkit2gtk-4.1`, y `gst-libav` para los MP4; si no está el primero, se abren en tu reproductor de vídeo. El programa que los
pone solo puede leer esa carpeta.

### En la web

"En la web" enseña el índice de Chipnotik con sus filtros: máquina, puesto en las parties, año, orden. Una canción se baja al
pulsarla, con los ficheros que necesite, y se queda en `de la web`, dentro de tu carpeta: la próxima vez suena sin conexión. Los
vídeos de las demos se ven dentro de Chipnotik si está instalado `webkit2gtk-4.1`; si no, en el navegador.

Solo habla con la [web de Chipnotik](https://chipnotik.freemem.space), con Modland, de donde se bajan las canciones, y con YouTube al
ver un vídeo. Cuando llevas medio minuto escuchando una canción o una demo de la web, le dice cuál es, para contar sus escuchas. Se puede
quitar en las preferencias. De la música de tu carpeta no cuenta nada, y no hace falta cuenta.

Si tienes una, tus favoritas y tus listas son las mismas aquí y en la web. Se conecta en "Tu biblioteca", en "Conecta tu cuenta":
Chipnotik enseña un código y abre el navegador, donde dices que sí: aquí no se escribe la contraseña. Lo que se guarda en tu ordenador
es una llave que solo sirve para las favoritas y las listas, en `~/.config/chipnotik/cuenta`. Se quita desde el propio programa o desde tu
perfil en la web. [Cómo funciona](docs/CUENTA.md).

También obedece a las teclas multimedia del escritorio.

## Formatos

- **Amiga:** MOD, OctaMED, TFMX, AHX, HivelyTracker, Future Composer, SoundMon, Oktalyzer, Digi Booster, SidMon, Delta Music, Aegis Sonix, SoundPlayer, MusicMaker V8, Art of Noise,
  Jason Page, Dave Lowe, ZoundMonitor, AProSys, Maximum Effect, Paul Robotham, Synth Dream, Synth Pack, GlueMon, The Musical Enlightenment, Speedy System, EMS (1.24 y 6), Fashion Tracker, Silmarils, Paul Shields, Peter Verswyvelen, los MOD apretados de NovoTrade y FuchsTracker, los MED apretados (MMDC), Startrekker AM y Audio Sculpture, Digital Sonix & Chrome, SCUMM (las aventuras de Lucasfilm), Quadra Composer, Symphonie, y muchas músicas de juegos que llevan su programa dentro.
- **Commodore 64 y VIC-20:** SID, GoatTracker (1 y 2), Sidplayer (las miles de canciones `.mus` de la revista COMPUTE!, también en estéreo para dos chips), CyberTracker, VIC-Tracker.
- **Spectrum, CPC y SAM Coupé:** AY, VTX, de PT1 a PT3, STC, ASC, SQT, Beepola, TurboFM, Starkos, Arkos Tracker 2 y 3.
- **Atari:** SNDH, SC68, YMST (las de Atari ST preparadas para MYST, del Amiga), YM, MusicMon 2, SidSound Designer, Magic Synth, SAP.
- **Consolas:** NES (NSF y módulos de FamiTracker, también con los chips VRC6, VRC7, MMC5, Namco 163, Sunsoft 5B y el de discos), Super Nintendo (SPC y SNSF), Game Boy (GBS), Game Boy Advance (GSF), Nintendo DS (2SF, los que usan el programa de música de Nintendo), PC Engine (HES), WonderSwan (WSR), PlayStation (PSF), PlayStation 2 (PSF2), Nintendo 64 (USF), Sega Saturn (SSF), Dreamcast (DSF), Mega Drive (VGM, VGZ y GYM), Master System, Game Gear y ColecoVision (SGC, VGM y VGZ).
- **Varias a la vez:** DefleMask, para Mega Drive, Master System, Game Boy, PC Engine, NES, Commodore 64 y las recreativas con YM2151 (las de Neo Geo, no).
  Y Furnace (`.fur`), con unos setenta chips, del AY y el SID al YM2608, el ESFM y la Super Nintendo, y varios a la vez; los módulos que usan alguno que
  Chipnotik aún no conoce (Atari Lynx, TIA, Sound Unit y unos pocos más) no se abren.
- **Con sonido propio:** Piston Collage (`.ptcop` y `.pttune`), el programa de música del autor de Cave Story.
- **Recreativas:** las de Capcom con chip QSound (QSF).
- **MSX y ordenadores japoneses:** KSS, MGSDRV, MPK, MoonBlaster, MuSICA, FAC SoundTracker, MDX, S98, PMD, FMP, EUP.
- **PC:** S3M, XM, IT, STM, MTM, 669, FAR, ULT, D00, RAD, Loudness ("Tyrian"), RIX (los juegos de Softstar), ROL (Visual Composer de AdLib), los de LucasArts (Monkey Island, Indiana Jones, Day of the Tentacle), AdLib Tracker 2 (OPL3), las aventuras SCI de Sierra (King's Quest, Laura Bow; hace falta el `patch.003` del juego), KSM ("Ken's Labyrinth"), BAM, MK-Jamz, AMusic, Surprise! AdLib Tracker, Mlat, Digital FM y Master Tracker, IMF (los juegos de Id Software y Apogee), capturas DRO de DOSBox, HSC, CMF y más, y MIDI con FluidSynth.

Los motores están en `musica/`, uno por formato, y los chips en `maquinas/`. La mayoría se ha comparado con grabaciones, con la
rutina original corriendo en la máquina imitada o con otros reproductores; algunos no se han podido comparar con nada y puede
que no suenen exactamente como el original.

## Construirlo

Hacen falta el compilador de [Pacto](https://github.com/FreeMEM/pacto), `clang` y estas bibliotecas:

```
sudo apt install clang pkg-config libsdl3-dev libfluidsynth-dev libsqlite3-dev libfreetype-dev libfontconfig-dev libsystemd-dev libcurl4-openssl-dev libwebkit2gtk-4.1-dev   # Debian 13
sudo pacman -S clang pkgconf sdl3 fluidsynth sqlite freetype2 fontconfig curl webkit2gtk-4.1   # Arch
PACTO=/ruta/de/pacto ./construir.sh
```

El commit exacto de Pacto con el que se construye está en `.github/workflows/release.yml`. `./comprobar.sh` pasa el
comprobador de Pacto por todos los ficheros.

## Licencia

[MIT](LICENSE-MIT) o [Apache 2.0](LICENSE-APACHE), a elegir.

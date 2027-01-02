# Chipnotik

**A player for the music of 8 and 16-bit computers.**

*[Léelo en español](LEEME.md)*

![Chipnotik playing an Amiga module](docs/ventana.png)

Amiga, Commodore 64, ZX Spectrum, Atari ST, MSX, Amstrad CPC, PC-98, Sharp X68000, VIC-20, SAM Coupé, Archimedes, Apple IIGS
and the PCs of the time. And the 8 and 16-bit consoles.

The formats are read and played by code written in [Pacto](https://github.com/FreeMEM/pacto), a language written by an AI and
reviewed by a person. The sound chips and the processors are emulated in Pacto too: SID, Paula, AY, POKEY, VIC, OPL2, OPL3, OPLL,
YM2151, YM2203, YM2608, YM2612, SN76489, SCC, SAA1099, Ensoniq 5503, the sound of the NES, the Game Boy, the Super Nintendo, the PC Engine and the PlayStation, 6502, Z80, SPC700, ARM7, R3000 and 68000.

## Install

Download the package from [Releases](https://github.com/FreeMEM/chipnotik/releases):

- **Arch, CachyOS, Manjaro:** `sudo pacman -U ./chipnotik-*.pkg.tar.zst`
- **Debian 13, Ubuntu 25.04 or later:** `sudo apt install ./chipnotik_*.deb`

Only Linux on x86-64 for now.

## Use

`chipnotik FOLDER` opens it with a folder of songs and remembers it. Without a folder it uses the last one or, the first time,
`Chipnotik` inside your music folder. It comes without songs: there are thousands on [Modland](https://modland.com) and
[Aminet](https://aminet.net).

To change folders from the window, choose another one from the three lines at the top right, or drag the folder onto the window: it closes and
opens again there. If you drag single songs, it copies them to `añadidas`, inside your folder, and plays the first one. Songs that
keep their samples in separate files (TFMX, for example) need all of them: drag them together.

### Search and Your library

There are two places at the top left. "Buscar" (search) is the whole site: tunes and demos, with their filters. "Tu biblioteca" (your
library) is what is yours:

- **Favoritas** (favorites): what you mark with the heart.
- **En este ordenador** (on this computer): the music in your folder, with a filter for each folder inside: `amiga`, `c64`, `msx`…
- **Lo último que has escuchado** (recently played): the last two hundred that played for at least five seconds. The list stays on this
  computer, and its three dots clear it. The first six are also on the start screen.
- **Your playlists**: the ones you make with "Nueva lista" (new playlist). Songs from the web and from your folder fit together.

Point at a song and you get a heart and three dots. The three dots, or the right button, show all you can do with it: queue it, favorite
it or add it to a playlist. The one that is playing has the heart and "+ Lista" at the bottom. Point at a playlist and you get the button
that plays it without opening it.

To reorder one of your playlists, or the queue, drag the songs up or down.

All this works without an account and offline. If you connect your account, favorites and playlists are the same on the site and on your
other machines: what you change offline is sent when the connection is back. Songs from your folder that are not on the site stay on this
computer.

It reads the files of that folder and writes in it `coleccion.db`, with your favorites, playlists and recently played songs, and whatever you drag. The window
is in Spanish.

| Key | What it does |
| --- | --- |
| type | search |
| Enter, Space | play the chosen one; pause. When you have just opened it, Space resumes what you last listened to |
| Left, Right | 10 seconds back or forward |
| Shift + Left, Right | another song inside the same file |
| Control + arrows | another file; volume |
| Control + F | favorite |
| right button | what you can do with a song or a playlist |
| Escape, side mouse button | back to the library |
| Control + L | add it to a playlist |
| Delete | take it out of the list on screen |
| Control + K | the queue, what plays next; Enter jumps to one, Delete removes it and Control + Shift + arrows move it |
| Control + N | add to the queue |
| Control + O | choose another music folder |
| Control + E | switch between search and your library |
| Tab | next filter: the folder or, when searching, tunes or demos |
| Control + S, R, G | shuffle, repeat, same loudness for all |
| Control + P | show or hide the patterns, like in a tracker; if the song has none, the notes each voice is playing |
| Control + , | preferences |
| F11, Control + Q | full screen, quit |
| F1 | show the shortcuts; they are also in the preferences |

### Preferences

The three lines at the top right. Some are the same everywhere: play everything at the same loudness, show the patterns, and whether what
you play from the web is counted there. Others belong to your system. On Linux, which output the sound goes to, and a desktop
notification when the song changes, only when you cannot see the window. If you choose a pair of headphones and unplug them, sound goes
to the system output until they are back. They are kept in `~/.config/chipnotik/preferencias`.

The waves and the patterns can be turned off one by one, or all at once with "Solo texto" (text only), which leaves the facts about the
song. It sounds the same and uses less CPU, which helps on a slow machine.

### Videos

Videos in your folder (MP4, WebM, MKV, AVI, MOV, OGV and MPEG) show up in the list like any other piece and have their own filter,
"vídeos". They play inside the window, full screen with F11, and the queue goes on when one ends. This needs `webkit2gtk-4.1`, plus
`gst-libav` for MP4; without the former, they open in your video player. The program that plays them can only read your folder.

### On the web

"En la web" shows the Chipnotik index with its filters: machine, party placings, year, sort order. A tune is downloaded when you
pick it, with the files it needs, and stays in `de la web` inside your folder, so next time it plays offline. Demo videos play
inside Chipnotik if `webkit2gtk-4.1` is installed; otherwise, in your browser.

It only talks to the [Chipnotik site](https://chipnotik.freemem.space), to Modland, where the tunes come from, and to YouTube when
you watch a video. When you have listened to a tune or a demo from the web for half a minute it tells the site which one, to count its
plays; you can turn that off in the preferences. It says nothing about the music in your folder, and needs no account.

If you have one, your favorites and playlists are the same here and on the site. Connect it in "Tu biblioteca", "Conecta tu cuenta":
Chipnotik shows a code and opens your browser, where you say yes: the password is never typed here. What stays on your computer is a
key that only works for favorites and playlists, in `~/.config/chipnotik/cuenta`. Remove it from the program itself or from your profile
on the site. [How it works](docs/CUENTA.md), in Spanish.

It also answers to the media keys of your desktop.

## Formats

- **Amiga:** MOD, OctaMED, TFMX, AHX, HivelyTracker, Future Composer, SoundMon, Oktalyzer, Digi Booster, SidMon, Delta Music, Aegis Sonix, SoundPlayer, MusicMaker V8, Art of Noise,
  Jason Page, Dave Lowe, ZoundMonitor, AProSys, Maximum Effect, Paul Robotham, Synth Dream, Synth Pack, GlueMon, The Musical Enlightenment, Speedy System, EMS (1.24 and 6), Fashion Tracker, Silmarils, Paul Shields, Peter Verswyvelen, NovoTrade and FuchsTracker packed MODs, OctaMED MMDC, Startrekker AM and Audio Sculpture, Digital Sonix & Chrome, SCUMM (the Lucasfilm adventures), Quadra Composer, Symphonie, and many game songs that carry their own player inside.
- **Commodore 64 and VIC-20:** SID, GoatTracker (1 and 2), Sidplayer (the thousands of `.mus` songs of COMPUTE!, also in stereo for two chips), CyberTracker, VIC-Tracker.
- **Spectrum, CPC and SAM Coupé:** AY, VTX, PT1 to PT3, STC, ASC, SQT, Beepola, TurboFM, Starkos, Arkos Tracker 2 and 3.
- **Atari:** SNDH, SC68, YMST (Atari ST tunes prepared for MYST on the Amiga), YM, MusicMon 2, SidSound Designer, Magic Synth, SAP.
- **Consoles:** NES (NSF and FamiTracker modules, also with the VRC6, VRC7, MMC5, Namco 163, Sunsoft 5B and disk system chips), Super Nintendo (SPC and SNSF), Game Boy (GBS), Game Boy Advance (GSF), Nintendo DS (2SF, those that use Nintendo's own music driver), PC Engine (HES), WonderSwan (WSR), PlayStation (PSF), PlayStation 2 (PSF2), Nintendo 64 (USF), Sega Saturn (SSF), Dreamcast (DSF), Mega Drive (VGM, VGZ and GYM), Master System, Game Gear and ColecoVision (SGC, VGM and VGZ).
- **Several at once:** DefleMask, for Mega Drive, Master System, Game Boy, PC Engine, NES, Commodore 64 and arcade boards with the YM2151 (not the Neo Geo ones).
  Furnace (`.fur`), with some seventy chips, from the AY and the SID to the YM2608, the ESFM and the Super Nintendo, several at a time; modules that use
  one Chipnotik does not know yet (Atari Lynx, TIA, Sound Unit and a few more) do not open.
- **Its own sound:** Piston Collage (`.ptcop` and `.pttune`), the music program by the author of Cave Story.
- **Arcade:** Capcom boards with the QSound chip (QSF).
- **MSX and Japanese computers:** KSS, MGSDRV, MPK, MoonBlaster, MuSICA, FAC SoundTracker, MDX, S98, PMD, FMP, EUP.
- **PC:** S3M, XM, IT, STM, MTM, 669, FAR, ULT, D00, RAD, Loudness ("Tyrian"), RIX (the Softstar games), ROL (AdLib Visual Composer), LucasArts AdLib (Monkey Island, Indiana Jones, Day of the Tentacle), AdLib Tracker 2 (OPL3), Sierra's SCI adventures (King's Quest, Laura Bow; the songs need the game's `patch.003`), KSM ("Ken's Labyrinth"), BAM, MK-Jamz, AMusic, Surprise! AdLib Tracker, Mlat, Digital FM and Master Tracker, IMF (the Id Software and Apogee games), DRO captures from DOSBox, HSC, CMF and more, and MIDI with FluidSynth.

The engines are in `musica/`, one per format, and the chips in `maquinas/`. Most have been compared with recordings, with the
original routine running on the emulated machine or with other players; some could not be compared with anything, and may not
sound exactly like the original.

## Build it

You need the [Pacto](https://github.com/FreeMEM/pacto) compiler, `clang` and these libraries:

```
sudo apt install clang pkg-config libsdl3-dev libfluidsynth-dev libsqlite3-dev libfreetype-dev libfontconfig-dev libsystemd-dev libcurl4-openssl-dev libwebkit2gtk-4.1-dev   # Debian 13
sudo pacman -S clang pkgconf sdl3 fluidsynth sqlite freetype2 fontconfig curl webkit2gtk-4.1   # Arch
PACTO=/path/to/pacto ./construir.sh
```

The exact Pacto commit it is built with is in `.github/workflows/release.yml`. `./comprobar.sh` runs the Pacto checker over
every file.

## License

[MIT](LICENSE-MIT) or [Apache 2.0](LICENSE-APACHE), at your option.

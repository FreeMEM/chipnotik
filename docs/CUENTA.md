# Conectar Chipnotik a una cuenta de la web

Cómo entra un Chipnotik (el de Linux, los de Amiga, los que vengan) en la cuenta de alguien en chipnotik.freemem.space, para ver y
cambiar sus favoritas y sus listas. En el programa no se escribe nunca la contraseña: enseña un código, y la persona dice que sí en
la web. Es lo que hacen las teles.

En este repositorio lo hacen `bibliotecas/red_puente.c` (guarda y usa la llave), `ventana/enlinea.pacto` (lo que se pide) y
`ventana/retro.pacto` (lo que se ve).

## Reglas

- Solo por https y comprobando el certificado. La llave no se manda nunca por http ni a otro servidor, y con ella no se siguen desvíos.
- La llave va en la cabecera `Authorization: Bearer LLAVE`. Nunca en la dirección, ni en un registro, ni en pantalla.
- Se guarda fuera de la carpeta de la música y, donde el sistema deje, solo para quien usa el ordenador. En Linux es
  `~/.config/chipnotik/cuenta`, con permisos 600, y si los permisos son otros no se usa.
- Lo que contesta la web no es de fiar: tope de tamaño, y el código y la llave se comprueban antes de usarlos.

## Conectarse

Todo es texto en UTF-8: una cosa por línea, y los datos separados por tabuladores. Las peticiones que cambian algo son `POST`.

1. `POST /api/escritorio/conecta`, con el cuerpo `que=linux`. Otros nombres: `amiga`, `amigaos4`, `morphos`, `windows`, `android`.
   Contesta una línea: código (`ABCD-EFGH`), secreto, segundos que vale, cada cuántos segundos preguntar, y la página donde se escribe.
2. El programa enseña el código y la dirección `chipnotik.freemem.space/conectar`. Si puede abrir un navegador, abre
   `/conectar?codigo=ABCD-EFGH`, que ya lo lleva puesto. En un Amiga vale con hacerlo desde el teléfono.
3. Cada tres segundos, `POST /api/escritorio/conecta/mira` con el secreto en la cabecera (`Authorization: Bearer SECRETO`) y el cuerpo vacío:
   - `espera`: todavía no ha dicho nada.
   - `llave`, la llave y el nombre de la cuenta: ya está. La llave se da una sola vez.
   - 404: ha dicho que no, o el código ha caducado.

## Con la llave

| Petición | Qué hace |
| --- | --- |
| `GET /api/escritorio/yo` | El nombre de la cuenta y, en las líneas siguientes, sus listas: código, título y cuántas llevan |
| `GET /api/escritorio/mias?p=1` | Las favoritas, como las demás listas: total y cuántas por página, y una por línea |
| `GET /api/escritorio/mias?lista=CÓDIGO` | Lo mismo, de una lista |
| `GET /api/escritorio/filtros/mias` | Los filtros de lo que hay en la cuenta: cuenta, lista y orden |
| `POST /api/escritorio/favorita/ID?pon=1` | La marca como favorita; con `pon=0`, la desmarca |
| `POST /api/escritorio/lista`, con `titulo=…&cancion=ID` | Crea una lista con esa canción dentro. Contesta su código |
| `POST /api/escritorio/lista/CÓDIGO/pon/ID` | La mete en esa lista. También `quita`, `sube` y `baja` |
| `POST /api/escritorio/lista`, con `unica=1` además | Si ya tiene una con ese título, da su código y le añade la canción, en vez de crear otra |
| `POST /api/escritorio/lista/CÓDIGO/nombre`, con `titulo=…` | Le cambia el nombre. Sin título, 422 |
| `POST /api/escritorio/lista/CÓDIGO/orden`, con `orden=ID,ID,…` | Pone esas en ese orden, en los sitios que ya ocupaban; las que no se nombran no se mueven |
| `POST /api/escritorio/lista/CÓDIGO/borra` | La borra |
| `GET /api/escritorio/i/ID`, sin llave | La ficha de una canción: líneas `+`, nombre y valor, y al final `=pagina` y su dirección |
| `POST /api/escritorio/sal` | Desconecta este programa |

`mias` admite además `q` (buscar), `orden` (`titulo`, `autor`, `maquina`) y `formatos`, como `canciones`: con `formatos` solo salen las
que ese programa sabe tocar, y no salen los vídeos. El `ID` de una demo lleva una `d` delante.

Las canciones se dan en siete columnas: número, título, autor, formato, máquina, juego y un `1` si es favorita. La séptima llega
también en `canciones` y `demos` si se manda la llave.

Para trabajar sin red, los cambios se apuntan y se mandan luego. Todos se pueden repetir sin que cambie nada, menos `sube` y `baja`:
para eso está `orden`. Un 404 en una lista es que ya no existe.

Un 401 quiere decir que la llave ya no vale, porque la han quitado desde el perfil: se borra, se dice y se vuelve al principio.

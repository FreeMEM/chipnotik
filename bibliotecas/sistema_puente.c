// Las preferencias, y lo que se puede elegir en este sistema y no en otros, para bibliotecas/sistema.pacto. Este es el de Linux: cada
// sistema tiene el suyo, y el programa enseña lo que aquí se le cuente sin saber qué es.
#include <SDL3/SDL.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

// Lo da bibliotecas/sdl_puente.c, que va siempre con este.
bool pacto_sdl_pon_salida(const char *nombre);
const char *pacto_sdl_salida(void);
// Lo da bibliotecas/mando_puente.c. En un programa que no lo lleve no está, y no se ofrece.
__attribute__((weak)) void pacto_mando_avisa(bool si);

// ---- Lo guardado: ~/.config/chipnotik/preferencias, una línea "clave=valor" por cada una.

#define CUANTAS 32
#define LARGO 300
#define TOPE (CUANTAS * (LARGO + 40))

static struct { char clave[32]; char valor[LARGO]; } guardadas[CUANTAS];
static int cuantas = -1;

static bool sitio(char *a, size_t cabe, bool crea) {
    const char *c = getenv("XDG_CONFIG_HOME"), *h = getenv("HOME");
    char base[3000];
    int n = c && *c == '/' ? snprintf(base, sizeof base, "%s", c) : h && *h == '/' ? snprintf(base, sizeof base, "%s/.config", h) : -1;
    if (n < 0 || (size_t)n >= sizeof base) return false;
    if (crea && mkdir(base, 0700) && errno != EEXIST) return false;
    n = snprintf(a, cabe, "%s/chipnotik", base);
    if (n < 0 || (size_t)n >= cabe) return false;
    if (crea && mkdir(a, 0700) && errno != EEXIST) return false;
    n = snprintf(a, cabe, "%s/chipnotik/preferencias", base);
    return n > 0 && (size_t)n < cabe;
}

// Ni vacía, ni con nada que parta la línea.
static bool es_clave(const char *c) {
    size_t n = strlen(c);
    if (!n || n >= sizeof guardadas[0].clave) return false;
    for (; *c; c++) if ((*c < 'a' || *c > 'z') && *c != '_') return false;
    return true;
}
static bool es_valor(const char *v) {
    if (strlen(v) >= LARGO) return false;
    for (; *v; v++) if ((unsigned char)*v < 32 || *v == 127) return false;
    return true;
}

static bool apunta(const char *clave, const char *valor) {
    if (!es_clave(clave) || !es_valor(valor)) return false;
    int i = 0;
    while (i < cuantas && strcmp(guardadas[i].clave, clave)) i++;
    if (i == CUANTAS) return false;
    if (i == cuantas) cuantas++;
    strcpy(guardadas[i].clave, clave);
    strcpy(guardadas[i].valor, valor);
    return true;
}

static void lee_guardadas(void) {
    if (cuantas >= 0) return;
    cuantas = 0;
    char s[3200], b[TOPE + 1];
    struct stat e;
    if (!sitio(s, sizeof s, false)) return;
    int f = open(s, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
    if (f < 0) return;
    size_t n = 0;
    if (!fstat(f, &e) && S_ISREG(e.st_mode)) {
        ssize_t k;
        while (n < TOPE && (k = read(f, b + n, TOPE - n)) > 0) n += (size_t)k;
    }
    close(f);
    b[n] = 0;
    for (char *l = b, *sigue; l && *l; l = sigue) {
        sigue = strchr(l, '\n');
        if (sigue) *sigue++ = 0;
        char *v = strchr(l, '=');
        if (v) { *v++ = 0; apunta(l, v); }
    }
}

// Lo guardado con esa clave, o "" si no hay nada.
static const char *lee(const char *clave) {
    lee_guardadas();
    for (int i = 0; i < cuantas; i++) if (!strcmp(guardadas[i].clave, clave)) return guardadas[i].valor;
    return "";
}

const uint8_t *pacto_sistema_lee(const uint8_t *clave) { return (const uint8_t *)lee((const char *)clave); }

// Lo guarda para la próxima vez. Se escribe aparte y se cambia de golpe: si algo falla, queda lo de antes.
bool pacto_sistema_guarda(const uint8_t *clave, const uint8_t *valor) {
    lee_guardadas();
    char s[3200], t[3210];
    if (!apunta((const char *)clave, (const char *)valor) || !sitio(s, sizeof s, true)) return false;
    snprintf(t, sizeof t, "%s.nuevo", s);
    unlink(t);
    int f = open(t, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (f < 0) return false;
    bool bien = true;
    for (int i = 0; i < cuantas && bien; i++) bien = dprintf(f, "%s=%s\n", guardadas[i].clave, guardadas[i].valor) > 0;
    bien = !close(f) && bien;
    if (!bien || rename(t, s)) { unlink(t); return false; }
    return true;
}

// ---- Lo de este sistema

static char texto[16384];
static size_t lleva;

// Una línea: qué es ("si-no" o "una-de"), su clave, el letrero que la encabeza, su valor, si está puesta y lo que dice.
static void linea(const char *que, const char *clave, const char *grupo, const char *valor, bool puesta, const char *dice) {
    if (!es_valor(valor) || !es_valor(dice)) return;
    int n = snprintf(texto + lleva, sizeof texto - lleva, "%s\t%s\t%s\t%s\t%s\t%s\n", que, clave, grupo, valor, puesta ? "si" : "no", dice);
    if (n > 0 && (size_t)n < sizeof texto - lleva) lleva += (size_t)n; else texto[lleva] = 0;
}

const uint8_t *pacto_sistema_opciones(void) {
    lleva = 0;
    texto[0] = 0;
    const char *va = pacto_sdl_salida();
    linea("una-de", "salida", "Salida de sonido", "", !*va, "La del sistema");
    int n = 0;
    bool esta = !*va;
    SDL_AudioDeviceID *l = SDL_GetAudioPlaybackDevices(&n);
    for (int i = 0; l && i < n && i < 24; i++) {
        const char *a = SDL_GetAudioDeviceName(l[i]);
        bool ya = !a || !*a;
        // Dos con el mismo nombre no se distinguen: se enseña una.
        for (int j = 0; j < i && !ya; j++) { const char *b = SDL_GetAudioDeviceName(l[j]); ya = b && !strcmp(a, b); }
        if (!ya) { linea("una-de", "salida", "Salida de sonido", a, !strcmp(a, va), a); esta = esta || !strcmp(a, va); }
    }
    SDL_free(l);
    // La elegida puede no estar enchufada: mientras, suena por la del sistema.
    if (!esta) {
        char d[LARGO];
        if ((size_t)snprintf(d, sizeof d, "%s (sin conectar)", va) < sizeof d) linea("una-de", "salida", "Salida de sonido", va, true, d);
    }
    if (pacto_mando_avisa) linea("si-no", "avisa", "En el escritorio", "si", !strcmp(lee("avisa"), "si"), "Avisar al cambiar de canción");
    return (const uint8_t *)texto;
}

// Hace que valga desde ahora mismo. Da falso si no puede.
static bool pon(const char *clave, const char *valor) {
    if (!strcmp(clave, "salida")) return pacto_sdl_pon_salida(valor);
    if (!strcmp(clave, "avisa")) { if (pacto_mando_avisa) pacto_mando_avisa(!strcmp(valor, "si")); return pacto_mando_avisa; }
    return false;
}

bool pacto_sistema_pon(const uint8_t *clave, const uint8_t *valor) { return pon((const char *)clave, (const char *)valor); }

// Pone lo que se guardó la última vez. Hay que llamarla con el sonido ya abierto.
void pacto_sistema_empieza(void) {
    const char *s = lee("salida"), *a = lee("avisa");
    if (*s) pon("salida", s);
    if (*a) pon("avisa", a);
}

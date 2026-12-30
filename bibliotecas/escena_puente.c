// El vídeo para bibliotecas/escena.pacto. Lo pone otro programa, chipnotik-video, que está al lado de este y no tiene ventana: se
// le escriben órdenes, él cuenta cómo va, una línea cada vez, y deja los cuadros en una memoria compartida, de donde los toma
// bibliotecas/sdl_puente.c. Si no está, el vídeo se abre en el navegador.
#include "escena_memoria.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

// Son de Linux, y la biblioteca de C solo los enseña si se piden antes de la primera cabecera, que aquí la pone otro.
extern int memfd_create(const char *, unsigned);
#include <linux/memfd.h>
#ifndef F_ADD_SEALS
#define F_ADD_SEALS 1033
#define F_SEAL_SEAL 1
#define F_SEAL_SHRINK 2
#define F_SEAL_GROW 4
#endif

extern char **environ;

typedef struct PactoEscena {
    pid_t pid;
    int a, de;
    char b[1024];
    size_t n;
    char *raiz;
    EscenaMemoria *m;
} PactoEscena;

// La que se está viendo: hay una como mucho.
static EscenaMemoria *a_la_vista;

// El último cuadro, si ha llegado alguno: da su número y dónde está. Lo escribe otro programa: el tamaño se comprueba.
uint32_t pacto_escena_cuadro(const uint32_t **px, int *an, int *al) {
    if (!a_la_vista) return 0;
    uint32_t u = atomic_load_explicit(&a_la_vista->ultimo, memory_order_acquire), k = u & 3;
    if (!u || k > 2) return 0;
    int a = a_la_vista->mide[k].an, b = a_la_vista->mide[k].al;
    if (a < 1 || b < 1 || a > ESCENA_MAX_ANCHO || b > ESCENA_MAX_ALTO) return 0;
    *px = a_la_vista->px[k];
    *an = a;
    *al = b;
    return u;
}

static void acaba(PactoEscena *e) {
    if (e->a >= 0) close(e->a);
    if (e->de >= 0) close(e->de);
    // Al cerrarle la entrada se va solo; si no, se le dice.
    if (e->pid > 0) { kill(e->pid, SIGTERM); waitpid(e->pid, NULL, 0); }
    e->a = e->de = -1;
    e->pid = 0;
    e->n = 0;
    if (e->m) { if (a_la_vista == e->m) a_la_vista = NULL; munmap(e->m, sizeof *e->m); }
    e->m = NULL;
}

// La memoria para los cuadros. Va sellada: el otro programa no puede encogerla, que aquí sería caerse al leer.
static int pide_memoria(PactoEscena *e) {
    int f = memfd_create("chipnotik-video", MFD_CLOEXEC | MFD_ALLOW_SEALING);
    if (f < 0) return -1;
    if (ftruncate(f, sizeof *e->m) || fcntl(f, F_ADD_SEALS, F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_SEAL)) { close(f); return -1; }
    void *m = mmap(NULL, sizeof *e->m, PROT_READ, MAP_SHARED, f, 0);
    if (m == MAP_FAILED) { close(f); return -1; }
    e->m = m;
    a_la_vista = m;
    return f;
}
// `raiz` es la carpeta de la música, la única de la que podrá enseñar ficheros.
PactoEscena *pacto_escena_abre(const uint8_t *raiz) {
    PactoEscena *e = calloc(1, sizeof *e);
    if (!e) return NULL;
    e->a = e->de = -1;
    e->raiz = strdup((const char *)raiz);
    if (!e->raiz) { free(e); return NULL; }
    return e;
}
void pacto_escena_cierra(PactoEscena *e) { if (e) { acaba(e); free(e->raiz); free(e); } }
void pacto_escena_quita(PactoEscena *e) { acaba(e); }

// Una tubería que no heredan los programas que se lancen.
static int tubo(int t[2]) {
    if (pipe(t)) return -1;
    fcntl(t[0], F_SETFD, FD_CLOEXEC);
    fcntl(t[1], F_SETFD, FD_CLOEXEC);
    return 0;
}

static pid_t lanza(char *const v[], int entra, int sale, int memoria) {
    posix_spawn_file_actions_t f;
    posix_spawn_file_actions_init(&f);
    if (entra >= 0) posix_spawn_file_actions_adddup2(&f, entra, 0);
    if (sale >= 0) posix_spawn_file_actions_adddup2(&f, sale, 1);
    if (memoria >= 0) posix_spawn_file_actions_adddup2(&f, memoria, 3);
    pid_t p = 0;
    if (posix_spawnp(&p, v[0], &f, NULL, v, environ)) p = 0;
    posix_spawn_file_actions_destroy(&f);
    return p;
}

// Una orden, de las que cuenta bibliotecas/video.c.
bool pacto_escena_manda(PactoEscena *e, const uint8_t *orden) {
    if (e->a < 0) return false;
    size_t n = strlen((const char *)orden);
    signal(SIGPIPE, SIG_IGN);
    return write(e->a, orden, n) == (ssize_t)n && write(e->a, "\n", 1) == 1;
}

// Abre una dirección, un fichero o una carpeta con lo que tenga puesto el escritorio.
bool pacto_escena_fuera(const uint8_t *que) {
    char *v[] = { "xdg-open", (char *)que, NULL };
    pid_t p = lanza(v, -1, -1, -1);
    if (p <= 0) return false;
    waitpid(p, NULL, 0);
    return true;
}

// Enseña una página o un fichero, poniendo en marcha el programa de vídeo si no lo está. Da 1 si va, 2 si se ha abierto `fuera` con el
// programa que tenga puesto el escritorio y 0 si no hay manera.
int32_t pacto_escena_ve(PactoEscena *e, const uint8_t *orden, const uint8_t *fuera) {
    if (e->pid > 0 && pacto_escena_manda(e, orden)) return 1;
    acaba(e);
    char ruta[4096];
    ssize_t k = readlink("/proc/self/exe", ruta, sizeof ruta - 32);
    if (k > 0) {
        ruta[k] = 0;
        char *u = strrchr(ruta, '/');
        strcpy(u ? u + 1 : ruta, "chipnotik-video");
    }
    int ida[2], vuelta[2];
    if (k > 0 && !access(ruta, X_OK) && !tubo(ida)) {
        if (tubo(vuelta)) { close(ida[0]); close(ida[1]); return 0; }
        int m = pide_memoria(e);
        char *v[] = { ruta, e->raiz, NULL };
        if (m >= 0) e->pid = lanza(v, ida[0], vuelta[1], m);
        if (m >= 0) close(m);
        close(ida[0]);
        close(vuelta[1]);
        e->a = ida[1];
        e->de = vuelta[0];
        fcntl(e->de, F_SETFL, O_NONBLOCK);
        if (e->pid > 0 && pacto_escena_manda(e, orden)) return 1;
        acaba(e);
    }
    return pacto_escena_fuera(fuera) ? 2 : 0;
}

// Lo que ocupa un fichero, o -1.
int64_t pacto_escena_ocupa(const uint8_t *ruta) {
    struct stat s;
    return stat((const char *)ruta, &s) || !S_ISREG(s.st_mode) ? -1 : (int64_t)s.st_size;
}

// Lo siguiente que cuenta: 0 nada, 1 por dónde va (segundos, duración y si suena), 2 ha acabado, 3 no se puede ver, 4 el programa de vídeo se ha ido,
// 5 la página quiere toda la pantalla, 6 la página la deja.
int32_t pacto_escena_mira(PactoEscena *e, double *d) {
    if (e->de < 0) return 0;
    for (;;) {
        char *fin = memchr(e->b, '\n', e->n);
        if (fin) {
            *fin = 0;
            int estado, an = 0, al = 0, r = 0;
            if (sscanf(e->b, "va %lf %lf %d %d %d", d, d + 1, &estado, &an, &al) >= 3) {
                // Los tiempos vienen de una página: ni negativos, ni infinitos, ni de más de once días.
                for (int k = 0; k < 2; k++) if (!(d[k] >= 0 && d[k] < 1e6)) d[k] = 0;
                d[2] = estado == 1 ? 1 : estado == 2 ? 0 : 2;
                if (an < 1 || al < 1 || an > 99999 || al > 99999) an = al = 0;
                d[3] = an; d[4] = al;
                r = 1;
            } else if (!strcmp(e->b, "fin")) r = 2;
            else if (!strcmp(e->b, "fallo")) r = 3;
            else if (!strcmp(e->b, "completa")) r = 5;
            else if (!strcmp(e->b, "encoge")) r = 6;
            size_t va = (size_t)(fin - e->b) + 1;
            memmove(e->b, e->b + va, e->n -= va);
            if (r) return r;
            continue;
        }
        if (e->n == sizeof e->b) e->n = 0;
        ssize_t k = read(e->de, e->b + e->n, sizeof e->b - e->n);
        if (k > 0) { e->n += (size_t)k; continue; }
        if (k < 0 && errno == EINTR) continue;
        if (k < 0) return 0;
        acaba(e);
        return 4;
    }
}

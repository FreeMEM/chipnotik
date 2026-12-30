// La ventana de vídeo para bibliotecas/escena.pacto. La pone otro programa, chipnotik-video, que está al lado de este: se le
// escriben órdenes y él cuenta cómo va, una línea cada vez. Si no está, el vídeo se abre en el navegador.
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

typedef struct PactoEscena {
    pid_t pid;
    int a, de;
    char b[1024];
    size_t n;
    char *raiz;
} PactoEscena;

static void acaba(PactoEscena *e) {
    if (e->a >= 0) close(e->a);
    if (e->de >= 0) close(e->de);
    // Al cerrarle la entrada se va solo; si no, se le dice.
    if (e->pid > 0) { kill(e->pid, SIGTERM); waitpid(e->pid, NULL, 0); }
    e->a = e->de = -1;
    e->pid = 0;
    e->n = 0;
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

static pid_t lanza(char *const v[], int entra, int sale) {
    posix_spawn_file_actions_t f;
    posix_spawn_file_actions_init(&f);
    if (entra >= 0) posix_spawn_file_actions_adddup2(&f, entra, 0);
    if (sale >= 0) posix_spawn_file_actions_adddup2(&f, sale, 1);
    pid_t p = 0;
    if (posix_spawnp(&p, v[0], &f, NULL, v, environ)) p = 0;
    posix_spawn_file_actions_destroy(&f);
    return p;
}

// Una orden: "ve DIRECCION", "abre FICHERO", "para", "sigue", "salta SEGUNDOS", "volumen TANTO".
bool pacto_escena_manda(PactoEscena *e, const uint8_t *orden) {
    if (e->a < 0) return false;
    size_t n = strlen((const char *)orden);
    signal(SIGPIPE, SIG_IGN);
    return write(e->a, orden, n) == (ssize_t)n && write(e->a, "\n", 1) == 1;
}

// Enseña una página o un fichero en la ventana de vídeo, abriéndola si no está. Da 1 si va, 2 si se ha abierto `fuera` con el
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
        char *v[] = { ruta, e->raiz, NULL };
        e->pid = lanza(v, ida[0], vuelta[1]);
        close(ida[0]);
        close(vuelta[1]);
        e->a = ida[1];
        e->de = vuelta[0];
        fcntl(e->de, F_SETFL, O_NONBLOCK);
        if (e->pid > 0 && pacto_escena_manda(e, orden)) return 1;
        acaba(e);
    }
    char *v[] = { "xdg-open", (char *)fuera, NULL };
    pid_t p = lanza(v, -1, -1);
    if (p <= 0) return 0;
    waitpid(p, NULL, 0);
    return 2;
}

// Lo siguiente que cuenta: 0 nada, 1 por dónde va (segundos, duración y si suena), 2 ha acabado, 3 no se puede ver, 4 han cerrado la ventana.
int32_t pacto_escena_mira(PactoEscena *e, double *d) {
    if (e->de < 0) return 0;
    for (;;) {
        char *fin = memchr(e->b, '\n', e->n);
        if (fin) {
            *fin = 0;
            int estado, r = 0;
            if (sscanf(e->b, "va %lf %lf %d", d, d + 1, &estado) == 3) {
                // Los tiempos vienen de una página: ni negativos, ni infinitos, ni de más de once días.
                for (int k = 0; k < 2; k++) if (!(d[k] >= 0 && d[k] < 1e6)) d[k] = 0;
                d[2] = estado == 1 ? 1 : estado == 2 ? 0 : 2;
                r = 1;
            } else if (!strcmp(e->b, "fin")) r = 2;
            else if (!strcmp(e->b, "fallo")) r = 3;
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

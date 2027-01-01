// La red para bibliotecas/red.pacto, con libcurl: se pide un fichero, y se pregunta de vez en cuando si ha llegado. No para el
// programa ni usa otros hilos suyos. Solo https, salvo para probar contra este mismo ordenador.
#include <curl/curl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>

#define A_LA_VEZ 6

typedef struct {
    CURL *c;
    char *d;
    size_t n, cabe, tope;
    int estado; // -1 libre, 0 en marcha, 1 llegó, 2 no está, 3 falló, 4 la llave no vale
    struct curl_slist *cab;
} Peticion;

// La llave de la cuenta, si este programa está conectado a una, y el secreto con el que se pide mientras tanto. Solo se mandan a
// la web de Chipnotik, en la cabecera y sin seguir a ningún otro sitio.
#define LARGO_LLAVE 80
typedef struct PactoRed {
    CURLM *m;
    Peticion p[A_LA_VEZ];
    char llave[LARGO_LLAVE + 1], secreto[LARGO_LLAVE + 1];
} PactoRed;

// La web de Chipnotik, o una de pruebas en este mismo ordenador: tras los dos puntos, solo el número del puerto. Otra cosa se ignora.
static const char *casa(void) {
    const char *e = getenv("CHIPNOTIK_WEB");
    if (e && !strncmp(e, "http://127.0.0.1:", 17) && e[17] && !e[17 + strspn(e + 17, "0123456789")]) return e;
    return "https://chipnotik.freemem.space";
}
const uint8_t *pacto_red_casa(void) { return (const uint8_t *)casa(); }
// Qué Chipnotik es, para que la cuenta lo enseñe con su nombre.
const uint8_t *pacto_red_que(void) { return (const uint8_t *)"linux"; }

PactoRed *pacto_red_abre(void) {
    if (curl_global_init(CURL_GLOBAL_DEFAULT)) return NULL;
    PactoRed *r = calloc(1, sizeof *r);
    if (r) r->m = curl_multi_init();
    if (!r || !r->m) { free(r); return NULL; }
    for (int i = 0; i < A_LA_VEZ; i++) r->p[i].estado = -1;
    return r;
}

void pacto_red_suelta(PactoRed *r, int32_t i) {
    if (i < 0 || i >= A_LA_VEZ) return;
    Peticion *p = &r->p[i];
    if (p->c) { curl_multi_remove_handle(r->m, p->c); curl_easy_cleanup(p->c); }
    curl_slist_free_all(p->cab);
    free(p->d);
    memset(p, 0, sizeof *p);
    p->estado = -1;
}

void pacto_red_cierra(PactoRed *r) {
    if (!r) return;
    for (int i = 0; i < A_LA_VEZ; i++) pacto_red_suelta(r, i);
    curl_multi_cleanup(r->m);
    explicit_bzero(r->llave, sizeof r->llave);
    explicit_bzero(r->secreto, sizeof r->secreto);
    free(r);
}

static size_t llega(char *d, size_t uno, size_t n, void *quien) {
    Peticion *p = quien;
    (void)uno;
    if (p->n + n > p->tope) return 0;
    if (p->n + n > p->cabe) {
        size_t c = (p->n + n) * 2;
        char *q = realloc(p->d, c);
        if (!q) return 0;
        p->d = q;
        p->cabe = c;
    }
    memcpy(p->d + p->n, d, n);
    p->n += n;
    return n;
}

static int32_t empieza(PactoRed *r, const char *url, int64_t tope, const char *con, const char *cuerpo) {
    int i = 0;
    while (i < A_LA_VEZ && r->p[i].estado != -1) i++;
    if (i == A_LA_VEZ) return -1;
    Peticion *p = &r->p[i];
    if (!(p->c = curl_easy_init())) return -1;
    p->tope = (size_t)tope;
    p->estado = 0;
    const char *por = strncmp(casa(), "http://", 7) ? "https" : "http,https";
    curl_easy_setopt(p->c, CURLOPT_URL, url);
    curl_easy_setopt(p->c, CURLOPT_PROTOCOLS_STR, por);
    curl_easy_setopt(p->c, CURLOPT_REDIR_PROTOCOLS_STR, por);
    curl_easy_setopt(p->c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(p->c, CURLOPT_MAXREDIRS, 3L);
    curl_easy_setopt(p->c, CURLOPT_USERAGENT, "Chipnotik");
    curl_easy_setopt(p->c, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(p->c, CURLOPT_CONNECTTIMEOUT, 15L);
    // Si en 25 segundos no llega nada, se deja.
    curl_easy_setopt(p->c, CURLOPT_LOW_SPEED_LIMIT, 1L);
    curl_easy_setopt(p->c, CURLOPT_LOW_SPEED_TIME, 25L);
    curl_easy_setopt(p->c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(p->c, CURLOPT_WRITEFUNCTION, llega);
    curl_easy_setopt(p->c, CURLOPT_WRITEDATA, p);
    curl_easy_setopt(p->c, CURLOPT_PRIVATE, p);
    if (con) {
        char c[LARGO_LLAVE + 32];
        snprintf(c, sizeof c, "Authorization: Bearer %s", con);
        p->cab = curl_slist_append(NULL, c);
        explicit_bzero(c, sizeof c);
        if (!p->cab) { pacto_red_suelta(r, i); return -1; }
        curl_easy_setopt(p->c, CURLOPT_HTTPHEADER, p->cab);
    }
    // Lo que va a la cuenta no sigue a otra dirección, aunque se lo digan.
    if (con || cuerpo) curl_easy_setopt(p->c, CURLOPT_FOLLOWLOCATION, 0L);
    if (cuerpo) {
        curl_easy_setopt(p->c, CURLOPT_POSTFIELDSIZE, (long)strlen(cuerpo));
        curl_easy_setopt(p->c, CURLOPT_COPYPOSTFIELDS, cuerpo);
    }
    if (curl_multi_add_handle(r->m, p->c)) { pacto_red_suelta(r, i); return -1; }
    return i;
}

// Empieza a bajar una dirección, de hasta `tope` bytes. Da su número, o -1 si ya hay demasiadas en marcha.
int32_t pacto_red_pide(PactoRed *r, const uint8_t *url, int64_t tope) { return empieza(r, (const char *)url, tope, NULL, NULL); }

// Pide algo a la web de Chipnotik en nombre de la cuenta: `ruta` empieza por "/api/escritorio/". `con` es 0 para nada, 1 para la
// llave si la hay, y 2 para el secreto. Con `manda`, se le envía `cuerpo`.
int32_t pacto_red_pide_mia(PactoRed *r, const uint8_t *ruta, int32_t con, bool manda, const uint8_t *cuerpo, int64_t tope) {
    char url[4096];
    if (strncmp((const char *)ruta, "/api/escritorio/", 16)) return -1;
    int n = snprintf(url, sizeof url, "%s%s", casa(), (const char *)ruta);
    if (n < 0 || (size_t)n >= sizeof url) return -1;
    const char *que = con == 1 ? r->llave : con == 2 ? r->secreto : "";
    return empieza(r, url, tope, *que ? que : NULL, manda ? (const char *)cuerpo : NULL);
}

// ---- La llave, guardada fuera de la carpeta de la música y solo para quien usa el ordenador

static bool es_llave(const char *t) {
    size_t n = strlen(t);
    if (n < 20 || n > LARGO_LLAVE) return false;
    for (; *t; t++) if (!((*t >= 'a' && *t <= 'z') || (*t >= 'A' && *t <= 'Z') || (*t >= '0' && *t <= '9'))) return false;
    return true;
}

// Dónde va: ~/.config/chipnotik/cuenta, y con otro nombre al probar contra este ordenador, para no perder la buena.
static bool sitio_llave(char *a, size_t cabe, bool crea) {
    const char *c = getenv("XDG_CONFIG_HOME"), *h = getenv("HOME");
    char base[3000];
    int n = c && *c == '/' ? snprintf(base, sizeof base, "%s", c) : h && *h == '/' ? snprintf(base, sizeof base, "%s/.config", h) : -1;
    if (n < 0 || (size_t)n >= sizeof base) return false;
    if (crea && mkdir(base, 0700) && errno != EEXIST) return false;
    n = snprintf(a, cabe, "%s/chipnotik", base);
    if (n < 0 || (size_t)n >= cabe) return false;
    if (crea && mkdir(a, 0700) && errno != EEXIST) return false;
    n = snprintf(a, cabe, "%s/chipnotik/%s", base, strncmp(casa(), "http://", 7) ? "cuenta" : "cuenta-de-pruebas");
    return n > 0 && (size_t)n < cabe;
}

bool pacto_red_hay_llave(PactoRed *r) { return *r->llave != 0; }

// Lee la que haya guardada. Si el fichero no es suyo, es un enlace o lo puede leer alguien más, como si no estuviera.
bool pacto_red_lee_llave(PactoRed *r) {
    char s[3200], b[LARGO_LLAVE + 2] = "";
    struct stat e;
    if (!sitio_llave(s, sizeof s, false)) return false;
    int f = open(s, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
    if (f < 0) return false;
    ssize_t n = -1;
    if (!fstat(f, &e) && S_ISREG(e.st_mode) && e.st_uid == getuid() && !(e.st_mode & 077)) n = read(f, b, sizeof b - 1);
    close(f);
    if (n > 0) { b[n] = 0; b[strcspn(b, "\n")] = 0; if (es_llave(b)) strcpy(r->llave, b); }
    explicit_bzero(b, sizeof b);
    return *r->llave != 0;
}

// La usa desde ya y la guarda para la próxima vez. Da falso si no la ha podido guardar: vale hasta que se cierre el programa.
bool pacto_red_pon_llave(PactoRed *r, const uint8_t *llave) {
    char s[3200], t[3220];
    if (!es_llave((const char *)llave)) return false;
    strcpy(r->llave, (const char *)llave);
    if (!sitio_llave(s, sizeof s, true)) return false;
    snprintf(t, sizeof t, "%s.nueva", s);
    unlink(t);
    int f = open(t, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (f < 0) return false;
    size_t n = strlen(r->llave);
    bool bien = write(f, r->llave, n) == (ssize_t)n && write(f, "\n", 1) == 1 && !fsync(f);
    bien = !close(f) && bien;
    if (bien && !rename(t, s)) return true;
    unlink(t);
    return false;
}

void pacto_red_olvida_llave(PactoRed *r) {
    char s[3200];
    explicit_bzero(r->llave, sizeof r->llave);
    if (sitio_llave(s, sizeof s, false)) unlink(s);
}

bool pacto_red_pon_secreto(PactoRed *r, const uint8_t *secreto) {
    explicit_bzero(r->secreto, sizeof r->secreto);
    if (!es_llave((const char *)secreto)) return false;
    strcpy(r->secreto, (const char *)secreto);
    return true;
}

// Cómo va una: 0 en marcha, 1 ha llegado, 2 allí no está, 3 no se ha podido, 4 la llave ya no vale.
int32_t pacto_red_mira(PactoRed *r, int32_t i) {
    if (i < 0 || i >= A_LA_VEZ || r->p[i].estado < 0) return 3;
    int quedan;
    curl_multi_perform(r->m, &quedan);
    for (CURLMsg *m; (m = curl_multi_info_read(r->m, &quedan));) {
        if (m->msg != CURLMSG_DONE) continue;
        Peticion *p;
        long http = 0;
        curl_easy_getinfo(m->easy_handle, CURLINFO_PRIVATE, (char **)&p);
        curl_easy_getinfo(m->easy_handle, CURLINFO_RESPONSE_CODE, &http);
        p->estado = m->data.result != CURLE_OK ? 3 : http == 200 ? 1 : http == 404 ? 2 : http == 401 ? 4 : 3;
    }
    return r->p[i].estado;
}

// Crea una carpeta, si no está.
bool pacto_red_carpeta(const uint8_t *ruta) { return !mkdir((const char *)ruta, 0755) || errno == EEXIST; }

int64_t pacto_red_largo(PactoRed *r, int32_t i) { return i < 0 || i >= A_LA_VEZ ? 0 : (int64_t)r->p[i].n; }

// Copia a `a` lo que hay desde `de`, como mucho 4096 bytes. Da cuántos.
int32_t pacto_red_copia(PactoRed *r, int32_t i, int64_t de, uint8_t *a) {
    if (i < 0 || i >= A_LA_VEZ || de < 0 || (size_t)de >= r->p[i].n) return 0;
    size_t n = r->p[i].n - (size_t)de;
    if (n > 4096) n = 4096;
    memcpy(a, r->p[i].d + de, n);
    return (int32_t)n;
}

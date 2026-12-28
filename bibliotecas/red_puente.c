// La red para bibliotecas/red.pacto, con libcurl: se pide un fichero, y se pregunta de vez en cuando si ha llegado. No para el
// programa ni usa otros hilos suyos. Solo https, salvo para probar contra este mismo ordenador.
#include <curl/curl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

#define A_LA_VEZ 6

typedef struct {
    CURL *c;
    char *d;
    size_t n, cabe, tope;
    int estado; // -1 libre, 0 en marcha, 1 llegó, 2 no está, 3 falló
} Peticion;

typedef struct PactoRed {
    CURLM *m;
    Peticion p[A_LA_VEZ];
} PactoRed;

static const char *casa(void) {
    const char *e = getenv("CHIPNOTIK_WEB");
    return e && !strncmp(e, "http://127.0.0.1:", 17) ? e : "https://chipnotik.freemem.space";
}
const uint8_t *pacto_red_casa(void) { return (const uint8_t *)casa(); }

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
    free(p->d);
    memset(p, 0, sizeof *p);
    p->estado = -1;
}

void pacto_red_cierra(PactoRed *r) {
    if (!r) return;
    for (int i = 0; i < A_LA_VEZ; i++) pacto_red_suelta(r, i);
    curl_multi_cleanup(r->m);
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

// Empieza a bajar una dirección, de hasta `tope` bytes. Da su número, o -1 si ya hay demasiadas en marcha.
int32_t pacto_red_pide(PactoRed *r, const uint8_t *url, int64_t tope) {
    int i = 0;
    while (i < A_LA_VEZ && r->p[i].estado != -1) i++;
    if (i == A_LA_VEZ) return -1;
    Peticion *p = &r->p[i];
    if (!(p->c = curl_easy_init())) return -1;
    p->tope = (size_t)tope;
    p->estado = 0;
    const char *por = strncmp(casa(), "http://", 7) ? "https" : "http,https";
    curl_easy_setopt(p->c, CURLOPT_URL, (const char *)url);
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
    if (curl_multi_add_handle(r->m, p->c)) { pacto_red_suelta(r, i); return -1; }
    return i;
}

// Cómo va una: 0 en marcha, 1 ha llegado, 2 allí no está, 3 no se ha podido.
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
        p->estado = m->data.result != CURLE_OK ? 3 : http == 200 ? 1 : http == 404 ? 2 : 3;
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

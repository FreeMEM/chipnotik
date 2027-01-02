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
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>

#define A_LA_VEZ 6

typedef struct {
    CURL *c;
    char *d;
    size_t n, cabe, tope;
    int estado; // -1 libre, 0 en marcha, 1 llegó, 2 no está, 3 falló, 4 la llave no vale, 5 dice que no, 6 ese sitio descansa
    struct curl_slist *cab;
    char sitio[140]; // de quién es, con su puerto; vacío si es la web de Chipnotik
    char motivo[160]; // si falló, por qué
} Peticion;

// Los sitios de otros que han contestado que se les pide demasiado (429 o 503). Hasta que pase un rato no se les pide nada: se
// contesta aquí, sin llamarlos. La pausa es lo que digan ellos, y como poco cinco minutos, el doble cada vez seguida hasta dos
// horas. Se le suma algo al azar para que no vuelvan todos los Chipnotik a la vez. Se olvida al cerrar el programa.
#ifndef PAUSA
#define PAUSA 300
#endif
#define SITIOS 4
// Segundos sin que llegue nada antes de dejarlo.
#ifndef CALLADO
#define CALLADO 25
#endif
typedef struct {
    char sitio[140];
    int64_t hasta;
    int veces;
} Descanso;

// La llave de la cuenta, si este programa está conectado a una, y el secreto con el que se pide mientras tanto. Solo se mandan a
// la web de Chipnotik, en la cabecera y sin seguir a ningún otro sitio.
#define LARGO_LLAVE 80
typedef struct PactoRed {
    CURLM *m;
    Peticion p[A_LA_VEZ];
    char llave[LARGO_LLAVE + 1], secreto[LARGO_LLAVE + 1];
    Descanso d[SITIOS];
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

// Segundos que no van para atrás, y que también cuentan con el ordenador dormido.
static int64_t segundos(void) {
    struct timespec t;
    return clock_gettime(CLOCK_BOOTTIME, &t) ? 0 : (int64_t)t.tv_sec;
}

// El sitio de una dirección, "modland.com:443". Da falso si no se entiende o no cabe.
static bool sitio_de(const char *url, char *a, size_t cabe) {
    char *h = NULL, *p = NULL;
    int n = -1;
    CURLU *u = curl_url();
    if (u && !curl_url_set(u, CURLUPART_URL, url, 0) && !curl_url_get(u, CURLUPART_HOST, &h, 0) && !curl_url_get(u, CURLUPART_PORT, &p, CURLU_DEFAULT_PORT)) n = snprintf(a, cabe, "%s:%s", h, p);
    curl_free(h);
    curl_free(p);
    curl_url_cleanup(u);
    if (n > 0 && (size_t)n < cabe) return true;
    *a = 0;
    return false;
}

static Descanso *descanso_de(PactoRed *r, const char *sitio) {
    for (int i = 0; *sitio && i < SITIOS; i++) if (!strcasecmp(r->d[i].sitio, sitio)) return &r->d[i];
    return NULL;
}

// Lo que ha pedido esperar: segundos, o una fecha. Como mucho, un día.
static int64_t lo_que_pide(CURL *c) {
    struct curl_header *h;
    if (curl_easy_header(c, "Retry-After", 0, CURLH_HEADER, -1, &h)) return 0;
    char *fin;
    long long s = strtoll(h->value, &fin, 10);
    if (fin == h->value) {
        time_t t = curl_getdate(h->value, NULL);
        s = t == (time_t)-1 ? 0 : (long long)t - (long long)time(NULL);
    }
    return s < 0 ? 0 : s > 86400 ? 86400 : s;
}

static void a_descansar(PactoRed *r, const char *sitio, int64_t pide) {
    Descanso *d = descanso_de(r, sitio);
    if (!d) {
        // Si no caben más, se olvida el que antes acaba.
        d = &r->d[0];
        for (int i = 1; i < SITIOS; i++) if (r->d[i].hasta < d->hasta) d = &r->d[i];
        memset(d, 0, sizeof *d);
        snprintf(d->sitio, sizeof d->sitio, "%s", sitio);
    }
    int64_t ahora = segundos(), pausa = 0;
    // Si ya descansa es que esta iba de camino: no cuenta como otra vez.
    if (d->hasta <= ahora) {
        pausa = PAUSA;
        for (int i = 0; i < d->veces && pausa < PAUSA * 24; i++) pausa *= 2;
        if (pausa > PAUSA * 24) pausa = PAUSA * 24;
        d->veces++;
    }
    if (pide > pausa) pausa = pide;
    struct timespec t = {0};
    clock_gettime(CLOCK_REALTIME, &t);
    int64_t hasta = ahora + pausa + (t.tv_nsec / 1000) % (PAUSA / 2 + 1);
    if (pausa && hasta > d->hasta) d->hasta = hasta;
}

// Cuántos segundos le quedan de descanso al sitio de esta dirección; 0, ninguno.
int64_t pacto_red_descansa(PactoRed *r, const uint8_t *url) {
    char s[140];
    sitio_de((const char *)url, s, sizeof s);
    const Descanso *d = descanso_de(r, s);
    int64_t n = d ? d->hasta - segundos() : 0;
    return n > 0 ? n : 0;
}

static int32_t empieza(PactoRed *r, const char *url, int64_t tope, const char *con, const char *cuerpo) {
    int i = 0;
    while (i < A_LA_VEZ && r->p[i].estado != -1) i++;
    if (i == A_LA_VEZ) return -1;
    Peticion *p = &r->p[i];
    char mia[140];
    if (sitio_de(url, p->sitio, sizeof p->sitio) && sitio_de(casa(), mia, sizeof mia) && !strcasecmp(p->sitio, mia)) *p->sitio = 0;
    if (*p->sitio && pacto_red_descansa(r, (const uint8_t *)url)) { p->estado = 6; return i; }
    if (!(p->c = curl_easy_init())) return -1;
    p->tope = (size_t)tope;
    p->estado = 0;
    const char *por = strncmp(casa(), "http://", 7) ? "https" : "http,https";
    curl_easy_setopt(p->c, CURLOPT_URL, url);
    curl_easy_setopt(p->c, CURLOPT_PROTOCOLS_STR, por);
    curl_easy_setopt(p->c, CURLOPT_REDIR_PROTOCOLS_STR, por);
    curl_easy_setopt(p->c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(p->c, CURLOPT_MAXREDIRS, 3L);
    // A los demás se les dice dónde preguntar por este programa. La web de Chipnotik toma por robot a quien lleva una dirección ahí.
    curl_easy_setopt(p->c, CURLOPT_USERAGENT, *p->sitio ? "Chipnotik (Linux; +https://chipnotik.freemem.space)" : "Chipnotik");
    curl_easy_setopt(p->c, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(p->c, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(p->c, CURLOPT_LOW_SPEED_LIMIT, 1L);
    curl_easy_setopt(p->c, CURLOPT_LOW_SPEED_TIME, (long)CALLADO);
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

static char motivo[160], motivo_leido[160];

// Por qué ha fallado la última que se ha mirado, en una frase para quien usa el programa, o "". Se olvida al leerlo.
const char *pacto_red_motivo(void) {
    strcpy(motivo_leido, motivo);
    *motivo = 0;
    return motivo_leido;
}

// Escribe por qué no ha podido ser. Sale en una línea de la ventana: con el nombre del sitio dentro, unas 55 letras.
static void por_que(Peticion *p, CURLcode que, long http) {
    char el[72] = "la web", El[72] = "La web";
    if (*p->sitio) {
        int n = (int)strcspn(p->sitio, ":");
        snprintf(el, sizeof el, "%.*s", n > 30 ? 30 : n, p->sitio);
        strcpy(El, el);
    }
    long error = 0, certificado = 0;
    curl_easy_getinfo(p->c, CURLINFO_OS_ERRNO, &error);
    curl_easy_getinfo(p->c, CURLINFO_SSL_VERIFYRESULT, &certificado);
    char *m = p->motivo;
    size_t c = sizeof p->motivo;
    switch (que) {
    case CURLE_OK:
        if (http == 429) snprintf(m, c, "%s pide que se vuelva más tarde", El);
        else if (http >= 500) snprintf(m, c, "%s no puede atender ahora (error %ld)", El, http);
        else snprintf(m, c, "%s ha contestado algo que no entiendo", El);
        break;
    case CURLE_COULDNT_RESOLVE_HOST: snprintf(m, c, "¿Hay internet? No encuentro %s", el); break;
    case CURLE_COULDNT_CONNECT:
        if (error == ENETUNREACH || error == EHOSTUNREACH || error == ENETDOWN) snprintf(m, c, "¿Hay internet? No llego a %s", el);
        else snprintf(m, c, "%s no contesta", El);
        break;
    case CURLE_OPERATION_TIMEDOUT: snprintf(m, c, "%s tarda demasiado en contestar", El); break;
    case CURLE_PEER_FAILED_VERIFICATION:
        // 9 y 10 son los números de OpenSSL para un certificado que aún no vale o que ya ha caducado.
        if (certificado == 9 || certificado == 10) snprintf(m, c, "¿Va bien el reloj? El certificado no es de esta fecha");
        else snprintf(m, c, "No me conecto: no sé si es %s", el);
        break;
    case CURLE_SSL_CONNECT_ERROR: snprintf(m, c, "No me conecto: no hay conexión segura con %s", el); break;
    case CURLE_WRITE_ERROR: snprintf(m, c, "%s manda más de lo que debe", El); break;
    case CURLE_TOO_MANY_REDIRECTS: snprintf(m, c, "%s me manda de un sitio a otro", El); break;
    case CURLE_RECV_ERROR: case CURLE_SEND_ERROR: case CURLE_PARTIAL_FILE: case CURLE_GOT_NOTHING: case CURLE_HTTP2: case CURLE_HTTP2_STREAM:
        snprintf(m, c, "Se ha cortado la conexión con %s", el);
        break;
    default: snprintf(m, c, "No me entiendo con %s (fallo %d de la red)", el, (int)que);
    }
}

// Cómo va una: 0 en marcha, 1 ha llegado, 2 allí no está, 3 no se ha podido, 4 la llave ya no vale, 5 dice que no, 6 ese sitio
// descansa. Que le pidan demasiado deprisa a la web de Chipnotik (429) no es un no: vale con volver luego. Con un 3, el porqué queda en
// pacto_red_motivo.
int32_t pacto_red_mira(PactoRed *r, int32_t i) {
    *motivo = 0;
    if (i < 0 || i >= A_LA_VEZ || r->p[i].estado < 0) return 3;
    int quedan;
    curl_multi_perform(r->m, &quedan);
    for (CURLMsg *m; (m = curl_multi_info_read(r->m, &quedan));) {
        if (m->msg != CURLMSG_DONE) continue;
        Peticion *p;
        long http = 0;
        curl_easy_getinfo(m->easy_handle, CURLINFO_PRIVATE, (char **)&p);
        curl_easy_getinfo(m->easy_handle, CURLINFO_RESPONSE_CODE, &http);
        p->estado = m->data.result != CURLE_OK ? 3 : http == 200 ? 1 : http == 404 ? 2 : http == 401 ? 4 : http >= 400 && http < 500 && http != 429 ? 5 : 3;
        if (p->estado == 3) por_que(p, m->data.result, http);
        if (!*p->sitio) continue;
        Descanso *d = descanso_de(r, p->sitio);
        if (http == 429 || http == 503) { a_descansar(r, p->sitio, lo_que_pide(m->easy_handle)); p->estado = 6; }
        else if (d && http >= 200 && http < 500 && d->hasta <= segundos()) d->veces = 0;
    }
    if (r->p[i].estado == 3) strcpy(motivo, r->p[i].motivo);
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

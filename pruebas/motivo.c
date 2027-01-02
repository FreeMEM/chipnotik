// Qué dice el programa cuando la red falla. Lo construye y lo llama pruebas/motivo.sh, esperando dos segundos en vez de 25.
#include "../bibliotecas/red_puente.c"

static int mal;
static PactoRed *r;

// Pide `url` y mira que acabe como `fin` y que el motivo empiece por `dice`, quepa en su línea y se olvide al leerlo. Con `de`, se fía de los certificados de ese fichero.
static void es(const char *url, const char *de, int fin, const char *dice) {
    int i = pacto_red_pide(r, (const uint8_t *)url, 1000), e;
    if (de && i >= 0) curl_easy_setopt(r->p[i].c, CURLOPT_CAINFO, de);
    while (!(e = pacto_red_mira(r, i))) curl_multi_poll(r->m, NULL, 0, 20, NULL);
    pacto_red_suelta(r, i);
    char m[200];
    snprintf(m, sizeof m, "%s", pacto_red_motivo());
    int letras = 0;
    for (const char *c = m; *c; c++) letras += (*c & 0xC0) != 0x80;
    bool bien = e == fin && !strncmp(m, dice, strlen(dice)) && (*dice || !*m) && letras <= 62 && !*pacto_red_motivo();
    printf("%s%d [%s]%s%s\n", bien ? "" : "MAL ", e, m, bien ? "" : ", y se esperaba ", bien ? "" : dice);
    mal += !bien;
}
static const char *en(const char *sitio, const char *ruta) {
    static char u[2][300];
    static int cual;
    cual = !cual;
    snprintf(u[cual], sizeof u[cual], "%s%s", sitio, ruta);
    return u[cual];
}

// motivo OTRO SEGURO CADUCADO CERTIFICADO, o "motivo nada" donde no hay red.
int main(int n, char **a) {
    if (!(r = pacto_red_abre())) return 2;
    if (n == 2) {
        es("https://192.0.2.1/", NULL, 3, "¿Hay internet? No llego a 192.0.2.1");
        es("https://chipnotik.freemem.space/", NULL, 3, "¿Hay internet? No ");
    } else if (n == 5) {
        const char *web = casa(), *otro = a[1], *seguro = a[2], *caducado = a[3];
        es(en(web, "/200"), NULL, 1, "");
        es(en(web, "/404"), NULL, 2, "");
        es(en(web, "/401"), NULL, 4, "");
        es(en(web, "/403"), NULL, 5, "");
        es(en(web, "/502"), NULL, 3, "La web no puede atender ahora (error 502)");
        es(en(web, "/429"), NULL, 3, "La web pide que se vuelva más tarde");
        es(en(web, "/204"), NULL, 3, "La web ha contestado algo que no entiendo");
        es(en(web, "/corta"), NULL, 3, "Se ha cortado la conexión con la web");
        es(en(web, "/medias"), NULL, 3, "Se ha cortado la conexión con la web");
        es(en(web, "/calla"), NULL, 3, "La web tarda demasiado en contestar");
        es(en(web, "/mucho"), NULL, 3, "La web manda más de lo que debe");
        es(en(web, "/vueltas"), NULL, 3, "La web me manda de un sitio a otro");
        es(en(web, "/basura"), NULL, 3, "No me entiendo con la web (fallo 1 de la red)");
        es(en(otro, "/502"), NULL, 3, "127.0.0.1 no puede atender ahora (error 502)");
        es("http://127.0.0.1:1/", NULL, 3, "127.0.0.1 no contesta");
        es("https://no-existe.invalid/", NULL, 3, "¿Hay internet? No encuentro no-existe.invalid");
        es("https://un-nombre-larguisimo-que-no-cabe-en-la-linea-de-abajo-de-la-ventana.invalid/", NULL, 3, "¿Hay internet? No encuentro un-nombre-larguisimo-que-no-ca");
        es(seguro, NULL, 3, "No me conecto: no sé si es 127.0.0.1");
        es(caducado, a[4], 3, "¿Va bien el reloj? El certificado no es de esta fecha");
        es(en(otro, "/"), NULL, 1, "");
        // Dos a la vez: cada una con su motivo.
        int x = pacto_red_pide(r, (const uint8_t *)en(web, "/502"), 1000), y = pacto_red_pide(r, (const uint8_t *)"http://127.0.0.1:1/", 1000), q;
        do { curl_multi_perform(r->m, &q); curl_multi_poll(r->m, NULL, 0, 20, NULL); } while (q);
        bool bien = pacto_red_mira(r, x) == 3 && strstr(pacto_red_motivo(), "502") && pacto_red_mira(r, y) == 3 && strstr(pacto_red_motivo(), "127.0.0.1 no contesta");
        printf("%scada una con su motivo\n", bien ? "" : "MAL ");
        mal += !bien;
    } else return 2;
    pacto_red_cierra(r);
    return mal != 0;
}

// Lo que hace la red cuando un sitio dice que se le pide demasiado. Lo construye y lo llama pruebas/freno.sh, con la pausa más
// corta de dos segundos en vez de cinco minutos, para no esperar.
#include "../bibliotecas/red_puente.c"

static int mal;
static char otro[64], tercero[64];
static void es(const char *que, bool bien) { printf("%s%s\n", bien ? "" : "MAL ", que); mal += !bien; }

static int acaba(PactoRed *r, int i) {
    int e;
    while (!(e = pacto_red_mira(r, i))) curl_multi_poll(r->m, NULL, 0, 20, NULL);
    pacto_red_suelta(r, i);
    return e;
}
static const uint8_t *en(const char *sitio, const char *ruta) {
    static char u[400];
    snprintf(u, sizeof u, "%s%s", sitio, ruta);
    return (const uint8_t *)u;
}
static int pide(PactoRed *r, const char *sitio, const char *ruta, int64_t tope) { return acaba(r, pacto_red_pide(r, en(sitio, ruta), tope)); }
static int64_t falta(PactoRed *r, const char *sitio) { return pacto_red_descansa(r, en(sitio, "/otra/cosa")); }
static bool entre(int64_t n, int64_t a, int64_t b) { return n >= a && n <= b; }

int main(int n, char **a) {
    if (n != 3) return 2;
    snprintf(otro, sizeof otro, "http://127.0.0.1:%s", a[1]);
    snprintf(tercero, sizeof tercero, "http://127.0.0.1:%s", a[2]);

    PactoRed *r = pacto_red_abre();
    es("lo normal llega", pide(r, otro, "/bien", 100) == 1 && !falta(r, otro));
    es("lo que no está no frena", pide(r, otro, "/404", 100) == 2 && !falta(r, otro));
    es("un 500 no frena", pide(r, otro, "/500", 100) == 3 && !falta(r, otro));
    es("la web de Chipnotik no se frena aquí", pide(r, casa(), "/429?casa", 100) == 3 && !falta(r, casa()) && pide(r, casa(), "/429?casa", 100) == 3);
    es("un 429 frena", pide(r, otro, "/429?una", 100) == 6 && entre(falta(r, otro), 1, 3));
    es("mientras descansa no se le llama", pide(r, otro, "/calla", 100) == 6 && pide(r, otro, "/calla", 100) == 6);
    es("a los demás, sí", pide(r, tercero, "/bien", 100) == 1);
    sleep(4);
    es("después se le vuelve a pedir, y la pausa es el doble", !falta(r, otro) && pide(r, otro, "/429?dos", 100) == 6 && entre(falta(r, otro), 3, 5));
    sleep(6);
    es("si contesta bien, se empieza de nuevo", pide(r, otro, "/bien", 100) == 1 && pide(r, otro, "/429?tres", 100) == 6 && entre(falta(r, otro), 1, 3));
    pacto_red_cierra(r);

    static const struct { const char *que, *ruta; int64_t de, a; } T[] = {
        {"un 503 frena", "/503", 1, 3},
        {"espera lo que le digan, en segundos", "/429?ra=90", 88, 91},
        {"o con una fecha", "/503?fecha=600", 596, 602},
        {"una fecha pasada vale lo de siempre", "/503?fecha=-600", 1, 3},
        {"algo que no se entiende, también", "/429?ra=manzana", 1, 3},
        {"y un número negativo", "/429?ra=-5", 1, 3},
        {"nunca más de un día", "/429?ra=99999999999999999999999", 86398, 86401},
        {"aunque conteste algo enorme", "/429?largo=5000", 1, 3},
    };
    for (size_t i = 0; i < sizeof T / sizeof *T; i++) {
        r = pacto_red_abre();
        es(T[i].que, pide(r, otro, T[i].ruta, 100) == 6 && entre(falta(r, otro), T[i].de, T[i].a));
        pacto_red_cierra(r);
    }

    // Dos que iban a la vez no cuentan como dos veces seguidas.
    r = pacto_red_abre();
    int x = pacto_red_pide(r, en(otro, "/429?x"), 100), y = pacto_red_pide(r, en(otro, "/429?y"), 100);
    int ex = acaba(r, x), ey = acaba(r, y);
    es("dos a la vez cuentan como una", ex == 6 && ey == 6 && r->d[0].veces == 1 && entre(falta(r, otro), 1, 3));
    for (int i = 0; i < 9; i++) { char s[40]; snprintf(s, sizeof s, "sitio%d:443", i); a_descansar(r, s, 50 + i); }
    es("con más sitios de los que caben, se quedan los últimos", pacto_red_descansa(r, (const uint8_t *)"https://SITIO8/") > 50 && !pacto_red_descansa(r, (const uint8_t *)"no es nada"));
    pacto_red_cierra(r);
    return mal != 0;
}

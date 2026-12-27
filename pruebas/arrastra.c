// Hace de persona para pruebas/arrastra.sh: se carga delante de SDL (LD_PRELOAD) y mete en el programa los eventos que
// dice el fichero $MANDA, uno por línea: "suelta RUTA", "tecla LETRA" (con Control), "clic X Y" o "cierra". Al diálogo de
// elegir carpeta contesta $ELIGE; "no" es cancelar, y sin nada, que en este sistema no hay diálogo.
#define _GNU_SOURCE
#include <SDL3/SDL.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void manda(void) {
    const char *f = getenv("MANDA");
    FILE *a = f ? fopen(f, "r") : NULL;
    if (!a) return;
    char l[4096];
    while (fgets(l, sizeof l, a)) {
        l[strcspn(l, "\n")] = 0;
        SDL_Event e = { 0 };
        if (!strncmp(l, "suelta ", 7)) { e.type = SDL_EVENT_DROP_FILE; e.drop.data = strdup(l + 7); }
        else if (!strncmp(l, "tecla ", 6)) { e.type = SDL_EVENT_KEY_DOWN; e.key.key = (SDL_Keycode)l[6]; e.key.mod = SDL_KMOD_LCTRL; }
        else if (!strncmp(l, "clic ", 5)) { e.type = SDL_EVENT_MOUSE_BUTTON_DOWN; e.button.button = 1; e.button.down = true; e.button.clicks = 1; sscanf(l + 5, "%f %f", &e.button.x, &e.button.y); }
        else e.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&e);
    }
    fclose(a);
    remove(f);
}

bool SDL_PollEvent(SDL_Event *e) {
    static bool (*de_verdad)(SDL_Event *);
    if (!de_verdad) *(void **)&de_verdad = dlsym(RTLD_NEXT, "SDL_PollEvent");
    manda();
    return de_verdad(e);
}

bool SDL_WaitEventTimeout(SDL_Event *e, Sint32 ms) {
    static bool (*de_verdad)(SDL_Event *, Sint32);
    if (!de_verdad) *(void **)&de_verdad = dlsym(RTLD_NEXT, "SDL_WaitEventTimeout");
    manda();
    return de_verdad(e, ms);
}

void SDL_ShowOpenFolderDialog(SDL_DialogFileCallback llama, void *u, SDL_Window *v, const char *donde, bool varias) {
    (void)v; (void)donde; (void)varias;
    const char *elige = getenv("ELIGE");
    const char *l[2] = { elige && strcmp(elige, "no") ? elige : NULL, NULL };
    llama(u, elige ? l : NULL, -1);
}

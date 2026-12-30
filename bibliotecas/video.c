// chipnotik-video: los vídeos que Chipnotik enseña dentro de su ventana, los de las demos de la web y los de la carpeta de la
// música, con WebKitGTK. Lo lanza él con esa carpeta y una memoria compartida en el descriptor 3, donde se deja cada cuadro: aquí
// no se abre ninguna ventana. Las órdenes llegan por la entrada, una por línea: "ve DIRECCION", "abre FICHERO", "para", "sigue",
// "salta SEGUNDOS", "volumen TANTO", "mandos 1" o "mandos 0", "cabe ANCHO ALTO", "raton X Y", "pulsa X Y", "suelta X Y", "fuera" y "encoge". Lo que pasa
// en la página lo dice su título, y se copia a la salida. Al cerrarse la entrada, acaba. No guarda nada en el disco, corre en la
// caja de arena de WebKit, que de los ficheros solo ve esa carpeta y sin poder escribir, no deja bajar nada ni da permisos, y la
// página principal solo puede ser del sitio que se le ha dicho.
#include "escena_memoria.h"
#include <gio/gunixinputstream.h>
#include <gtk/gtk.h>
#ifdef GDK_WINDOWING_WAYLAND
#include <gdk/gdkwayland.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <webkit2/webkit2.h>

static GtkWidget *ventana;
static WebKitWebView *vista;
static double volumen = 100;
// Los del vídeo solo hacen falta a pantalla completa, donde no se ven los de Chipnotik.
static gboolean mandos;
static gboolean nuevo;
static char *sitio;
static char *raiz;
static EscenaMemoria *memoria;
// La página de un vídeo del disco, mientras se carga.
static char *hoja;

// ---- La ventana que no se ve
// Pinta en memoria, como GtkOffscreenWindow, y de ahí toma cómo hacerlo. Pero no puede ser una de esas: WebKit las reconoce, cree que
// la página está guardada y no deja empezar los vídeos.
typedef GtkWindow Lienzo;
typedef GtkWindowClass LienzoClass;
G_DEFINE_TYPE(Lienzo, lienzo, GTK_TYPE_WINDOW)
static void lienzo_init(Lienzo *l) { (void)l; }
static void lienzo_class_init(LienzoClass *c) {
    GtkWidgetClass *w = GTK_WIDGET_CLASS(c), *f = g_type_class_ref(GTK_TYPE_OFFSCREEN_WINDOW);
    w->realize = f->realize;
    w->show = f->show;
    w->hide = f->hide;
    w->get_preferred_width = f->get_preferred_width;
    w->get_preferred_height = f->get_preferred_height;
    w->size_allocate = f->size_allocate;
    GTK_CONTAINER_CLASS(c)->check_resize = GTK_CONTAINER_CLASS(f)->check_resize;
}

// Ha cambiado lo pintado: se deja en el cuadro que toca y se dice que es el último.
static gboolean pintado(GtkWidget *w, GdkEvent *ev, gpointer nada) {
    (void)ev; (void)nada;
    cairo_surface_t *s = gdk_offscreen_window_get_surface(gtk_widget_get_window(w));
    int an = MIN(gtk_widget_get_allocated_width(w), ESCENA_MAX_ANCHO), al = MIN(gtk_widget_get_allocated_height(w), ESCENA_MAX_ALTO);
    if (!s || an < 1 || al < 1) return FALSE;
    uint32_t u = atomic_load_explicit(&memoria->ultimo, memory_order_relaxed), k = u ? ((u & 3) + 1) % 3 : 0;
    cairo_surface_t *d = cairo_image_surface_create_for_data((unsigned char *)memoria->px[k], CAIRO_FORMAT_RGB24, an, al, an * 4);
    cairo_t *c = cairo_create(d);
    cairo_set_operator(c, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_surface(c, s, 0, 0);
    cairo_paint(c);
    gboolean bien = cairo_status(c) == CAIRO_STATUS_SUCCESS;
    cairo_destroy(c);
    cairo_surface_finish(d);
    cairo_surface_destroy(d);
    if (!bien) return FALSE;
    memoria->mide[k].an = an;
    memoria->mide[k].al = al;
    uint32_t van = (u >> 2) + 1;
    atomic_store_explicit(&memoria->ultimo, (van & 0x3fffffff ? van : 1) << 2 | k, memory_order_release);
    return FALSE;
}

// El ratón de Chipnotik, como si estuviera encima de la página.
static guint botones;
static void raton(GdkEventType t, double x, double y) {
    GdkEvent *e = gdk_event_new(t);
    GdkWindow *w = gtk_widget_get_window(GTK_WIDGET(vista));
    guint32 ahora = (guint32)(g_get_monotonic_time() / 1000);
    e->any.window = g_object_ref(w);
    e->any.send_event = TRUE;
    if (t == GDK_MOTION_NOTIFY) {
        e->motion.time = ahora; e->motion.x = e->motion.x_root = x; e->motion.y = e->motion.y_root = y; e->motion.state = botones;
    } else if (t == GDK_LEAVE_NOTIFY || t == GDK_ENTER_NOTIFY) {
        e->crossing.time = ahora; e->crossing.x = e->crossing.x_root = x; e->crossing.y = e->crossing.y_root = y;
        e->crossing.mode = GDK_CROSSING_NORMAL; e->crossing.detail = GDK_NOTIFY_ANCESTOR;
    } else {
        e->button.time = ahora; e->button.x = e->button.x_root = x; e->button.y = e->button.y_root = y; e->button.button = 1; e->button.state = botones;
        botones = t == GDK_BUTTON_PRESS ? GDK_BUTTON1_MASK : 0;
    }
    gdk_event_set_device(e, gdk_seat_get_pointer(gdk_display_get_default_seat(gdk_display_get_default())));
    gtk_widget_event(GTK_WIDGET(vista), e);
    gdk_event_free(e);
}

static void di(const char *t) { puts(t); fflush(stdout); }

static void pide(const char *que, double n) {
    char num[G_ASCII_DTOSTR_BUF_SIZE];
    g_autofree char *js = g_strdup_printf("window.orden && orden('%s', %s)", que, g_ascii_dtostr(num, sizeof num, n));
    webkit_web_view_evaluate_javascript(vista, js, -1, NULL, NULL, NULL, NULL, NULL);
}

static void titulo(GObject *o, GParamSpec *p, gpointer nada) {
    (void)o; (void)p; (void)nada;
    const char *t = webkit_web_view_get_title(vista);
    if (!t || !*t) return;
    gboolean cuenta = g_str_has_prefix(t, "va ") || !strcmp(t, "fin") || !strcmp(t, "fallo");
    if (!cuenta) return;
    if (nuevo) { nuevo = FALSE; pide("volumen", volumen); pide("mandos", mandos); }
    di(t);
}

static gboolean decide(WebKitWebView *w, WebKitPolicyDecision *d, WebKitPolicyDecisionType tipo, gpointer nada) {
    (void)w; (void)nada;
    if (tipo == WEBKIT_POLICY_DECISION_TYPE_RESPONSE) return FALSE;
    WebKitNavigationAction *a = webkit_navigation_policy_decision_get_navigation_action(WEBKIT_NAVIGATION_POLICY_DECISION(d));
    const char *u = webkit_uri_request_get_uri(webkit_navigation_action_get_request(a));
    // Lo que abre ventana nueva (el botón de YouTube) va al navegador; la página del vídeo no se cambia por otra.
    if (tipo == WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) {
        if (webkit_navigation_action_is_user_gesture(a) && g_str_has_prefix(u, "https://")) gtk_show_uri_on_window(NULL, u, GDK_CURRENT_TIME, NULL);
        webkit_policy_decision_ignore(d);
        return TRUE;
    }
    return FALSE;
}

// La dirección hasta la barra que sigue al nombre del sitio, o NULL si no es una de las que se admiten.
static char *sitio_de(const char *u) {
    if (!u || (!g_str_has_prefix(u, "https://") && !g_str_has_prefix(u, "http://127.0.0.1:"))) return NULL;
    const char *b = strchr(strstr(u, "://") + 3, '/');
    if (!b || memchr(u, '@', (size_t)(b - u))) return NULL;
    return g_strndup(u, (gsize)(b - u) + 1);
}

// Un vídeo del disco, dentro de una página que no puede pedir nada más. Tiene que ser un fichero de la carpeta de la música.
static gboolean abre(const char *ruta) {
    g_autofree char *r = raiz ? realpath(ruta, NULL) : NULL;
    size_t n = raiz ? strlen(raiz) : 0;
    if (!r || strncmp(r, raiz, n) || (n > 1 && r[n] != '/') || !g_file_test(r, G_FILE_TEST_IS_REGULAR)) return FALSE;
    g_autofree char *u = g_filename_to_uri(r, NULL, NULL);
    if (!u) return FALSE;
    g_autofree char *eu = g_markup_escape_text(u, -1);
    g_autofree char *nombre = g_filename_display_basename(r);
    g_autofree char *en = g_markup_escape_text(nombre, -1);
    g_autofree char *h = g_strconcat(
        "<!doctype html><meta charset=utf-8><meta http-equiv=Content-Security-Policy content=\"default-src 'none'; media-src file:; style-src 'unsafe-inline'; script-src 'unsafe-inline'\">"
        "<title>", en, "</title><style>html,body{margin:0;height:100%;background:#000}video{width:100%;height:100%;object-fit:contain;display:block}</style>"
        "<video autoplay src=\"", eu, "\"></video><script>"
        "const v=document.querySelector('video');let fin=0;"
        "const di=()=>{if(!fin)document.title=`va ${v.currentTime.toFixed(1)} ${(isFinite(v.duration)?v.duration:0).toFixed(1)} ${v.paused?2:v.readyState<3?3:1} ${v.videoWidth} ${v.videoHeight}`};"
        "for(const q of ['timeupdate','playing','pause','waiting','durationchange','seeked'])v.addEventListener(q,di);"
        "v.onended=()=>{if(!fin){fin=1;document.title='fin'}};v.onerror=()=>{if(!fin){fin=1;v.pause();document.title='fallo'}};"
        // Un fichero que solo trae sonido, o un vídeo que no se sabe abrir, se quedaría en negro.
        "v.onloadedmetadata=()=>{if(!v.videoWidth)v.onerror()};"
        "window.orden=(q,n)=>{if(q==='para')v.pause();if(q==='sigue')v.play();if(q==='ve')v.currentTime=n;if(q==='volumen')v.volume=Math.min(1,Math.max(0,n/100));if(q==='mandos')v.controls=!!n};"
        // Con sus mandos puestos, el ratón ya hace esto él solo.
        "v.onclick=()=>{if(!v.controls)v.paused?v.play():v.pause()};v.ondblclick=()=>{if(!v.controls)v.requestFullscreen()};"
        "</script>", NULL);
    // Dada como texto (load_html), WebKit no sabe leer el vídeo a trozos y no abre los MP4 que llevan el índice al final. Tiene que ser
    // un fichero: se deja en la carpeta de memoria de la persona y se borra en cuanto se ha leído.
    if (!hoja || !g_file_set_contents_full(hoja, h, -1, G_FILE_SET_CONTENTS_CONSISTENT, 0600, NULL)) return FALSE;
    g_free(sitio);
    sitio = g_filename_to_uri(hoja, NULL, NULL);
    nuevo = TRUE;
    webkit_web_view_load_uri(vista, sitio);
    return TRUE;
}

static void cargada(WebKitWebView *w, WebKitLoadEvent e, gpointer nada) {
    (void)nada;
    if (e == WEBKIT_LOAD_FINISHED && hoja && !g_strcmp0(webkit_web_view_get_uri(w), sitio)) unlink(hoja);
}

static void vigila(GObject *o, GParamSpec *p, gpointer nada) {
    (void)o; (void)p; (void)nada;
    const char *u = webkit_web_view_get_uri(vista);
    if (!u || !*u || !strcmp(u, "about:blank") || (sitio && g_str_has_prefix(u, sitio))) return;
    webkit_web_view_stop_loading(vista);
    webkit_web_view_load_uri(vista, "about:blank");
    di("fallo");
}

static gboolean permiso(WebKitWebView *w, WebKitPermissionRequest *p, gpointer nada) {
    (void)w; (void)nada;
    webkit_permission_request_deny(p);
    return TRUE;
}

static void bajada(WebKitWebContext *c, WebKitDownload *d, gpointer nada) { (void)c; (void)nada; webkit_download_cancel(d); }

static gboolean falla(WebKitWebView *w, WebKitLoadEvent e, const char *u, GError *g, gpointer nada) {
    (void)w; (void)e; (void)u; (void)nada;
    if (g_error_matches(g, WEBKIT_NETWORK_ERROR, WEBKIT_NETWORK_ERROR_CANCELLED)) return FALSE;
    di("fallo");
    return FALSE;
}

static void lee(GObject *de, GAsyncResult *r, gpointer nada) {
    GDataInputStream *e = G_DATA_INPUT_STREAM(de);
    g_autofree char *l = g_data_input_stream_read_line_finish_utf8(e, r, NULL, NULL);
    if (!l) { gtk_main_quit(); return; }
    if (g_str_has_prefix(l, "ve ")) {
        char *s = sitio_de(l + 3);
        if (s) {
            g_free(sitio);
            sitio = s;
            nuevo = TRUE;
            webkit_web_view_load_uri(vista, l + 3);
        } else di("fallo");
    } else if (g_str_has_prefix(l, "abre ")) {
        if (!abre(l + 5)) di("fallo");
    } else if (!strcmp(l, "para") || !strcmp(l, "sigue")) pide(l, 0);
    else if (g_str_has_prefix(l, "salta ")) pide("ve", g_ascii_strtod(l + 6, NULL));
    else if (g_str_has_prefix(l, "volumen ")) { volumen = g_ascii_strtod(l + 8, NULL); pide("volumen", volumen); }
    else if (g_str_has_prefix(l, "mandos ")) { mandos = l[7] == '1'; pide("mandos", mandos); }
    else if (g_str_has_prefix(l, "cabe ")) {
        int an, al;
        if (sscanf(l + 5, "%d %d", &an, &al) == 2) gtk_widget_set_size_request(GTK_WIDGET(vista), CLAMP(an, 64, ESCENA_MAX_ANCHO), CLAMP(al, 36, ESCENA_MAX_ALTO));
    } else if (!strcmp(l, "fuera")) raton(GDK_LEAVE_NOTIFY, -1, -1);
    else if (!strcmp(l, "encoge")) webkit_web_view_evaluate_javascript(vista, "document.fullscreenElement && document.exitFullscreen()", -1, NULL, NULL, NULL, NULL, NULL);
    else {
        int x, y;
        if (sscanf(l, "raton %d %d", &x, &y) == 2) raton(GDK_MOTION_NOTIFY, x, y);
        else if (sscanf(l, "pulsa %d %d", &x, &y) == 2) raton(GDK_BUTTON_PRESS, x, y);
        else if (sscanf(l, "suelta %d %d", &x, &y) == 2) raton(GDK_BUTTON_RELEASE, x, y);
    }
    g_data_input_stream_read_line_async(e, G_PRIORITY_DEFAULT, NULL, lee, nada);
}

// La página pide toda la pantalla, o la deja: quien tiene la ventana es Chipnotik, así que aquí no hay que agrandar nada.
static gboolean completa(WebKitWebView *w, gpointer si) { (void)w; di(si ? "completa" : "encoge"); return TRUE; }

int main(int n, char **v) {
    g_set_prgname("chipnotik-video");
    memoria = mmap(NULL, sizeof *memoria, PROT_READ | PROT_WRITE, MAP_SHARED, 3, 0);
    if (memoria == MAP_FAILED) { fputs("chipnotik-video lo lanza Chipnotik\n", stderr); return 2; }
    close(3);
    // Sin ventana, Wayland no deja usar la gráfica y X11 sí, así que se prefiere, que además lo hay casi siempre.
    g_unsetenv("GDK_BACKEND");
    gdk_set_allowed_backends("x11,wayland");
    gtk_init(&n, &v);
#ifdef GDK_WINDOWING_WAYLAND
    if (GDK_IS_WAYLAND_DISPLAY(gdk_display_get_default())) g_setenv("WEBKIT_DMABUF_RENDERER_FORCE_SHM", "1", TRUE);
#endif
    ventana = g_object_new(lienzo_get_type(), NULL);
    WebKitWebContext *c = webkit_web_context_new_ephemeral();
    webkit_web_context_set_sandbox_enabled(c, TRUE);
    raiz = n > 1 ? realpath(v[1], NULL) : NULL;
    if (raiz) {
        webkit_web_context_add_path_to_sandbox(c, raiz, TRUE);
        g_autofree char *d = g_build_filename(g_get_user_runtime_dir(), "chipnotik-video", NULL);
        if (!g_mkdir_with_parents(d, 0700)) {
            webkit_web_context_add_path_to_sandbox(c, d, TRUE);
            hoja = g_strdup_printf("%s/%d.html", d, (int)getpid());
        }
    }
    g_signal_connect(c, "download-started", G_CALLBACK(bajada), NULL);
    WebKitWebsitePolicies *deja = webkit_website_policies_new_with_policies("autoplay", WEBKIT_AUTOPLAY_ALLOW, NULL);
    vista = WEBKIT_WEB_VIEW(g_object_new(WEBKIT_TYPE_WEB_VIEW, "web-context", c, "website-policies", deja, NULL));
    GdkRGBA negro = { 0, 0, 0, 1 };
    webkit_web_view_set_background_color(vista, &negro);
    gtk_widget_set_size_request(GTK_WIDGET(vista), 960, 540);
    gtk_container_add(GTK_CONTAINER(ventana), GTK_WIDGET(vista));
    g_signal_connect(vista, "notify::title", G_CALLBACK(titulo), NULL);
    g_signal_connect(vista, "notify::uri", G_CALLBACK(vigila), NULL);
    g_signal_connect(vista, "permission-request", G_CALLBACK(permiso), NULL);
    g_signal_connect(vista, "decide-policy", G_CALLBACK(decide), NULL);
    g_signal_connect(vista, "load-changed", G_CALLBACK(cargada), NULL);
    g_signal_connect(vista, "load-failed", G_CALLBACK(falla), NULL);
    g_signal_connect(vista, "enter-fullscreen", G_CALLBACK(completa), GINT_TO_POINTER(1));
    g_signal_connect(vista, "leave-fullscreen", G_CALLBACK(completa), NULL);
    g_signal_connect(ventana, "damage-event", G_CALLBACK(pintado), NULL);
    gtk_widget_show_all(ventana);
    GInputStream *e = g_unix_input_stream_new(0, FALSE);
    g_data_input_stream_read_line_async(g_data_input_stream_new(e), G_PRIORITY_DEFAULT, NULL, lee, NULL);
    gtk_main();
    return 0;
}

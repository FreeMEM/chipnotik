// chipnotik-video: la ventana donde Chipnotik enseña los vídeos, los de las demos de la web y los de la carpeta de la música, con
// WebKitGTK. Lo lanza él con esa carpeta y le escribe órdenes por la entrada ("ve DIRECCION", "abre FICHERO", "para", "sigue",
// "salta SEGUNDOS", "volumen TANTO"); lo que pasa en la página lo dice su título, y se copia a la salida. Al cerrarse la entrada,
// acaba. No guarda nada en el disco, corre en la caja de arena de WebKit, que de los ficheros solo ve esa carpeta y sin poder
// escribir, no deja bajar nada ni da permisos, y la página principal solo puede ser del sitio que se le ha dicho.
#include <gio/gunixinputstream.h>
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <webkit2/webkit2.h>

static GtkWidget *ventana;
static WebKitWebView *vista;
static double volumen = 100;
static gboolean nuevo;
static char *sitio;
static char *raiz;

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
    if (!cuenta) {
        g_autofree char *v = g_strdup_printf("%s, en Chipnotik", t);
        gtk_window_set_title(GTK_WINDOW(ventana), v);
        return;
    }
    if (nuevo) { nuevo = FALSE; pide("volumen", volumen); }
    puts(t);
    fflush(stdout);
}

static gboolean decide(WebKitWebView *w, WebKitPolicyDecision *d, WebKitPolicyDecisionType tipo, gpointer nada) {
    (void)w; (void)nada;
    if (tipo == WEBKIT_POLICY_DECISION_TYPE_RESPONSE) return FALSE;
    WebKitNavigationAction *a = webkit_navigation_policy_decision_get_navigation_action(WEBKIT_NAVIGATION_POLICY_DECISION(d));
    const char *u = webkit_uri_request_get_uri(webkit_navigation_action_get_request(a));
    // Lo que abre ventana nueva (el botón de YouTube) va al navegador; la página del vídeo no se cambia por otra.
    if (tipo == WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) {
        if (webkit_navigation_action_is_user_gesture(a) && g_str_has_prefix(u, "https://")) gtk_show_uri_on_window(GTK_WINDOW(ventana), u, GDK_CURRENT_TIME, NULL);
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
        "<title>", en, "</title><style>html,body{margin:0;height:100%;background:#000}video{width:100%;height:100%;object-fit:contain}</style>"
        "<video autoplay controls src=\"", eu, "\"></video><script>"
        "const v=document.querySelector('video');let fin=0;"
        "const di=()=>{if(!fin)document.title=`va ${v.currentTime.toFixed(1)} ${(isFinite(v.duration)?v.duration:0).toFixed(1)} ${v.paused?2:v.readyState<3?3:1}`};"
        "for(const q of ['timeupdate','playing','pause','waiting','durationchange','seeked'])v.addEventListener(q,di);"
        "v.onended=()=>{if(!fin){fin=1;document.title='fin'}};v.onerror=()=>{if(!fin){fin=1;v.pause();document.title='fallo'}};"
        // Un fichero que solo trae sonido, o un vídeo que no se sabe abrir, se quedaría en negro.
        "v.onloadedmetadata=()=>{if(!v.videoWidth)v.onerror()};"
        "window.orden=(q,n)=>{if(q==='para')v.pause();if(q==='sigue')v.play();if(q==='ve')v.currentTime=n;if(q==='volumen')v.volume=Math.min(1,Math.max(0,n/100))};"
        "</script>", NULL);
    g_free(sitio);
    sitio = g_strdup("file:///");
    nuevo = TRUE;
    webkit_web_view_load_html(vista, h, "file:///");
    return TRUE;
}

static void vigila(GObject *o, GParamSpec *p, gpointer nada) {
    (void)o; (void)p; (void)nada;
    const char *u = webkit_web_view_get_uri(vista);
    if (!u || !*u || !strcmp(u, "about:blank") || (sitio && g_str_has_prefix(u, sitio))) return;
    webkit_web_view_stop_loading(vista);
    webkit_web_view_load_uri(vista, "about:blank");
    puts("fallo");
    fflush(stdout);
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
    puts("fallo");
    fflush(stdout);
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
            gtk_window_present(GTK_WINDOW(ventana));
        } else { puts("fallo"); fflush(stdout); }
    } else if (g_str_has_prefix(l, "abre ")) {
        if (abre(l + 5)) gtk_window_present(GTK_WINDOW(ventana)); else { puts("fallo"); fflush(stdout); }
    } else if (!strcmp(l, "para") || !strcmp(l, "sigue")) pide(l, 0);
    else if (g_str_has_prefix(l, "salta ")) pide("ve", g_ascii_strtod(l + 6, NULL));
    else if (g_str_has_prefix(l, "volumen ")) { volumen = g_ascii_strtod(l + 8, NULL); pide("volumen", volumen); }
    g_data_input_stream_read_line_async(e, G_PRIORITY_DEFAULT, NULL, lee, nada);
}

static gboolean tecla(GtkWidget *w, GdkEventKey *e, gpointer nada) {
    (void)nada;
    gboolean llena = gdk_window_get_state(gtk_widget_get_window(w)) & GDK_WINDOW_STATE_FULLSCREEN;
    if (e->keyval == GDK_KEY_F11) { if (llena) gtk_window_unfullscreen(GTK_WINDOW(w)); else gtk_window_fullscreen(GTK_WINDOW(w)); return TRUE; }
    return FALSE;
}

int main(int n, char **v) {
    g_set_prgname("chipnotik-video");
    gtk_init(&n, &v);
    ventana = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(ventana), "Chipnotik");
    gtk_window_set_icon_name(GTK_WINDOW(ventana), "chipnotik");
    gtk_window_set_default_size(GTK_WINDOW(ventana), 960, 540);
    WebKitWebContext *c = webkit_web_context_new_ephemeral();
    webkit_web_context_set_sandbox_enabled(c, TRUE);
    raiz = n > 1 ? realpath(v[1], NULL) : NULL;
    if (raiz) webkit_web_context_add_path_to_sandbox(c, raiz, TRUE);
    g_signal_connect(c, "download-started", G_CALLBACK(bajada), NULL);
    WebKitWebsitePolicies *deja = webkit_website_policies_new_with_policies("autoplay", WEBKIT_AUTOPLAY_ALLOW, NULL);
    vista = WEBKIT_WEB_VIEW(g_object_new(WEBKIT_TYPE_WEB_VIEW, "web-context", c, "website-policies", deja, NULL));
    GdkRGBA negro = { 0, 0, 0, 1 };
    webkit_web_view_set_background_color(vista, &negro);
    gtk_container_add(GTK_CONTAINER(ventana), GTK_WIDGET(vista));
    g_signal_connect(vista, "notify::title", G_CALLBACK(titulo), NULL);
    g_signal_connect(vista, "notify::uri", G_CALLBACK(vigila), NULL);
    g_signal_connect(vista, "permission-request", G_CALLBACK(permiso), NULL);
    g_signal_connect(vista, "decide-policy", G_CALLBACK(decide), NULL);
    g_signal_connect(vista, "load-failed", G_CALLBACK(falla), NULL);
    g_signal_connect(ventana, "key-press-event", G_CALLBACK(tecla), NULL);
    g_signal_connect(ventana, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_show_all(ventana);
    GInputStream *e = g_unix_input_stream_new(0, FALSE);
    g_data_input_stream_read_line_async(g_data_input_stream_new(e), G_PRIORITY_DEFAULT, NULL, lee, NULL);
    gtk_main();
    return 0;
}

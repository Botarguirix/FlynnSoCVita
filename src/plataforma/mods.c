/* Menu MODS dentro del juego (titulo y pausa), con sus mismas piezas graficas; logros locales con su aviso. Codigo propio. */
#include "gml.h"
#include "mods.h"
#include <math.h>
ajustes g_mods = {0, 0, 1, 1, 0, 1, 0}; int g_mods_on;
enum { TITULO = 761, PAUSA = 770, LINEAS = 596, JUGADOR = 27, MENU_LOGROS = 7 };
/* texto que el juego se queda: no se suelta nunca (son pocos) */
static rv Rf(const char *s) { struct tx { const char *s; int ref, n; } *q = calloc(1, sizeof *q); q->s = strdup(s); q->ref = 1 << 24; q->n = strlen(s); rv v = {{.p = {U(q), 0}}, 0, 1}; return v; }
/* ---- idioma: textos propios en espanol o ingles */
static int esp_(void) { static int n = -1; const char *t = 0; if (n < 0) n = 0; (void)t; return glo("language_selected") == 4; }
#define T(es, en) (esp_() ? es : en)
/* ---- los menus del juego se construyen con listas: se les anaden dos entradas */
static int pon_lista(double id, const char *n, int k, const char *const *s) { rv v = GM(0x1b55100, R(k), Rf("")); for (int i = 0; i < k; i++) GM(0x1b55d00, v, R(i), Rf(s[i])); GM(0x1b286a0, R(id), Rs(n), v); return 1; }
static rv elem(double id, const char *n, int i) { return GM(0x1b55570, GM(0x1b28380, R(id), Rs(n)), R(i)); }
static int largo(double id, const char *n) { return num(GM(0x1b55790, GM(0x1b28380, R(id), Rs(n)))); }
static double tit_hecho; 
static void amplia_titulo(void) { double id = busca_ins(TITULO, 0); if (id < 0 || id == tit_hecho) return; if (largo(id, "title_text_main") != 4) return; tit_hecho = id;
    char b[4][80]; for (int i = 0; i < 4; i++) snprintf(b[i], 80, "%s", txt(elem(id, "title_text_main", i))); char lo[80]; rv r = scr(0x5d46a0, id, 1, (rv[]){R(4100)}); snprintf(lo, 80, "%s", txt(r)); const char *s[] = {b[0], b[1], "Mods", *lo ? lo : "Achievements", b[2], b[3]};
    pon_lista(id, "title_text_main", 6, s); pon_lista(id, "text_main", 6, s); ins_pon(id, "title_opt_achievements", 3); ins_pon(id, "title_opt_credits", 4); ins_pon(id, "title_opt_quit", 5); ins_pon(id, "spacing", 19); ins_pon(id, "yy_main", 156); }
/* ---- logros: el juego trae su lista y su guardado, pero en la version de Steam estan sin conectar */
enum { MAXL = 32 }; static int lg[MAXL], nlg; static int cola[MAXL], nc, avt; /* aviso: turno y tiempo */
static rv glista(const char *n, int i) { return GM(0x1b55570, glo_v(n), R(i)); }
static void logros_ini(void) { if (nlg || !glo_hay("ach_id")) return; int n = num(GM(0x1b55790, glo_v("ach_id"))); for (int i = 0; i < n && nlg < MAXL; i++) if (strlen(txt(glista("ach_id", i))) > 2) lg[nlg++] = i;
    rv v = GM(0x1b55100, R(nlg), R(0)); for (int i = 0; i < nlg; i++) GM(0x1b55d00, v, R(i), R(lg[i])); GM(0x1b28140, Rs("ach_list"), v); scr(0x5fc140, 0, 0, 0); int k = 0; for (int i = 0; i < nlg; i++) k += num(glista("ach", lg[i])) > 0; linea("logros: %d, conseguidos %d", nlg, k); }
static int logro_busca(const char *s) { for (int i = 0; i < nlg; i++) if (!strcmp(txt(glista("ach_id", lg[i])), s)) return i; return -1; }
static int l_guarda; static gancho_fn o_pon, o_mira;
/* el juego avisa a Steam por aqui: (res, yo, otro, n, args) */
static uint64_t g_pon(uint32_t esp, uint32_t ecx, uint32_t edx) { uint32_t sv = g_pila; g_pila = esp; int i = logro_busca(txt(*(rv *)P(M32(esp + 20)))); if (i >= 0 && !(num(glista("ach", lg[i])) > 0) && nc < MAXL) { cola[nc++] = i; l_guarda = 1; linea("logro conseguido: %d", i); } g_pila = sv; return o_pon(esp, ecx, edx); }
static uint64_t g_mira(uint32_t esp, uint32_t ecx, uint32_t edx) { uint64_t r = o_mira(esp, ecx, edx); uint32_t sv = g_pila; g_pila = esp; int i = logro_busca(txt(*(rv *)P(M32(esp + 20)))); rv *s = P(M32(esp + 4)); s->k = 0; s->v.r = i >= 0 && num(glista("ach", lg[i])) > 0; g_pila = sv; return r; }
/* ---- dibujo, en la pantalla de 480x270 del juego */
static int fuente(void) { return num(glista("lng_font", glo("language_selected"))); }
static void escribe(const char *s, double x, double y, int cen, int col, double al) { GM(0x1b44f40, R(cen)); GM(0x1b44ec0, R(al)); GM(0x1b44f00, R(0)); static const int D[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}}; rv t = Rs(s); for (int i = 0; i < 4; i++) GM(0x1b45e60, R(x + D[i][0]), R(y + D[i][1]), t); GM(0x1b44f00, R(col)); GM(0x1b45e60, R(x), R(y), t); }
static void estira(int sp, double im, double x, double y, double w, double h, double al) { GM(0x1b455d0, R(sp), R(im), R(x), R(y), R(w), R(h), R(0xffffff), R(al)); }
static void caja(double x, double y, double x2, double y2, int c, double al) { GM(0x1b44ec0, R(al)); GM(0x1b44bd0, R(x), R(y), R(x2), R(y2), R(c), R(c), R(c), R(c), R(0)); }
static void aviso(void) { if (!nc) return; int t = avt++; if (t >= 270) { avt = 0; memmove(cola, cola + 1, --nc * sizeof *cola); return; } double k = t < 20 ? t / 20.0 : t > 250 ? (270 - t) / 20.0 : 1, y = -40 + 48 * k; char n[120], c[80]; snprintf(n, 120, "%s", txt(scr(0x5d46a0, 0, 1, (rv[]){R(4101 + 2 * cola[0])})));
    snprintf(c, 80, "%s", T("\302\241Logro conseguido!", "Achievement unlocked!")); double w = num(GM(0x1b49cb0, Rs(n))), w2 = num(GM(0x1b49cb0, Rs(c))); if (w2 > w) w = w2; w += 52; double x = 240 - w / 2;
    caja(x - 1, y - 1, x + w + 1, y + 37, 0x5a1fc8, 1); caja(x, y, x + w, y + 36, 0x20101a, 1); estira(2031, cola[0], x + 3, y + 3, 31, 31, 1); escribe(c, x + 42, y + 3, 0, 0x5fd8ff, 1); escribe(n, x + 42, y + 18, 0, 0xffffff, 1); }
/* ---- menu */
enum { P_MODS, P_ZONAS, P_TRUCOS, P_LOGROS }; static int abierto, pagina, sel, sel0, zona, zsala, previo, rep, anim, en_pausa; static const char *msj; static int msj_t;
static const char *COL_ES[] = {"Original", "Carmes\303\255", "Dorado", "Hielo", "Bosque", "Violeta"}, *COL_EN[] = {"Original", "Crimson", "Gold", "Ice", "Forest", "Violet"}; static const int COL[] = {0xffffff, 0x7a7aff, 0x66d9ff, 0xffe9a0, 0x9df5a8, 0xffb0d8}; enum { NCOL = 6 };
static const char *FPS_ES[] = {"Autom\303\241tico", "60", "45", "30"}, *FPS_EN[] = {"Automatic", "60", "45", "30"};
extern int g_letra, g_nletras; extern char g_letras[24][32]; void letras_ini(void), letra_pon(int);
static void ruta(char *r) { snprintf(r, 300, "%s/mods.ini", g_dir_guardar); }
static void guarda(void) { char r[300]; ruta(r); FILE *f = fopen(r, "w"); if (!f) return; fprintf(f, "letra=%s\ncolor=%d\ntactil=%d\ntrasero=%d\nfps=%d\niconos=%d\nvida=%d\n", g_letras[g_mods.letra], g_mods.color, g_mods.tactil, g_mods.trasero, g_mods.fps, g_mods.iconos, g_mods.vida); fclose(f); }
static void carga(void) { char r[300], l[80]; ruta(r); FILE *f = fopen(r, "r"); if (!f) return; while (fgets(l, 80, f)) { char *v = strchr(l, '='); if (!v) continue; *v++ = 0; v[strcspn(v, "\r\n")] = 0; int n = atoi(v); if (!strcmp(l, "letra")) { for (int i = 0; i < g_nletras; i++) if (!strcmp(g_letras[i], v)) g_mods.letra = i; } else if (!strcmp(l, "color")) g_mods.color = (unsigned)n < NCOL ? n : 0; else if (!strcmp(l, "tactil")) g_mods.tactil = !!n; else if (!strcmp(l, "trasero")) g_mods.trasero = !!n; else if (!strcmp(l, "fps")) g_mods.fps = n & 3; else if (!strcmp(l, "iconos")) g_mods.iconos = !!n; else if (!strcmp(l, "vida")) g_mods.vida = !!n; } fclose(f); }
/* zonas: las del propio selector del juego */
static int zi[100], nz; static char zn[100][40]; static short zr[100], zc[100]; /* primera sala y cuantas seguidas de la misma zona */
static void base(int r, char *o) { snprintf(o, 64, "%s", txt(GM(0x1c894d0, R(r)))); char *q = o + strlen(o); while (q > o && q[-1] >= '0' && q[-1] <= '9') q--; *q = 0; }
static void zonas_ini(void) { if (nz) return; int n = num(GM(0x1b55790, glo_v("stage_room"))); for (int i = 1; i < n && nz < 100; i++) { int r = num(glista("stage_room", i)); const char *s = txt(glista("stage_name", i)); if (r <= 9 || !*s || strstr(s, "Used") || strstr(s, "UNUSED")) continue; char a[64], b[64]; base(r, a); int c = 1; while (c < 14) { base(r + c, b); if (strcmp(a, b)) break; c++; } zi[nz] = i; zr[nz] = r; zc[nz] = c; snprintf(zn[nz++], 40, "%s", s); } }
static void va_a(int z, int k) { static const char *c0[] = {"freeze_game", "freeze_controls", "cutscene_playing", "dialogue_active", "player_frozen", "riding_dex", "fake_death"}; for (int i = 0; i < 7; i++) glo_pon(c0[i], 0); glo_pon("stage_selected", zi[z]); gm(0x1c9d680, 0, 0, 0); ir_sala(zr[z] + k); abierto = 0; linea("salto a la zona %d, sala %d", zi[z], zr[z] + k); }
static int filas(char t[][2][80]) { int n = 0;
#define F(a, ...) do { snprintf(t[n][0], 80, "%s", a); snprintf(t[n++][1], 80, __VA_ARGS__); } while (0)
#define SN(x) ((x) ? T("S\303\255", "On") : "No")
    if (pagina == P_MODS) { F(T("Tipo de letra", "Font"), "%s", g_letras[g_mods.letra]); F(T("Color de la letra", "Text colour"), "%s", (esp_() ? COL_ES : COL_EN)[g_mods.color]); F(T("Pantalla t\303\241ctil", "Touch screen"), "%s", SN(g_mods.tactil)); F(T("Panel trasero", "Rear touchpad"), "%s", SN(g_mods.trasero)); F(T("Botones dibujados", "Button icons"), "%s", g_mods.iconos ? "PlayStation" : "Xbox"); F(T("Im\303\241genes por segundo", "Frames per second"), "%s", (esp_() ? FPS_ES : FPS_EN)[g_mods.fps]); F(T("Ir a una zona", "Go to a zone"), "%s", ""); F(T("Trucos", "Cheats"), "%s", ""); F(T("Logros", "Achievements"), "%s", ""); }
    if (pagina == P_TRUCOS) { F(T("Vida infinita", "Infinite health"), "%s", SN(g_mods.vida)); F(T("Desbloquear todo", "Unlock everything"), "%s", ""); F(T("Llenar vida y curas", "Refill health"), "%s", ""); }
    return n; }
static void avisa(const char *s) { msj = s; msj_t = 150; }
static void son(void) { GM(0x1c9d500, R(180), R(1), R(0)); }
static void mueve(int d) { int c = 1; if (pagina == P_MODS) switch (sel) { case 0: g_mods.letra = (g_mods.letra + d + g_nletras) % g_nletras; break; case 1: g_mods.color = (g_mods.color + d + NCOL) % NCOL; break; case 2: g_mods.tactil ^= 1; break; case 3: g_mods.trasero ^= 1; break; case 4: g_mods.iconos ^= 1; break; case 5: g_mods.fps = (g_mods.fps + d) & 3; break; default: c = 0; }
    else if (pagina == P_TRUCOS && sel == 0) g_mods.vida ^= 1; else if (pagina == P_ZONAS) { zsala = (zsala + d + zc[zona]) % zc[zona]; c = 0; } else c = 0; if (c) guarda(); }
static void acepta(void) { son(); if (pagina == P_MODS) { if (sel < 6) mueve(1); else if (sel == 6) { if (!en_pausa) { avisa(T("Empieza una partida y abre Mods desde la pausa", "Start a game, then open Mods from the pause menu")); return; } zonas_ini(); sel0 = sel; pagina = P_ZONAS; zsala = 0; } else if (sel == 7) { if (!en_pausa) { avisa(T("Empieza una partida y abre Mods desde la pausa", "Start a game, then open Mods from the pause menu")); return; } sel0 = sel; sel = 0; pagina = P_TRUCOS; } else { sel0 = sel; sel = 0; pagina = P_LOGROS; } }
    else if (pagina == P_ZONAS) va_a(zona, zsala); else if (pagina == P_TRUCOS) { if (sel == 0) mueve(1); else if (sel == 1) { scr(0x5f32d0, 0, 0, 0); avisa(T("Todo desbloqueado", "Everything unlocked")); } else { glo_pon("current_health", glo("max_health")); glo_pon("health_orbs", glo("max_health_orbs")); avisa(T("Listo", "Done")); } } }
static void atras(void) { son(); if (pagina == P_MODS) abierto = 0; else { pagina = P_MODS; sel = sel0; } }
static void botones(int b) { /* b: pulsados ahora mismo */ char t[12][2][80]; int n = filas(t); if (b & 8192) { atras(); return; } if (b & 4096) { acepta(); return; }
    if (pagina == P_ZONAS) { int z = zona; if (b & 1) zona = (zona + nz - 1) % nz; if (b & 2) zona = (zona + 1) % nz; if (b & 256) zona = zona < 8 ? 0 : zona - 8; if (b & 512) zona = zona + 8 >= nz ? nz - 1 : zona + 8; if (z != zona) zsala = 0; }
    else if (pagina == P_LOGROS) { if (b & 4) sel = (sel + nlg - 1) % nlg; if (b & 8) sel = (sel + 1) % nlg; if (b & 1 && sel >= 8) sel -= 8; if (b & 2 && sel + 8 < nlg) sel += 8; return; }
    else { if (b & 1) sel = (sel + n - 1) % n; if (b & 2) sel = (sel + 1) % n; } if (b & 4) mueve(-1); if (b & 8) mueve(1); }
static void menu(void) { char t[12][2][80]; int n = filas(t); anim++; double br = .5 + .5 * sin(anim * .1); caja(0, 0, 480, 270, 0, .88); GM(0x1b44ec0, R(1)); GM(0x1b45040, R(2184), R(0), R(0), R(0), R(1), R(1), R(0), R(0xffffff), R(1));
    static const char *TI[] = {"MODS", "ZONAS", "TRUCOS", "LOGROS"}, *TE[] = {"MODS", "ZONES", "CHEATS", "ACHIEVEMENTS"}; escribe((esp_() ? TI : TE)[pagina], 240, 14, 1, 0xffffff, 1); const char *pie = T("Cruz: aceptar   C\303\255rculo: volver", "Cross: accept   Circle: back");
    if (pagina == P_ZONAS) { int a = zona - 4; if (a > nz - 9) a = nz - 9; if (a < 0) a = 0; for (int i = a; i < a + 9 && i < nz; i++) { double y = 34 + 22 * (i - a); estira(i == zona ? 2188 : 2185, i == zona ? br * 3 : 0, 52, y - 5, 376, 31, 1); escribe(zn[i], 80, y + 4, 0, 0xffffff, 1); if (zc[i] > 1) { char s[40]; if (i == zona) snprintf(s, 40, "< %s %d/%d >", T("sala", "room"), zsala + 1, zc[i]); else snprintf(s, 40, "%d", zc[i]); escribe(s, 400, y + 4, 2, i == zona ? 0x5fd8ff : 0xb0a0a0, 1); } } pie = T("Izq./der.: sala   L/R: saltar   Cruz: ir", "Left/right: room   L/R: skip   Cross: go"); }
    else if (pagina == P_LOGROS) { if (!nlg) return; int k = 0; for (int i = 0; i < nlg; i++) { int si = num(glista("ach", lg[i])) > 0; k += si; double x = 59 + 46 * (i % 8), y = 100 + 46 * (i / 8); if (i == sel) caja(x - 2, y - 2, x + 42, y + 42, 0x5fd8ff, .5 + br / 2); estira(si ? 2031 : 2446, i, x, y, 40, 40, 1); if (i == sel) { estira(si ? 2031 : 2446, i, 24, 30, 62, 62, 1); escribe(txt(scr(0x5d46a0, 0, 1, (rv[]){R(4101 + 2 * i)})), 96, 36, 0, 0xffffff, 1); GM(0x1b44ec0, R(1)); GM(0x1b44f00, R(0xd8d0d0)); GM(0x1b44f40, R(0)); GM(0x1b45fe0, R(96), R(54), scr(0x5d46a0, 0, 1, (rv[]){R(4102 + 2 * i)}), R(12), R(360)); } } char s[40]; snprintf(s, 40, "%d / %d", k, nlg); escribe(s, 456, 14, 2, 0x5fd8ff, 1); pie = T("C\303\255rculo: volver", "Circle: back"); }
    else for (int i = 0; i < n; i++) { double y = 34 + 23 * i; estira(i == sel ? 2188 : 2185, i == sel ? br * 3 : 0, 52, y - 5, 376, 31, 1); if (t[i][1][0]) { char s[90]; escribe(t[i][0], 80, y + 4, 0, 0xffffff, 1); snprintf(s, 90, i == sel ? "< %s >" : "%s", t[i][1]); escribe(s, 400, y + 4, 2, i == sel ? 0x5fd8ff : 0xe0d0d0, 1); } else escribe(t[i][0], 240, y + 4, 1, 0xffffff, 1); }
    if (msj_t > 0) msj_t--, pie = msj; escribe(pie, 240, 246, 1, msj_t > 0 ? 0x5fd8ff : 0xb0a0a0, 1); }
static void pinta_todo(void) { if (!nc && !abierto) return; double w = num(gm(0x1c50ff0, 0, 0, 0)), h = num(gm(0x1c50fb0, 0, 0, 0)); rv f = gm(0x1b44610, 0, 0, 0), ha = gm(0x1b44630, 0, 0, 0), va = gm(0x1b44750, 0, 0, 0), co = gm(0x1b445a0, 0, 0, 0), al = gm(0x1b44560, 0, 0, 0);
    GM(0x1c52250, R(480), R(270)); GM(0x1b44f20, R(fuente())); GM(0x1b44fa0, R(0)); if (abierto) menu(); aviso(); GM(0x1c52250, R(w), R(h)); GM(0x1b44f20, f); GM(0x1b44f40, ha); GM(0x1b44fa0, va); GM(0x1b44f00, co); GM(0x1b44ec0, al); }
/* ---- color de la letra: solo cambia los textos blancos */
static gancho_fn o_tx[4]; static uint64_t g_tx(int k, uint32_t esp, uint32_t ecx, uint32_t edx) { if (!g_mods.color) return o_tx[k](esp, ecx, edx); uint32_t sv = g_pila; g_pila = esp - 64; int c = num(gm(0x1b445a0, 0, 0, 0)), si = (c & 0xffffff) == 0xffffff; if (si) GM(0x1b44f00, R(COL[g_mods.color])); uint64_t r = o_tx[k](esp, ecx, edx); if (si) GM(0x1b44f00, R(c)); g_pila = sv; g_esp = esp + 4; return r; }
#define TX(k) static uint64_t g_tx##k(uint32_t a, uint32_t b, uint32_t c) { return g_tx(k, a, b, c); }
TX(0) TX(1) TX(2) TX(3)
static gancho_fn o_lin; static uint64_t g_lin(uint32_t esp, uint32_t ecx, uint32_t edx) { uint64_t r = o_lin(esp, ecx, edx); uint32_t sv = g_pila; g_pila = esp - 64; pinta_todo(); g_pila = sv; g_esp = esp + 4; return r; }
/* salir del juego: el motor desmonta cosas de Windows que aqui no existen; se da medio segundo a que acabe de guardar y se cierra */
static int l_salir; static void mira_salida(void) { uint32_t *q = P(D(0x20c4208)); if (*q == (uint32_t)-100) { *q = -1; if (!l_salir) l_salir = 30; } if (l_salir && --l_salir == 0) { linea("salida pedida por el jugador"); exit(0); } }
void mods_ini(void) { g_mods_on = 1; letras_ini(); carga(); o_pon = gancho_pon(0x1ca78d0, g_pon); o_mira = gancho_pon(0x1ca7220, g_mira); o_lin = gancho_pon(0x13ad6b0, g_lin); static const uint32_t V[4] = {0x1b45e60, 0x1b45fe0, 0x1b46180, 0x1b46380}; gancho_fn G[4] = {g_tx0, g_tx1, g_tx2, g_tx3}; for (int i = 0; i < 4; i++) o_tx[i] = gancho_pon(V[i], G[i]); }
static double pau_hecho; static void amplia_pausa(void) { double id = busca_ins(PAUSA, 0); if (id < 0 || id == pau_hecho) return; if (largo(id, "text_main") != 4) return; pau_hecho = id; char b[4][80]; for (int i = 0; i < 4; i++) snprintf(b[i], 80, "%s", txt(elem(id, "text_main", i))); const char *s[] = {b[0], b[1], b[2], b[3], "Mods"}; pon_lista(id, "text_main", 5, s); }
/* botones dibujados: se cambia la hoja de imagenes de Xbox por la de PlayStation en la tabla del motor */
static void pon_iconos(int ps) { static int ya; static uint32_t o[2]; uint32_t t = M32(D(0x2161e34)); if (!t || ya == ps) return; if (!o[0]) o[0] = M32(t + 4 * 1595), o[1] = M32(t + 4 * 1600); M32(t + 4 * 1595) = ps ? M32(t + 4 * 1596) : o[0]; M32(t + 4 * 1600) = ps ? M32(t + 4 * 1601) : o[1]; ya = ps; }
/* ---- tactil. Jugando: iconos del marcador (vida: curar; magia: cambiar magia; arma: cambiar arma) y, abajo, izquierda = L2, derecha = R2, centro = los dos.
 * Panel trasero: mitad izquierda = L2, mitad derecha = R2. En los menus se toca la opcion. Todo se puede apagar en MODS. */
static void tactil(double tit, double pau) { static int antes; int hay = g_mods.tactil && g_toque.n > 0, nuevo = hay && !antes; antes = g_toque.n > 0; int X = g_toque.x[0] / 4, Y = g_toque.y[0] / 4;
    if (abierto) { if (!nuevo || abierto < 6) return; char t[12][2][80]; int n = filas(t); if (Y > 240) { atras(); return; } if (pagina == P_LOGROS) { int c = (X - 59) / 46, f = (Y - 100) / 46; if (X >= 59 && Y >= 100 && c < 8 && f * 8 + c < nlg) sel = f * 8 + c; return; }
        if (pagina == P_ZONAS) { int a = zona - 4; if (a > nz - 9) a = nz - 9; if (a < 0) a = 0; int i = a + (Y - 34) / 22; if (Y < 34 || i >= nz || i >= a + 9) return; if (i != zona) zona = i, zsala = 0; else if (X > 300 && zc[i] > 1) mueve(X > 370 ? 1 : -1); else acepta(); return; }
        int i = (Y - 34) / 23; if (Y < 34 || i >= n) return; sel = i; if (t[i][1][0]) son(), mueve(X > 300 && X < 350 ? -1 : 1); else acepta(); return; }
    double id = tit > 0 ? tit : pau; if (id > 0) { if (!nuevo) return; if (tit > 0 && ins(id, "menu") == 0) { g_mando.botones |= 4096; return; } if (tit > 0 ? ins(id, "menu") != 1 : ins(id, "menu") > 0) { if (Y > 240) g_mando.botones |= 8192; return; } double y0 = ins(id, "yy_main"), e = ins(id, "spacing"); int n = largo(id, "text_main"), i = e > 0 ? (int)floor((Y - y0 + 2) / e) : -1; if (X < 90 || X > 390 || i < 0 || i >= n) return; ins_pon(id, "selection", i); g_mando.botones |= 4096; return; }
    if (hay) for (int i = 0; i < g_toque.n; i++) { int x = g_toque.x[i] / 4, y = g_toque.y[i] / 4; if (y < 66) { if (x < 170) g_mando.botones |= 32768; else if (x > 420) g_mando.botones |= 512; else if (x > 360) g_mando.botones |= 256; } else if (y > 130) { if (x < 200) g_mando.lt = 255; else if (x > 280) g_mando.rt = 255; else g_mando.lt = g_mando.rt = 255; } }
    if (g_mods.trasero) for (int i = 0; i < g_toque.nt; i++) { if (g_toque.xt[i] < 960) g_mando.lt = 255; else g_mando.rt = 255; } }
void mods_frame(void) { mira_salida(); if (!g_mods_on || g_frame < 60) return; logros_ini(); if (!nlg) return; double tit = busca_ins(TITULO, 0), pau = tit > 0 ? -4 : busca_ins(PAUSA, 0); tactil(tit, pau); int b = g_mando.botones, p; if (b & 16 && abierto) b |= 4096; { int ex = g_mando.eje[0], ey = g_mando.eje[1]; if (abierto) b |= (ex < -16000 ? 4 : 0) | (ex > 16000 ? 8 : 0) | (ey > 16000 ? 1 : 0) | (ey < -16000 ? 2 : 0); } p = b & ~previo; if (b & 15 && b == previo) { if (++rep > 24 && rep % 5 == 0) p = b & 15; } else rep = 0; previo = b;
    if (g_letra != g_mods.letra) letra_pon(glo("language_selected") == 6 ? 0 : g_mods.letra);
    pon_iconos(g_mods.iconos); if (g_mods.vida) { double m = glo("max_health"); if (m > 0) glo_pon("current_health", m); }
    if (tit > 0) amplia_titulo(); if (pau > 0) amplia_pausa(); if (l_guarda && --l_guarda == 0) scr(0x5fd810, 0, 0, 0);
    if (abierto) { if (tit <= 0 && pau <= 0) abierto = 0; else { if (abierto++ > 6) botones(p); g_mando.botones = 0; memset(g_mando.eje, 0, sizeof g_mando.eje); g_mando.lt = g_mando.rt = 0; return; } }
    double id = tit > 0 ? tit : pau; if (id > 0 && p & (4096 | 16) && !(tit <= 0 && p & 16) && (tit > 0 ? ins(id, "menu") == 1 : !(ins(id, "menu") > 0)) && ins(id, "selection") == (tit > 0 ? 2 : 4) && !(ins(id, "no_input") > 0)) { abierto = 1; pagina = P_MODS; sel = 0; msj_t = 0; en_pausa = tit <= 0; son(); g_mando.botones &= ~(4096 | 16); } }
#ifndef TRADUCIDO
gancho_fn gancho_pon(uint32_t va, gancho_fn f) { return 0; } /* con el codigo original (solo para comparar en el PC) no hay ganchos: MODS no se usa */
#endif

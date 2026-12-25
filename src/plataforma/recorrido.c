/* Recorrido automatico por las salas del juego, con pulsaciones al azar (mono). Codigo propio.
 * Orden (TOUR en el PC, tour.txt en la consola): "salas=16-60,99 espera=130 quieto=45 mono=200 semilla=1 foto=80 listo=1"
 *   listo=1: todo desbloqueado. La vida se repone siempre: el mono recibe danio de verdad pero no se muere. */
#include "gml.h"
#include <stdlib.h>
extern uint32_t g_mem_juego; extern uint64_t reloj_us(void); extern int g_foto, g_foto_va; /* las da la plataforma */
static int uno(const char *s, const char *n, int d) { const char *p = strstr(s, n); return p ? atoi(p + strlen(n)) : d; }
static int lista[2048], nl, ya; static uint32_t az; static uint32_t azar(uint32_t n) { az = az * 1664525 + 1013904223; return (az >> 12) % n; }
static void lee(const char *s) { const char *p = strstr(s, "salas="); if (!p) { for (int i = 0; i < 343; i++) lista[nl++] = i; return; } p += 6; while (*p >= '0' && *p <= '9') { char *q; int a = strtol(p, &q, 10), b = a; if (*q == '-') b = strtol(q + 1, &q, 10); for (; a <= b && nl < 2048; a++) lista[nl++] = a; p = *q == ',' ? q + 1 : q; } }
/* mono: mantiene una direccion y va pulsando; casi siempre hacia la derecha, como quien avanza */
static void mono(void) { static int hd, d, hb, b; if (hd-- <= 0) { d = (int[]){8, 8, 8, 8, 4, 4, 1, 2, 9, 0}[azar(10)]; hd = 10 + azar(70); }
    if (hb-- <= 0) { b = (int[]){4096, 4096, 16384, 16384, 16384, 32768, 8192, 256, 512, -1, -2, 0}[azar(12)]; hb = 3 + azar(22); if (azar(3) == 0) hb = 2, b = 0; }
    g_mando.botones = d | (b > 0 ? b : 0); g_mando.lt = b == -1 ? 255 : 0; g_mando.rt = b == -2 ? 255 : 0; }
int recorrido(const char *s) { static int e, k, t, n, malos, peores, pe_fr; static uint64_t t0, tj; static double sum, peor, carga; static int quieto, mon, foto, vista;
    if (!s || !*s) return 0; uint64_t ah = reloj_us(); double ms = (ah - t0) / 1000.0; t0 = ah;
    if (!ya) { ya = 1; lee(s); az = uno(s, "semilla=", 1); quieto = uno(s, "quieto=", 45); mon = uno(s, "mono=", 200); foto = uno(s, "foto=", 0); linea("[recorrido] %d salas", nl); }
    if (e == 0) { if (g_frame < uno(s, "espera=", 130)) return 1; if (uno(s, "listo=", 1)) scr(0x5f32d0, 0, 0, 0); e = 1; }
    if (e == 1) { if (k >= nl) { linea("[recorrido] FIN de %d salas en el frame %d", nl, g_frame); e = 4; return 2; }
        static const char *z[] = {"freeze_game", "freeze_controls", "cutscene_playing", "dialogue_active", "player_frozen", "riding_dex", "fake_death"}; for (int i = 0; i < 7; i++) glo_pon(z[i], 0);
        g_mando.botones = 0; ir_sala(lista[k]); tj = ah; t = 0; e = 2; n = malos = peores = 0; sum = peor = 0; return 1; }
    if (e == 2) { carga = (ah - tj) / 1000.0; if (++t < 3) return 1; e = 3; t = 0; vista = sala(); }
    if (e == 3) { t++; if (t == 3 && uno(s, "puertas=", 0)) for (int i = 0, m = cuantas(-3); i < m; i++) { double id = busca_ins(-3, i); if (ins_hay(id, "to_room") && ins_hay(id, "x_goto")) linea("PUERTA %d %g %g %g %g %g", sala(), ins(id, "to_room"), ins(id, "x_goto"), ins(id, "y_goto"), ins(id, "x"), ins(id, "y")); } double mh = glo("max_health"); if (mh > 0) glo_pon("current_health", mh); if (t > 10) { n++; sum += ms; if (ms > peor) peor = ms, pe_fr = t; if (ms > 17.6) malos++; if (ms > 25) peores++; } g_foto_va = foto && t >= foto - 4 && t < foto; if (foto && t == foto) g_foto = lista[k] + 1; if (t > quieto) mono();
        if (t >= quieto + mon) { int q = sala(); linea("[recorrido] %d/%d sala %d%s: carga %.0f ms, media %.2f ms, peor %.1f ms (f%d), %d>17.6, %d>25 de %d, memoria %.1f MiB%s", k + 1, nl, lista[k], vista == lista[k] ? "" : " (se fue)", carga, sum / n, peor, pe_fr, malos, peores, n, g_mem_juego / 1048576.0, q != lista[k] ? " -> otra sala" : ""); if (q != lista[k]) linea("   acaba en la sala %d", q); k++; e = 1; g_mando.botones = 0; g_mando.lt = g_mando.rt = 0; } }
    return 1; }

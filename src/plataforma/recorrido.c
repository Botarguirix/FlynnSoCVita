/* Recorrido automatico por las salas del juego, con pulsaciones al azar (mono). Codigo propio.
 * Orden (TOUR en el PC, tour.txt en la consola): "salas=16-60,99 espera=130 quieto=45 mono=200 semilla=1 foto=80 listo=1"
 *   jefe=N: en cada sala pelea con el jefe hasta N frames (persigue y ataca; cada 2 s se le quita un 5 % para no eternizarse) y sigue hasta que la historia cambia de sala. Usar con listo=0.
 *   menus=1: el mono abre tambien la pausa y el inventario y anda por ellos.
 *   listo=1: todo desbloqueado. La vida se repone siempre: el mono recibe danio de verdad pero no se muere. */
#include "gml.h"
#include <stdlib.h>
extern uint32_t g_mem_juego; extern uint64_t reloj_us(void); extern int g_foto, g_foto_va; /* las da la plataforma */
static int uno(const char *s, const char *n, int d) { const char *p = strstr(s, n); return p ? atoi(p + strlen(n)) : d; }
static int lista[2048], nl, ya; static uint32_t az; static uint32_t azar(uint32_t n) { az = az * 1664525 + 1013904223; return (az >> 12) % n; }
static void lee(const char *s) { const char *p = strstr(s, "salas="); if (!p) { for (int i = 0; i < 343; i++) lista[nl++] = i; return; } p += 6; while (*p >= '0' && *p <= '9') { char *q; int a = strtol(p, &q, 10), b = a; if (*q == '-') b = strtol(q + 1, &q, 10); for (; a <= b && nl < 2048; a++) lista[nl++] = a; p = *q == ',' ? q + 1 : q; } }
/* mono: mantiene una direccion y va pulsando; casi siempre hacia la derecha, como quien avanza */
static int menus; static void mono(void) { static int hd, d, hb, b; if (hd-- <= 0) { d = (int[]){8, 8, 8, 8, 4, 4, 1, 2, 9, 0}[azar(10)]; hd = 10 + azar(70); }
    if (hb-- <= 0) { b = (int[]){4096, 4096, 16384, 16384, 16384, 32768, 8192, 256, 512, -1, -2, 0}[azar(12)]; hb = 3 + azar(22); if (azar(3) == 0) hb = 2, b = 0; if (menus && azar(12) == 0) b = azar(2) ? 16 : 32, hb = 3; }
    g_mando.botones = d | (b > 0 ? b : 0); g_mando.lt = b == -1 ? 255 : 0; g_mando.rt = b == -2 ? 255 : 0; }
/* jefes: devuelve cual mientras haya alguno en la sala */
static int caza(int t) { static const short J[] = {496, 498, 501, 502, 508, 520, 530, 531, 532, 537, 544, 552, 553, 554, 555, 423, 424, 425, 426}; static int antes; int hay = 0; double yo = busca_ins(27, 0);
    if (yo > 0) for (unsigned i = 0; i < sizeof J / 2 && !hay; i++) { double id = busca_ins(J[i], 0); if (id <= 0 || !ins_hay(id, "hp") || !ins_hay(id, "hp_start")) continue; double hp = ins(id, "hp"), h0 = ins(id, "hp_start"); if (hp <= 0) continue; hay = J[i];
        if (t < 80) antes = 0; if (hay != antes) linea("[jefe] %d aparece con %g de vida, f%d", hay, hp, t); if (t % 120 == 0 && hp > h0 * .06) ins_pon(id, "hp", hp - h0 * .05); if (t % 600 == 0) linea("[jefe] %d vida %g de %g", hay, hp, h0);
        if (hp < h0 * .1 && t % 90 == 0) { ins_pon(yo, "x", ins(id, "x") - 20); ins_pon(yo, "y", ins(id, "y")); } /* a los que vuelan no se llega andando: el ultimo golpe se da de cerca */
        double dx = ins(id, "x") - ins(yo, "x"), dy = ins(id, "y") - ins(yo, "y"); g_mando.botones = (dx > 25 ? 8 : dx < -25 ? 4 : 0) | (t % 14 < 3 ? 16384 : 0) | (dy < -45 && t % 50 < 18 ? 4096 : 0) | (t % 170 < 4 ? 32768 : 0); g_mando.lt = t % 240 < 4 ? 255 : 0; }
    if (!hay) { if (antes && t > 80) linea("[jefe] %d vencido, f%d", antes, t); mono(); if (t % 40 < 3) g_mando.botones = 4096; /* a ratos va a lo que tiene un «!» (puertas, personas, final de zona) y pulsa arriba */
        static const short Q[] = {564, 271, 823, 82, 128, 98, 97}; if (yo > 0 && t / 300 % 2 == 0) for (unsigned i = 0; i < sizeof Q / 2; i++) { double id = busca_ins(Q[i], 0); if (id <= 0) continue; double dx = ins(id, "x") - ins(yo, "x"); g_mando.lt = g_mando.rt = 0; g_mando.botones = dx > 6 ? 8 : dx < -6 ? 4 : t % 30 < 4 ? 1 : 0; if (t % 60 > 55) g_mando.botones |= 4096; break; } } antes = hay; return hay; }
int recorrido(const char *s) { static int e, k, t, n, malos, peores, pe_fr; static uint64_t t0, tj; static double sum, peor, carga; static int quieto, mon, foto, vista, jefe;
    if (!s || !*s) return 0; uint64_t ah = reloj_us(); double ms = (ah - t0) / 1000.0; t0 = ah;
    if (!ya) { ya = 1; lee(s); az = uno(s, "semilla=", 1); quieto = uno(s, "quieto=", 45); mon = uno(s, "mono=", 200); foto = uno(s, "foto=", 0); jefe = uno(s, "jefe=", 0); menus = uno(s, "menus=", 0); if (jefe) mon = jefe; linea("[recorrido] %d salas", nl); }
    if (e == 0) { if (g_frame < uno(s, "espera=", 130)) return 1; if (uno(s, "listo=", 1)) scr(0x5f32d0, 0, 0, 0); e = 1; }
    if (e == 1) { if (k >= nl) { linea("[recorrido] FIN de %d salas en el frame %d", nl, g_frame); e = 4; return 2; }
        static const char *z[] = {"freeze_game", "freeze_controls", "cutscene_playing", "dialogue_active", "player_frozen", "riding_dex", "fake_death"}; for (int i = 0; i < 7; i++) glo_pon(z[i], 0);
        if (jefe) { static const struct { const char *n; int v; } a[] = {{"weapon_unlocks", 3}, {"weapon", 1}, {"weapon_switch_buffer", 1}, {"healing_unlocked", 1}, {"magic_unlocked", 1}, {"wall_jump", 1}, {"special_arrows_collected", 3}, {"max_health", 8}, {"current_health", 8}, {"health_orbs", 5}, {"max_health_orbs", 5}}; for (int i = 0; i < 11; i++) glo_pon(a[i].n, a[i].v); } /* armas, pero con la historia sin hacer */
        g_mando.botones = 0; ir_sala(lista[k]); tj = ah; t = 0; e = 2; n = malos = peores = 0; sum = peor = 0; return 1; }
    if (e == 2) { carga = (ah - tj) / 1000.0; if (++t < 3) return 1; e = 3; t = 0; vista = sala(); }
    if (e == 3) { t++; if (t == 3 && uno(s, "puertas=", 0)) for (int i = 0, m = cuantas(-3); i < m; i++) { double id = busca_ins(-3, i); if (ins_hay(id, "to_room") && ins_hay(id, "x_goto")) linea("PUERTA %d %g %g %g %g %g", sala(), ins(id, "to_room"), ins(id, "x_goto"), ins(id, "y_goto"), ins(id, "x"), ins(id, "y")); } double mh = glo("max_health"); if (mh > 0) glo_pon("current_health", mh); if (t > 10) { n++; sum += ms; if (ms > peor) peor = ms, pe_fr = t; if (ms > 17.6) malos++; if (ms > 25) peores++; } g_foto_va = foto && t >= foto - 4 && t < foto; if (foto && t == foto) g_foto = lista[k] + 1; if (t > quieto) { if (!jefe) mono(); else { static int s0, sig; int q = sala(); if (t == quieto + 1) s0 = q; caza(t); if (foto && t % foto < 4) g_foto_va = 1; if (foto && t % foto == 3) g_foto = lista[k] * 1000 + t / foto; if (q != s0) { linea("[jefe] de la sala %d pasa a la %d, f%d", s0, q, t); s0 = q; sig++; } } }
        if (t >= quieto + mon) { int q = sala(); linea("[recorrido] %d/%d sala %d%s: carga %.0f ms, media %.2f ms, peor %.1f ms (f%d), %d>17.6, %d>25 de %d, memoria %.1f MiB%s", k + 1, nl, lista[k], vista == lista[k] ? "" : " (se fue)", carga, sum / n, peor, pe_fr, malos, peores, n, g_mem_juego / 1048576.0, q != lista[k] ? " -> otra sala" : ""); if (q != lista[k]) linea("   acaba en la sala %d", q); k++; e = 1; g_mando.botones = 0; g_mando.lt = g_mando.rt = 0; } }
    return 1; }

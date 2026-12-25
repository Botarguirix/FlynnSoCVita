/* Hablar con el motor del juego desde codigo propio. Codigo propio: solo direcciones y nombres. */
#include "gml.h"
static int toca_x, toca_y, toca_n; /* dedo de prueba: toca X Y FRAMES (X negativa: panel trasero) */
#include <math.h>
uint32_t g_pila;
uint32_t gcall(uint32_t va, int n, const uint32_t *a) { if (!g_pila) return llama(va, n, a);
#if defined(TRADUCIDO) || defined(__vita__)
    uint32_t p = g_pila, e = (p - 0x100 - 4 * n) & ~15u; memcpy(P(e + 4), a, 4 * n); M32(e) = 0x7e7e7e7e; g_pila = e; uint64_t x_dispatch(uint32_t, uint32_t, uint32_t, uint32_t); uint32_t r = x_dispatch(va, e, 0, 0); g_pila = p; return r;
#endif
}
rv R(double x) { rv v = {{.r = x}, 0, 0}; return v; }
/* los textos se dejan en una rueda: el juego los usa durante la llamada o apunta uno mas en su cuenta y nunca llega a cero */
rv Rs(const char *s) { static struct { const char *s; int ref, n; } t[256]; static char *b[256]; static int k; k = (k + 1) & 255; if (t[k].ref > 1 << 24) t[k].ref = 0; free(b[k]); b[k] = strdup(s); t[k].s = b[k]; t[k].ref = 1 << 24; t[k].n = strlen(s); rv v = {{.p = {U(&t[k]), 0}}, 0, 1}; return v; }
double num(rv v) { switch (v.k & 0xffffff) { case 0: case 13: return v.v.r; case 7: return (int32_t)v.v.p[0]; case 10: return v.v.i; } return NAN; }
const char *txt(rv v) { return (v.k & 0xffffff) == 1 && v.v.p[0] ? P(M32(v.v.p[0])) : ""; }
rv gm(uint32_t va, uint32_t yo, int n, const rv *a) { static rv z[4][17]; static int d; rv *q = z[d++ & 3]; memset(q, 0, sizeof z[0]); q[16].k = 5; if (n > 16) n = 16; memcpy(q, a, n * sizeof(rv)); if (!yo) yo = SELLO_GLOBAL; gcall(va, 5, (uint32_t[]){U(&q[16]), yo, yo, n, U(q)}); d--; return q[16]; }
rv scr(uint32_t va, uint32_t yo, int n, const rv *a) { rv q[8] = {0}, res = {{0}, 0, 5}; uint32_t pp[8]; for (int i = 0; i < n && i < 8; i++) q[i] = a[i], pp[i] = U(&q[i]); if (!yo) yo = SELLO_GLOBAL; gcall(va, 5, (uint32_t[]){yo, yo, U(&res), n, U(pp)}); return res; }
rv glo_v(const char *n) { return GM(0x1b280a0, Rs(n)); } double glo(const char *n) { return num(glo_v(n)); }
int glo_hay(const char *n) { return num(GM(0x1b27fe0, Rs(n))) > 0; }
void glo_pon(const char *n, double x) { GM(0x1b28140, Rs(n), R(x)); }
double ins(double id, const char *n) { return num(GM(0x1b28380, R(id), Rs(n))); }
void ins_pon(double id, const char *n, double x) { GM(0x1b286a0, R(id), Rs(n), R(x)); }
int ins_hay(double id, const char *n) { return num(GM(0x1b281b0, R(id), Rs(n))) > 0; }
int cuantas(int obj) { return num(GM(0x1b50fb0, R(obj))); }
double busca_ins(int obj, int k) { return num(GM(0x1b50dd0, R(obj), R(k))); }
/* sala actual: la variable del motor */
int sala(void) { return M32(D(0x2163f10)); }
void ir_sala(int r) { GM(0x1b53500, R(r)); }
/* ordenes de prueba: "frame:orden;frame:orden;..." (ORDEN en el PC, ordenes.txt en la consola)
 *   sala N | g NOMBRE | gp NOMBRE VALOR | i OBJ NOMBRE | ip OBJ NOMBRE VALOR | nombres OBJ | globales | crea OBJ X Y PROF | scr DIR [v...] | objs */
static void ve(const char *n, rv v) { int k = v.k & 0xffffff; if (k == 1) linea("  %s = \"%s\"", n, txt(v)); else if (k == 2) linea("  %s = lista de %d", n, (int)num(GM(0x1b55790, v))); else linea("  %s = %g (k%d)", n, num(v), k); }
static void lista(rv v, void (*f)(const char *, double), double id) { int n = num(GM(0x1b55790, v)); for (int i = 0; i < n; i++) { rv e = GM(0x1b55570, v, R(i)); f(txt(e), id); } }
static void vi(const char *n, double id) { ve(n, GM(0x1b28380, R(id), Rs(n))); }
static void una(char *o) { char c[16] = "", a[64] = "", b[64] = ""; double x = 0, y = 0, z = 0; sscanf(o, "%15s %63s %63s %lf %lf %lf", c, a, b, &x, &y, &z); linea("ORDEN frame %d: %s", g_frame, o);
    if (!strcmp(c, "sala")) ir_sala(atoi(a)); else if (!strcmp(c, "g")) ve(a, glo_v(a)); else if (!strcmp(c, "gp")) glo_pon(a, atof(b));
    else if (!strcmp(c, "i")) for (int i = 0; i < cuantas(atoi(a)) && i < 8; i++) vi(b, busca_ins(atoi(a), i)); else if (!strcmp(c, "is")) for (int i = 0; i < cuantas(atoi(a)); i++) GM(0x1b286a0, R(busca_ins(atoi(a), i)), Rs(b), R(x)); else if (!strcmp(c, "ip")) for (int i = 0; i < cuantas(atoi(a)); i++) ins_pon(busca_ins(atoi(a), i), b, x);
    else if (!strcmp(c, "nombres")) { double id = busca_ins(atoi(a), 0); linea("instancia %g de %d", id, cuantas(atoi(a))); if (id > 0) lista(GM(0x1b284d0, R(id)), vi, id); }
    else if (!strcmp(c, "globales")) lista(GM(0x1b284d0, R(-5)), vi, -5); else if (!strcmp(c, "crea")) { double id = num(GM(0x1b50880, R(atof(b)), R(x), R(y), R(atoi(a)))); linea("  creado %g", id); }
    else if (!strcmp(c, "scr")) { rv q[3] = {R(atof(b)), R(x), R(y)}; ve("resultado", scr(strtoul(a, 0, 16), 0, 3, q)); }
    else if (!strcmp(c, "sprites")) { for (int i = 0; i < 5000; i++) { if (num(GM(0x1c8bee0, R(i))) < 1) continue; const char *n = txt(GM(0x1c8c430, R(i))); if (strstr(n, a)) linea("  sprite %d %s %gx%g x%g", i, n, num(GM(0x1c8c6d0, R(i))), num(GM(0x1c8c3f0, R(i))), num(GM(0x1c8c560, R(i)))); } }
    else if (!strcmp(c, "lista")) { rv v = atoi(a) < 0 ? glo_v(b) : GM(0x1b28380, R(busca_ins(atoi(a), 0)), Rs(b)); int n = num(GM(0x1b55790, v)); for (int i = 0; i < n && i < 120; i++) { char t[24]; sprintf(t, "%s[%d]", b, i); ve(t, GM(0x1b55570, v, R(i))); } }
    else if (!strcmp(c, "letra")) { uint32_t f = M32(M32(D(0x2165f4c)) + 4 * atoi(a)), g = M32(f + 0x14); for (int k = 0; k < 0xa0; k += 16) linea("  +%02x: %08x %08x %08x %08x  %g %g %g %g", k, M32(f + k), M32(f + k + 4), M32(f + k + 8), M32(f + k + 12), *(float *)P(f + k), *(float *)P(f + k + 4), *(float *)P(f + k + 8), *(float *)P(f + k + 12)); for (int i = 0; i < 3; i++) { uint32_t q = M32(g + 4 * (i * 33)); linea("  signo %d: %04x %d %d %d %d %d %d %d", i, M16(q), (short)M16(q + 2), (short)M16(q + 4), (short)M16(q + 6), (short)M16(q + 8), (short)M16(q + 10), (short)M16(q + 12), (short)M16(q + 14)); } }
    else if (!strcmp(c, "toca")) toca_x = atoi(a), toca_y = atoi(b), toca_n = x > 0 ? x : 4;
    else if (!strcmp(c, "logro")) scr(0x5fa560, 0, 1, (rv[]){R(atoi(a))});
    else if (!strcmp(c, "objs")) { char t[900] = ""; int l = 0; for (int i = 0; i < 875 && l < 860; i++) { int n = cuantas(i); if (n > 0) l += sprintf(t + l, " %d:%d", i, n); } linea("sala %d objetos%s", sala(), t); } else linea("  orden desconocida"); }
void ordena(const char *s) { if (toca_n > 0) { toca_n--; if (toca_x < 0) g_toque.nt = 1, g_toque.xt[0] = -toca_x, g_toque.yt[0] = toca_y; else g_toque.n = 1, g_toque.x[0] = toca_x, g_toque.y[0] = toca_y; } else if (!toca_n) toca_n = -1, memset(&g_toque, 0, sizeof g_toque); while (s && *s) { int f = atoi(s); const char *p = strchr(s, ':'), *q = strchr(s, ';'); if (!p) return; if (f == g_frame) { char t[200]; int n = q ? q - p - 1 : (int)strlen(p + 1); if (n > 199) n = 199; memcpy(t, p + 1, n); t[n] = 0; while (n && (t[n - 1] == '\n' || t[n - 1] == '\r')) t[--n] = 0; una(t); } s = q ? q + 1 : 0; } }

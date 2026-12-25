/* Versiones nativas de las piezas del motor que mas se llaman (miles de veces por imagen). Codigo propio; hacen exactamente lo mismo que las traducidas,
 * que siguen disponibles como O_... para los casos raros. Los numeros son direcciones del ejecutable de la version 1.1.0.0. */
#include "d3d.h"
#define O(a) uint64_t O_##a(uint32_t, uint32_t, uint32_t);
#define N(a) O(a) uint64_t F_##a(uint32_t esp, uint32_t ecx, uint32_t edx)
#define MF_(a) (*(const float *)P(a))
#define MD_(a) (*(const double *)P(a))
/* tabla de variables: [0] tamanio, [8] mascara, [16] casillas de 12 bytes con el hash al final. Devuelve la casilla o -1 */
static inline __attribute__((always_inline)) int halla(uint32_t m, uint32_t clave, uint32_t *edx, uint32_t *ecx) {
    uint32_t h = (1u - clave * 0x61c8864fu) & 0x7fffffffu, ms = M32(m + 8), t = M32(m + 16), i = ms & h; int d = 0; uint32_t e = M32(t + 12 * i + 8); *ecx = 3 * i;
    while (e) { if (e == h) { *edx = h; return i; } uint32_t c = ms & e, q = (M32(m) - c + i) & ms; *ecx = c; if (d > (int)q) { *edx = q; return -1; } i = (i + 1) & ms; d++; *ecx = 3 * i; e = M32(t + 12 * i + 8); }
    *edx = 0; return -1; }
N(1b28980) { uint32_t d, c; int i = halla(ecx, M32(M32(esp + 4)), &d, &c); g_re[1] = c; return RET(i, d); }
/* variable de una instancia por numero: en ella o en su objeto padre; si no existe, la crea la original */
N(1b33750) { uint32_t m = M32(ecx + 0x2c), k = M32(esp + 4), d, c; if (m) { int i = halla(m, k, &d, &c); uint32_t t = M32(m + 16) + 12 * i; if (i >= 0 && t) return RET(M32(t), d);
        uint32_t p = M32(ecx + 0x10); if (p) { m = M32(p + 0x2c); i = halla(m, k, &d, &c); t = M32(m + 16) + 12 * i; if (i >= 0 && t) return RET(M32(t), d); } }
    return O_1b33750(esp, ecx, edx); }
N(1b337f0) { uint32_t m = M32(ecx + 0x2c), d, c; if (m) { int i = halla(m, M32(esp + 4), &d, &c); uint32_t t = M32(m + 16) + 12 * i; if (i >= 0 && t) return RET(M32(t), d); } return O_1b337f0(esp, ecx, edx); }
/* asignar un valor: directo si ninguno de los dos es texto, lista ni objeto */
N(4018b0) { uint32_t s = M32(esp + 4); if (s == ecx) return RET(ecx, edx); uint32_t ks = M32(s + 12); if ((0x46u >> (ks & 31) | 0x46u >> (M32(ecx + 12) & 31)) & 1) return O_4018b0(esp, ecx, edx);
    uint32_t a = M32(s), b = M32(s + 4), f = M32(s + 8); M32(ecx) = a; M32(ecx + 4) = b; M32(ecx + 8) = f; M32(ecx + 12) = ks; return RET(ecx, edx); }
/* comparar dos valores: directo si los dos son numeros reales y su diferencia es finita */
N(1b43120) { uint32_t a = M32(esp + 4), b = M32(esp + 8); if (!((M32(a + 12) | M32(b + 12)) & 0xffffff)) { double d = MD_(a) - MD_(b), v = d < 0 ? -d : d; if (v <= 1.7976931348623157e308) { double e; memcpy(&e, P(esp + 12), 8); uint32_t r = e >= v ? 0 : 0.0 <= d ? 1 : -1; return RET(r, r); } }
    return O_1b43120(esp, ecx, edx); }
/* arbol de cajas de los choques: que ramas toca el segmento (x, y, dx, dy). [0] ramas, [4] nivel; rama de 24 bytes: caja, hijo en +16, dato en +20 */
uint64_t F_1c26770(uint32_t, uint32_t, uint32_t), x_dispatch(uint32_t, uint32_t, uint32_t, uint32_t);
static int arbol(uint32_t n, uint32_t r, uint32_t cu, uint32_t cb, uint32_t ctx, uint32_t esp) { int hoja = (int)M32(n + 4) <= 0; uint32_t b = n + 8;
    for (int i = 0; i < (int)M32(n); i++, b += 24) { float x0 = MF_(r), y0 = MF_(r + 4), y1 = MF_(r + 12) + y0, x1 = MF_(r + 8) + x0; int R = M32(b + 8); if (x0 >= (float)(int)(R + 1u)) continue; float L = (int)M32(b); if (L > x1) continue;
        float B1 = (int)(M32(b + 12) + 1u); if ((y0 < y1 ? y0 : y1) >= B1) continue; float T = (int)M32(b + 4); if (T > (y0 > y1 ? y0 : y1)) continue;
        if (L > x0) { float t = (L - x0) * (y1 - y0) / (x1 - x0); x0 = L; y0 += t; } float Rf = R; if (x1 > Rf) y1 += (Rf - x1) * (y1 - y0) / (x1 - x0);
        if (T > y0 && T > y1) continue; if (y0 >= B1 && y1 >= B1) continue;
        if (!hoja) { if (!arbol(M32(b + 16), r, cu, cb, ctx, esp)) return 0; continue; }
        M32(cu)++; if (cb) { M32(esp) = 0; M32(esp + 4) = M32(b + 20); M32(esp + 8) = ctx; uint64_t q = cb == 0x1c26770 ? F_1c26770(esp, 0, 0) : x_dispatch(cb, esp, 0, 0); if (!(q & 255)) return 0; } }
    return 1; }
N(1c25ff0) { return RET(arbol(M32(esp + 4), M32(esp + 8), M32(esp + 12), M32(esp + 16), M32(esp + 20), esp - 0x40), edx); }
/* pintar un sprite o un trozo de textura: en las imagenes que no se van a ver (45/30) no se prepara nada. Solo si el destino es la pantalla; los demas lienzos se conservan */
#ifdef __vita__
extern int g_omite;
#define OMITE g_omite
#else
#include <stdlib.h>
static int omite(void) { static int m = -1; if (m < 0) m = getenv("SALTA") ? atoi(getenv("SALTA")) : 0; return m && g_frame > 200 && g_frame % m == 1; } /* para comprobarlo en el PC */
#define OMITE omite()
#endif
static int no_se_ve(void) { com *t = S.rt; return OMITE && t && g_back && (t == g_back || (t->w == g_back->w && t->h == g_back->h)); }
N(1c18e20) { if (no_se_ve()) { g_re[1] = ecx; return RET(0, edx); } return O_1c18e20(esp, ecx, edx); }
N(1bcdb40) { if (no_se_ve()) { g_re[1] = ecx; return RET(1, edx); } return O_1bcdb40(esp, ecx, edx); }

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
/* otra tabla igual, con claves de 64 bits: casillas de 24 bytes, clave en +8 y hash en +16 */
N(1b9dd30) { uint32_t p = M32(esp + 4), kl = M32(p), kh = M32(p + 4); uint64_t k = (uint64_t)kh << 32 | kl; uint32_t h = ((uint32_t)(k * 0x9e3779b97f4a7c55ull >> 32) + 1u) & 0x7fffffffu, ms = M32(ecx + 8), t = M32(ecx + 16), i = ms & h; int d = 0; g_re[1] = kh;
    for (uint32_t e; (e = M32(t + 24 * i + 16)); i = (i + 1) & ms, d++) { if (e == h && M32(t + 24 * i + 8) == kl && M32(t + 24 * i + 12) == kh) return RET(i, e); uint32_t q = (M32(ecx) - (ms & e) + i) & ms; if (d > (int)q) return RET(-1, q); }
    return RET(-1, 0); }
/* en que tramo de una animacion cae un instante: (instante, donde dejarlo, donde dejar el siguiente) */
static inline float dura(uint32_t v, uint32_t k, int m, int n) { return !M8(k + 0x74) ? MF_(k + 0x70) : m + 1 < n ? MF_(M32(v + 4 * m + 4) + 0x6c) : MF_(D(0x1e1ba24)); }
N(1bdeda0) { int n = M32(ecx + 0x70), lo = 0, hi = n, m = n >> 1; float t = MF_(esp + 4); uint32_t v = M32(ecx + 0x6c), k; g_re[1] = ecx; if (!n) return RET(0, edx);
    if (m) do { k = M32(v + 4 * m); float a = MF_(k + 0x6c); if (t >= a && a + dura(v, k, m, n) > t) goto si; if (a > t) hi = m; else lo = m; m = (lo + hi) >> 1; } while (m != lo);
    k = M32(v + 4 * m); { float a = MF_(k + 0x6c); if (!(t >= a) || !(a + dura(v, k, m, n) > t)) return RET(0, m); }
si: M32(M32(esp + 8)) = k; if (m < n - 1) M32(M32(esp + 12)) = M32(v + 4 * m + 4); return RET(0, m); }
/* el otro arbol de cajas: que hay dentro de un rectangulo de enteros */
static int cajas(uint32_t n, const int *r, uint32_t cu, uint32_t cb, uint32_t ctx, uint32_t esp) { int hoja = (int)M32(n + 4) <= 0; uint32_t b = n + 8;
    for (int i = 0; i < (int)M32(n); i++, b += 24) { if (r[0] > (int)M32(b + 8) || (int)M32(b) > r[2] || r[1] > (int)M32(b + 12) || (int)M32(b + 4) > r[3]) continue;
        if (!hoja) { if (!cajas(M32(b + 16), r, cu, cb, ctx, esp)) return 0; continue; }
        M32(cu)++; if (cb) { M32(esp) = 0; M32(esp + 4) = M32(b + 20); M32(esp + 8) = ctx; if (!(x_dispatch(cb, esp, cb, 0) & 255)) return 0; } }
    return 1; }
N(1b54540) { g_re[1] = ecx; return RET(cajas(M32(esp + 4), P(M32(esp + 8)), M32(esp + 12), M32(esp + 16), M32(esp + 20), esp - 0x40), edx); }
/* textos. El juego pide la frase de los dialogos letra a letra en cada imagen y el motor la recorria entera, dos veces, por cada letra: con frases largas, 25 ms por imagen en la consola.
 * Lo que ocupa cada letra sale de su primer byte, como en el original (sin mirar si el resto esta bien) */
static inline uint32_t largo(uint8_t c) { return c < 0x80 ? 1 : (c & 0xf8) == 0xf0 ? 4 : ((c & 0x20) | 0x40) >> 5; }
/* avanza hasta n letras o hasta el final; de cuatro en cuatro mientras sean letras de un byte */
static const uint8_t *anda(const uint8_t *s, int n, int *van, uint8_t *ult) { int k = 0; while (k < n) {
        if (!((uintptr_t)s & 3)) while (n - k >= 4) { uint32_t w = *(const uint32_t *)s; if ((w | (w - 0x01010101u)) & 0x80808080u) break; s += 4; k += 4; *ult = w >> 24; }
        if (k >= n || !*s) break; *ult = *s; s += largo(*s); k++; } *van = k; return s; }
static uint32_t letra_en(const uint8_t *s) { const int8_t *q = (const int8_t *)s; uint32_t c = *s; if (c < 0x80) return c; if ((c & 0xf8) == 0xf0) return ((((c & 7) << 6) + (q[1] & 63)) << 6 | (q[2] & 63)) << 6 | (q[3] & 63);
    return c & 0x20 ? ((c & 15) << 6 | (q[1] & 63)) << 6 | (q[2] & 63) : (c & 31) << 6 | (q[1] & 63); }
N(1b5b310) { int k; uint8_t u = ecx; uint32_t s = M32(esp + 4); const uint8_t *f = anda(P(s), 0x7fffffff, &k, &u); g_re[1] = (ecx & ~255u) | u; return RET(k, s + (uint32_t)(f - (const uint8_t *)P(s))); }
N(1b5b170) { uint32_t p = M32(esp + 4), s = M32(p); uint8_t c = M8(s); if (c >= 0x80) return O_1b5b170(esp, ecx, edx); M32(p) = s + 1; g_re[1] = s + 1; return RET(c, s); }
uint64_t F_1b0fdf0(uint32_t, uint32_t, uint32_t), F_1b0fa30(uint32_t, uint32_t, uint32_t);
/* textos de una letra (o vacios): se guarda uno hecho de cada y se comparte sumando un uso, como hace el motor al copiar un texto. Asi no se pide y suelta memoria por cada letra del dialogo.
 * Objeto de texto: [0] letras, [4] usos, [8] largo. El uso de mas que se queda aqui hace que nunca se borre ni se cambie por dentro */
O(1b24120) O(1b23390) uint64_t F_401850(uint32_t, uint32_t, uint32_t);
static uint32_t letra_hecha(uint32_t tx, uint32_t esp) { static uint32_t hechas[128]; uint8_t c; if (!tx || (c = M8(tx)) >= 128 || (c && M8(tx + 1))) return 0;
    if (!hechas[c]) { uint32_t r = esp - 0x20, sp = esp - 0x40; M32(r) = 0; M32(r + 12) = 5; M32(sp + 4) = r; M32(sp + 8) = tx; O_1b24120(sp, 0, 0); hechas[c] = M32(r); if (!hechas[c]) return 0; }
    M32(hechas[c] + 4)++; return hechas[c]; }
N(1b24120) { uint32_t r = M32(esp + 4), q = letra_hecha(M32(esp + 8), esp); if (!q) return O_1b24120(esp, ecx, edx); M32(r) = q; M32(r + 12) = 1; return RET(r, edx); }
N(1b23390) { uint32_t r = M32(esp + 4), q = letra_hecha(M32(esp + 8), esp); if (!q) return O_1b23390(esp, ecx, edx); if (0x46u >> (M32(r + 12) & 31) & 1) { M32(esp - 0x3c) = r; F_401850(esp - 0x40, 0, 0); }
    M32(r) = q; M32(r + 8) = 0; M32(r + 12) = 1; return RET(q, edx); }
/* soltar un texto: si le quedan otros usos, basta con restar uno (el motor echaba ademas un cerrojo; aqui las tareas del juego nunca corren a la vez) */
N(401a30) { uint32_t u = M32(ecx + 4); if (u == 1) return O_401a30(esp, ecx, edx); M32(ecx + 4) = u - 1; g_re[1] = ecx; return RET(0, edx); }
/* string_char_at(texto, numero) */
N(1b582d0) { uint32_t res = M32(esp + 4), ar = M32(esp + 20), sp = esp - 0x40, s; M32(sp + 4) = ar; M32(sp + 8) = 0; s = (uint32_t)F_1b0fdf0(sp, ecx, edx); M32(sp + 4) = ar; M32(sp + 8) = 1; int n = (int)((uint32_t)F_1b0fa30(sp, 0, 0) - 1u), k; if (n < 0) n = 0;
    uint32_t tx = D(0x1e06f08); if (s) { uint8_t u; const uint8_t *q = anda(P(s), n, &k, &u); if (k == n && *q) { uint32_t c = letra_en(q); uint8_t *b = P(esp - 8); tx = esp - 8; /* se copia con las mismas reglas que el motor */
            if (c < 0x80) *b++ = c; else if (c < 0x800) *b++ = 0xc0 | (c >> 6 & 31), *b++ = 0x80 | (c & 63); else if (c < 0x10000) *b++ = 0xe0 | (c >> 12 & 15), *b++ = 0x80 | (c >> 6 & 63), *b++ = 0x80 | (c & 63);
            else *b++ = 0xf0 | (c >> 18 & 7), *b++ = 0x80 | (c >> 12 & 63), *b++ = 0x80 | (c >> 6 & 63), *b++ = 0x80 | (c & 63); *b = 0; } }
    M32(sp + 4) = res; M32(sp + 8) = tx; F_1b23390(sp, 0, 0); g_esp = esp + 4; return RET(0, 0); }
/* lanzar un evento de paso en todas las instancias de los objetos que lo tienen (con el medidor interno del motor encendido, la original) */
uint64_t F_1bcb890(uint32_t, uint32_t, uint32_t);
N(1c91d60) { if (M8(D(0x2160128))) return O_1c91d60(esp, ecx, edx); uint32_t ev = M32(esp + 4), sp = esp - 0x60; int64_t va = (int64_t)M64(D(0x2157fa8)); M64(D(0x2157fa8)) = va + 1; int n = M32(D(0x23a0510) + 4 * ev);
    for (int i = 0; i < n; i++) { uint32_t id = M32(M32(D(0x2399914) + 8 * ev) + 4 * i), t = M32(D(0x2161d90)), e = M32(M32(t) + 8 * (M32(t + 4) & id)); while (e && M32(e + 8) != id) e = M32(e + 4); if (!e || !(e = M32(e + 12))) continue;
        for (uint32_t q = M32(e + 0x38), in; q && (in = M32(q + 8));) { int no = M8(in + 0x80) & 3; q = M32(q); if (no || (int64_t)M64(in + 0x68) > va) continue; M32(sp) = 0; M32(sp + 4) = in; M32(sp + 8) = in; M32(sp + 12) = 3; M32(sp + 16) = ev; F_1bcb890(sp, 0, 0); } }
    return RET(0, 0); }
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

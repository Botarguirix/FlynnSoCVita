/* Prepara una lamina DXT5 para la consola: orden interno de la grafica, mapa de transparencia y compresion LZ4 por tiras de 1 MiB. Uso: lamina ANCHO ALTO < dxt5 > laz. Codigo propio.
 * Archivo: "FLZ1", ancho, alto, tiras, bytes del mapa comprimido, bytes de cada tira comprimida; luego el mapa y las tiras. Una tira tan grande como la original va sin comprimir. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { TIRA = 1 << 20, NH = 1 << 16, VUELTAS = 256 };
static uint32_t l32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint8_t *largo(uint8_t *o, int n) { while (n >= 255) *o++ = 255, n -= 255; *o++ = n; return o; }
static uint8_t *trozo(uint8_t *o, const uint8_t *lit, int nl, int dist, int m) { uint8_t *t = o++; *t = (nl < 15 ? nl : 15) << 4; if (nl >= 15) o = largo(o, nl - 15); memcpy(o, lit, nl); o += nl; if (!m) return o; *o++ = dist; *o++ = dist >> 8; m -= 4; *t |= m < 15 ? m : 15; if (m >= 15) o = largo(o, m - 15); return o; }
static int lz4(const uint8_t *s, int n, uint8_t *o) { static int cab[NH], ant[TIRA]; uint8_t *o0 = o; memset(cab, -1, sizeof cab); int i = 0, lit = 0, fin = n - 12;
#define H(p) (l32(p) * 2654435761u >> 16)
#define METE(k) do { uint32_t h_ = H(s + (k)); ant[k] = cab[h_]; cab[h_] = k; } while (0)
#define BUSCA(k, ml, md) do { ml = md = 0; int q = cab[H(s + (k))]; for (int v = 0; q >= 0 && (k) - q < 65536 && v < VUELTAS; v++, q = ant[q]) if (s[q + ml] == s[(k) + ml]) { int z = 0; while ((k) + z < n - 5 && s[q + z] == s[(k) + z]) z++; if (z > ml) ml = z, md = (k) - q; if (ml > 4096) break; } } while (0)
    while (i < fin) { int m, d; BUSCA(i, m, d); if (m < 4) { METE(i); i++; continue; } METE(i); if (m < 64 && i + 1 < fin) { int m2, d2; BUSCA(i + 1, m2, d2); if (m2 > m + 1) { i++; continue; } }
        o = trozo(o, s + lit, i - lit, d, m); for (int k = i + 1; k < i + m && k < fin; k++) METE(k); i += m; lit = i; }
    return trozo(o, s + lit, n - lit, 0, 0) - o0; }
static void mapa(const uint8_t *b, int w, int h, uint8_t *m) { for (int y = 0; y < h / 16; y++) for (int x = 0; x < w / 16; x++) { int vacio = 1, opaco = 1;
    for (int k = 0; k < 16; k++) { const uint8_t *p = b + ((y * 4 + k / 4) * (size_t)(w / 4) + x * 4 + k % 4) * 16; int a0 = p[0], a1 = p[1], v[8] = {a0, a1}; for (int i = 2; i < 8; i++) v[i] = a0 > a1 ? ((8 - i) * a0 + (i - 1) * a1) / 7 : i < 6 ? ((6 - i) * a0 + (i - 1) * a1) / 5 : i == 6 ? 0 : 255;
        uint64_t q = 0; memcpy(&q, p + 2, 6); for (int i = 0; i < 16; i++, q >>= 3) { int a = v[q & 7]; if (a) vacio = 0; if (a != 255) opaco = 0; } } *m++ = vacio ? 0 : opaco ? 2 : 1; } }
static uint32_t abre(uint32_t x) { x = (x | x << 8) & 0xff00ff; x = (x | x << 4) & 0xf0f0f0f; x = (x | x << 2) & 0x33333333; return (x | x << 1) & 0x55555555; }
int main(int c, char **v) { int W = atoi(v[1]), H_ = atoi(v[2]); uint32_t n = (uint32_t)W * H_, w = W / 4, h = H_ / 4, l = w < h ? w : h, nm = (W / 16) * (H_ / 16); uint8_t *d = malloc(n), *g = malloc(n), *m = malloc(nm + 1), *o = malloc(n + n / 200 + 65536), *p = o; if (fread(d, 1, n, stdin) != n) return 1;
    for (uint32_t y = 0; y < h; y++) for (uint32_t x = 0; x < w; x++) memcpy(g + 16 * ((size_t)(x / l + y / l) * l * l + (abre(x % l) << 1 | abre(y % l))), d + 16 * ((size_t)y * w + x), 16); mapa(d, W, H_, m);
    uint32_t nt = (n + TIRA - 1) / TIRA, cab[64] = {0x315a4c46, W, H_, nt}; if (nt > 59) return 2; cab[4] = lz4(m, nm, p); p += cab[4];
    for (uint32_t i = 0; i < nt; i++) { uint32_t t = i + 1 < nt ? TIRA : n - i * TIRA; int k = lz4(g + i * TIRA, t, p); if (k >= (int)t) memcpy(p, g + i * TIRA, k = t); cab[5 + i] = k; p += k; }
    fwrite(cab, 4, 5 + nt, stdout); fwrite(o, 1, p - o, stdout); return 0; }

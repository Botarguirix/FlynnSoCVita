/* Comprime RGBA a DXT5 pensando en dibujos de pocos colores. Uso: dxt5 ANCHO ALTO < rgba > dxt5. Codigo propio.
 * Por la salida de errores: bloques exactos (como mucho 8/255 de diferencia, lo que obliga el formato) y error medio. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int e5(int v) { return (v << 3) | (v >> 2); } static int e6(int v) { return (v << 2) | (v >> 4); }
static void des(int c, int *o) { o[0] = e5(c >> 11); o[1] = e6(c >> 5 & 63); o[2] = e5(c & 31); }
static int cla(int v, int m) { return v < 0 ? 0 : v > m ? m : v; }
static int q565(const float *c) { return cla((int)(c[0] * 31 / 255 + .5f), 31) << 11 | cla((int)(c[1] * 63 / 255 + .5f), 63) << 5 | cla((int)(c[2] * 31 / 255 + .5f), 31); }
static int prueba(int a, int b, uint8_t (*p)[4], const int *w, int n, uint32_t *ix) { int C[4][3]; des(a, C[0]); des(b, C[1]); for (int k = 0; k < 3; k++) C[2][k] = (2 * C[0][k] + C[1][k]) / 3, C[3][k] = (C[0][k] + 2 * C[1][k]) / 3; int t = 0; *ix = 0; for (int i = 0; i < n; i++) { int me = 1 << 30, m = 0; for (int j = 0; j < 4; j++) { int r = C[j][0] - p[i][0], g = C[j][1] - p[i][1], q = C[j][2] - p[i][2], e = r * r * 3 + g * g * 6 + q * q; if (e < me) me = e, m = j; } t += me * w[i]; *ix |= (uint32_t)m << 2 * i; } return t; }
static uint16_t uno5[256], uno6[256]; /* color liso: par de extremos cuyo tercio cae mas cerca */
static void ini(void) { for (int v = 0; v < 256; v++) for (int k = 0; k < 2; k++) { int M = k ? 64 : 32, me = 1 << 30; for (int a = 0; a < M; a++) for (int b = 0; b < M; b++) { int x = k ? e6(a) : e5(a), y = k ? e6(b) : e5(b), e = abs((2 * x + y) / 3 - v) * 256 + abs(a - b); if (e < me) me = e, (k ? uno6 : uno5)[v] = a << 8 | b; } } }
static uint64_t err, exa, tot;
static void bloque(uint8_t (*s)[4], uint8_t *o) {
    int a0 = 0, a1 = 255; for (int i = 0; i < 16; i++) { if (s[i][3] > a0) a0 = s[i][3]; if (s[i][3] < a1) a1 = s[i][3]; } uint64_t ai = 0; if (a0 > a1) for (int i = 0; i < 16; i++) { int me = 999, m = 0; for (int j = 0; j < 8; j++) { int v = j == 0 ? a0 : j == 1 ? a1 : ((8 - j) * a0 + (j - 1) * a1) / 7, e = abs(v - s[i][3]); if (e < me) me = e, m = j; } ai |= (uint64_t)m << 3 * i; } o[0] = a0; o[1] = a1; memcpy(o + 2, &ai, 6);
    uint8_t u[16][4]; int w[16], n = 0, de[16]; for (int i = 0; i < 16; i++) { de[i] = -1; if (!s[i][3]) continue; int j = 0; while (j < n && memcmp(u[j], s[i], 3)) j++; if (j == n) { memcpy(u[n], s[i], 4); w[n++] = 0; } w[j]++; de[i] = j; }
    int A = 0, B = 0, e = 1 << 30; uint32_t ix = 0; if (!n) e = 0;
    else if (n == 1) { int r = uno5[u[0][0]], g = uno6[u[0][1]], b = uno5[u[0][2]]; A = (r >> 8) << 11 | (g >> 8) << 5 | b >> 8; B = (r & 255) << 11 | (g & 255) << 5 | (b & 255); e = prueba(A, B, u, w, n, &ix); }
    else { for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) { float x[3] = {u[i][0], u[i][1], u[i][2]}, y[3] = {u[j][0], u[j][1], u[j][2]}; int a = q565(x), b = q565(y); uint32_t k; int q = prueba(a, b, u, w, n, &k); if (q < e) e = q, A = a, B = b, ix = k; }
        for (int v = 0; v < 3 && n > 2; v++) { /* ajuste por minimos cuadrados */ float aa = 0, ab = 0, bb = 0, X[3] = {0}, Y[3] = {0}; static const float T[4] = {1, 0, 2 / 3.f, 1 / 3.f}; for (int i = 0; i < n; i++) { float t = T[ix >> 2 * i & 3], z = 1 - t; aa += w[i] * t * t; ab += w[i] * t * z; bb += w[i] * z * z; for (int k = 0; k < 3; k++) X[k] += w[i] * t * u[i][k], Y[k] += w[i] * z * u[i][k]; } float d = aa * bb - ab * ab; if (fabsf(d) < 1e-4f) break; float x[3], y[3]; for (int k = 0; k < 3; k++) x[k] = (X[k] * bb - Y[k] * ab) / d, y[k] = (Y[k] * aa - X[k] * ab) / d; int a = q565(x), b = q565(y); uint32_t k; int q = prueba(a, b, u, w, n, &k); if (q >= e) break; e = q; A = a; B = b; ix = k; } }
    if (A < B) { int t = A; A = B; B = t; ix ^= 0x55555555; } else if (A == B) ix = 0; uint32_t f = 0; for (int i = 0; i < 16; i++) if (de[i] >= 0) f |= (ix >> 2 * de[i] & 3) << 2 * i;
    o[8] = A; o[9] = A >> 8; o[10] = B; o[11] = B >> 8; memcpy(o + 12, &f, 4); if (n) { tot++; err += e; int pe = 0; for (int i = 0; i < 16; i++) if (de[i] >= 0) pe++; if (e <= pe * 200) exa++; } }
int main(int c, char **v) { int W = atoi(v[1]), H = atoi(v[2]); uint8_t *d = malloc((size_t)W * H * 4), *o = malloc((size_t)W * H); if (fread(d, 4, (size_t)W * H, stdin) != (size_t)W * H) return 1; ini();
    for (int y = 0; y < H; y += 4) for (int x = 0; x < W; x += 4) { uint8_t s[16][4]; for (int i = 0; i < 4; i++) memcpy(s[4 * i], d + ((size_t)(y + i) * W + x) * 4, 16); bloque(s, o + (size_t)y * W + 4 * x); } fwrite(o, 1, (size_t)W * H, stdout); fprintf(stderr, "%llu %llu %.2f\n", (unsigned long long)exa, (unsigned long long)tot, tot ? sqrt(err / 160.0 / tot) : 0); return 0; }

/* Las dos funciones del mezclador de sonido que trabajan muestra a muestra, escritas a mano y rapidas. Mismo resultado que las del juego:
 * con X_VER se ejecutan las dos y se comparan los bits en cada llamada. Codigo propio. */
#include "plataforma.h"
#include <math.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif
uint64_t O_1cafa50(uint32_t, uint32_t, uint32_t), O_1caff30(uint32_t, uint32_t, uint32_t), F_1cb0720(uint32_t, uint32_t, uint32_t); uint32_t g_mz[4];
/* canal de 16 bits estereo -> decimales, cambiando el tono: (destino, cuantas, trozo, voz, aparato). Devuelve cuantas salieron */
static uint32_t tono(float *d, int n, uint32_t b, uint32_t v, uint32_t ap) {
    float x = MF(v + 0xd4) * MF(v + 0x5c); x *= (float)(int32_t)M32(b + 0x1c); x /= (float)(double)M32(ap + 12); x *= 16384.0f; uint32_t paso = (uint32_t)(int32_t)x, fr = M32(v + 0xb8);
    uint32_t dat = M32(b + 16), c = dat + 4 * M32(v + 0xb4), s = c + 4, bucle = M8(v + 0xad); if ((int32_t)s >= (int32_t)(dat + M32(b + 20))) s = c; const float k = 1 / 32768.0f;
    for (int i = 0; i < n;) {
        uint32_t tot = M32(b + 0x30), idx = (uint32_t)((int32_t)(c - dat) >> 2);
        if (paso == 16384 && !fr && idx < tot) { /* mismo ritmo que la salida: se copia de seguido hasta el final del trozo */
            uint32_t m = tot - idx, q = 0; if (m > (uint32_t)(n - i)) m = n - i; const int16_t *p = P(c);
#ifdef __ARM_NEON
            for (; q + 4 <= m; q += 4, p += 8, d += 8) { int16x8_t w = vld1q_s16(p); vst1q_f32(d, vcvtq_n_f32_s32(vmovl_s16(vget_low_s16(w)), 15)); vst1q_f32(d + 4, vcvtq_n_f32_s32(vmovl_s16(vget_high_s16(w)), 15)); }
#endif
            for (; q < m; q++, p += 2, d += 2) d[0] = p[0] * k, d[1] = p[1] * k;
            i += m - 1; c += 4 * (m - 1);
        } else if (idx + 1 < tot && s == c + 4 && paso && (uint64_t)idx * 16384 + fr + paso < (uint64_t)(tot - 1) * 16384) { /* tono cambiado, lejos del final del trozo: sin mirar limites en cada muestra */
            uint64_t m = ((uint64_t)(tot - 1) * 16384 - 1 - ((uint64_t)idx * 16384 + fr)) / paso; if (m > (uint32_t)(n - i)) m = n - i; const int16_t *p = P(c);
            for (uint32_t q = 0; q < (uint32_t)m; q++, d += 2) { float f = (float)(int32_t)fr * 6.103515625e-05f, a = 1.0f - f;
#ifdef __ARM_NEON
                float32x4_t w = vcvtq_n_f32_s32(vmovl_s16(vld1_s16(p)), 15); vst1_f32(d, vadd_f32(vmul_n_f32(vget_low_f32(w), a), vmul_n_f32(vget_high_f32(w), f)));
#else
                d[0] = p[0] * k * a + p[2] * k * f; d[1] = p[1] * k * a + p[3] * k * f;
#endif
                fr += paso; p += (fr >> 14) * 2; fr &= 0x3fff; }
            i += (int)m; c = dat + (uint32_t)((const uint8_t *)p - (const uint8_t *)P(dat)); s = c + 4; continue;
        } else { float f = (float)(int32_t)fr * 6.103515625e-05f, a = 1.0f - f; const int16_t *p = P(c), *q = P(s); d[0] = p[0] * k * a + q[0] * k * f; d[1] = p[1] * k * a + q[1] * k * f; d += 2; }
        uint32_t z = fr + paso; fr = z & 0x3fff; c += (z >> 14) * 4; uint32_t e = (uint32_t)((int32_t)(c - dat) >> 1);
        if (e >= tot * 2) { e /= 2; if (bucle) c = dat + (M32(b + 0x2c) - tot + e) * 4; else { e -= tot; b = M32(b + 8); if (!b) return i; dat = M32(b + 16); tot = M32(b + 0x30); c = dat + (M32(b + 0x2c) + e) * 4; } }
        s = c + 4; e = (uint32_t)((int32_t)(s - dat) >> 1); if (e >= tot * 2) s = bucle ? dat + (e / 2 + M32(b + 0x2c) - tot) * 4 : c;
        i++; }
    return n; }
/* el paso final del mezclador: de decimales a 16 bits. (origen, destino, cuantas, por cuanto, maximo, minimo) */
void x_a16(uint32_t s, uint32_t d, uint32_t n, uint32_t por, uint32_t mx, uint32_t mn) { const float *p = P(s); int16_t *q = P(d); float k, a, b; memcpy(&k, &por, 4); memcpy(&a, &mx, 4); memcpy(&b, &mn, 4); uint32_t i = 0;
#ifdef __ARM_NEON
    float32x4_t A = vdupq_n_f32(a), B = vdupq_n_f32(b); for (; i + 8 <= n; i += 8) { int32x4_t u = vcvtq_s32_f32(vmaxq_f32(vminq_f32(vmulq_n_f32(vld1q_f32(p + i), k), A), B)), v = vcvtq_s32_f32(vmaxq_f32(vminq_f32(vmulq_n_f32(vld1q_f32(p + i + 4), k), A), B)); vst1q_s16(q + i, vcombine_s16(vmovn_s32(u), vmovn_s32(v))); }
#endif
    for (; i < n; i++) { float v = p[i] * k; v = a < v ? a : v; v = v > b ? v : b; q[i] = (int16_t)(int32_t)v; } }
/* suma una voz a la mezcla con su volumen por canal, que cambia poco a poco durante las primeras 'ra' muestras */
static void suma(uint32_t esp) {
    int ne = M32(esp + 4), ns = M32(esp + 12), ra = M32(esp + 28), off = M32(esp + 32), n = M32(esp + 36); const float *src = P(M32(esp + 8)); float *dst = P(M32(esp + 16)), *g0 = P(M32(esp + 20)); const float *g1 = P(M32(esp + 24)); float inv = ra > 0 ? 1.0f / (float)ra : 0;
    float fijo[2] = {0, 0}; int des[2] = {n, n};
    if (ne == 2 && ns == 2 && ra > 0 && n > 0) { /* estereo a estereo con los dos volumenes cambiando: los dos canales a la vez (los cruces valen 0). Si solo cambia uno, el camino normal */
        float h[2], e[2]; int si = 1; for (int o = 0; o < 2; o++) { uint32_t q = (esp - 256) & ~15u; M32(q) = 0; M32(q + 4) = 2; M32(q + 8) = o; M32(q + 12) = o; F_1cb0720(q, 0, 0); float k = (float)g_st0; if (k != 1.0f) si = 0; M32(q) = 0; M32(q + 4) = 2; M32(q + 8) = !o; M32(q + 12) = o; F_1cb0720(q, 0, 0); if ((float)g_st0 != 0) si = 0;
            h[o] = g0[o]; e[o] = (g1[o] - h[o]) * inv; if (!(fabsf(e[o]) > 1.1920928955078125e-07f)) si = 0; }
        if (si) { int m = n < ra ? n : ra; const float *p = src; float *q = dst + off * 2;
#ifdef __ARM_NEON
            float32x2_t G = vld1_f32(h), E = vld1_f32(e); for (int i = 0; i < m; i++, p += 2, q += 2) { vst1_f32(q, vadd_f32(vmul_f32(G, vld1_f32(p)), vld1_f32(q))); G = vadd_f32(G, E); } vst1_f32(h, G);
#else
            for (int i = 0; i < m; i++, p += 2, q += 2) { q[0] = h[0] * p[0] + q[0]; q[1] = h[1] * p[1] + q[1]; h[0] += e[0]; h[1] += e[1]; }
#endif
            for (int o = 0; o < 2; o++) { if (m == ra) h[o] = g1[o]; g0[o] = h[o]; } if (m == n) return;
            for (int o = 0; o < 2; o++) if (fabsf(h[o]) > 0.0010000000474974513f) fijo[o] = h[o], des[o] = m; goto estable; } }
    for (int e = 0; e < ne; e++) for (int o = 0; o < ns; o++) { float k = ne == 1 ? 1.0f : 0;
        if (ne == 2) { uint32_t q = (esp - 256) & ~15u; M32(q) = 0; M32(q + 4) = ns; M32(q + 8) = e; M32(q + 12) = o; F_1cb0720(q, 0, 0); k = (float)g_st0; }
        float g = g0[o] * k, d = (g1[o] * k - g) * inv; int i = 0;
        if (fabsf(d) > 1.1920928955078125e-07f) { int m = n < ra ? n : ra; if (m > 0) { const float *p = src + e; float *q = dst + off * ns + o; for (; i < m; i++, p += ne, q += ns) { *q = g * *p + *q; g += d; } } if (i == ra) g = g1[o]; g0[o] = g; }
        if (fabsf(g) > 0.0010000000474974513f && i < n) {
            if (ne == 2 && ns == 2 && e == o) { fijo[o] = g; des[o] = i; continue; } /* estereo a estereo: los dos canales a la vez, abajo */
            const float *p = src + i * ne + e; float *q = dst + (off + i) * ns + o; for (; i < n; i++, p += ne, q += ns) *q = *p * g + *q; } }
estable:;
    int i = des[0] > des[1] ? des[0] : des[1]; if (fijo[0] == 0 && fijo[1] == 0) return; if (i > n) i = n; const float *p = src; float *q = dst + off * 2;
    for (int o = 0; o < 2; o++) if (fijo[o] != 0) for (int j = des[o]; j < i; j++) q[2 * j + o] = p[2 * j + o] * fijo[o] + q[2 * j + o];
    if (fijo[0] == 0 || fijo[1] == 0) { int o = fijo[0] == 0; for (; i < n; i++) q[2 * i + o] = p[2 * i + o] * fijo[o] + q[2 * i + o]; return; }
#ifdef __ARM_NEON
    float32x2_t h = vld1_f32(fijo); float32x4_t w = vcombine_f32(h, h); for (; i + 4 <= n; i += 4) { float32x4x2_t a = {{vld1q_f32(q + 2 * i), vld1q_f32(q + 2 * i + 4)}}; a.val[0] = vmlaq_f32(a.val[0], vld1q_f32(p + 2 * i), w); a.val[1] = vmlaq_f32(a.val[1], vld1q_f32(p + 2 * i + 4), w); vst1q_f32(q + 2 * i, a.val[0]); vst1q_f32(q + 2 * i + 4, a.val[1]); }
#endif
    for (; i < n; i++) { q[2 * i] = p[2 * i] * fijo[0] + q[2 * i]; q[2 * i + 1] = p[2 * i + 1] * fijo[1] + q[2 * i + 1]; } }
#ifdef X_VER
#define TOPE 65536
static float antes[TOPE], suyo[TOPE]; static void compara(const float *a, const float *b, int n, int cual) { if (!(g_mz[cual]++ % 2000)) linea("MEZCLAS comparadas %u y %u", g_mz[0], g_mz[1]); for (int i = 0; i < n; i++) if (memcmp(a + i, b + i, 4) && a[i] != b[i]) { linea("MEZCLA %d distinta en %d de %d: %.9g y %.9g", cual, i, n, a[i], b[i]); x_trap(0x3e2c1a00 + cual); } }
uint64_t F_1cafa50(uint32_t esp, uint32_t ecx, uint32_t edx) { int n = M32(esp + 8); float *d = P(M32(esp + 4)); uint32_t a = M32(esp + 12), v = M32(esp + 16), ap = M32(esp + 20); uint32_t r = (uint32_t)O_1cafa50(esp, ecx, edx); int k = (int)r < n ? r + 1 : r; if (2 * k > TOPE) x_trap(1); memcpy(suyo, d, 8 * k); uint32_t m = tono(d, n, a, v, ap); if (m != r) x_trap(0x3e2c1a10); compara(d, suyo, 2 * k, 0); if (M32(v + 0xb8) || k > 1 && d[0] != ((int16_t *)P(M32(a + 16) + 4 * M32(v + 0xb4)))[0] / 32768.0f) g_mz[2]++; g_re[1] = ecx; g_esp = esp + 4; return RET(m, edx); }
uint64_t F_1caff30(uint32_t esp, uint32_t ecx, uint32_t edx) { int ns = M32(esp + 12), n = ns * (M32(esp + 32) + M32(esp + 36)); if (n > TOPE) x_trap(2); float *d = P(M32(esp + 16)), *g = P(M32(esp + 20)), ga[8], gs[8]; uint32_t ar[10]; memcpy(ar, P(esp), 40); memcpy(antes, d, 4 * n); memcpy(ga, g, 4 * ns); O_1caff30(esp, ecx, edx); memcpy(P(esp), ar, 40); memcpy(suyo, d, 4 * n); memcpy(gs, g, 4 * ns); memcpy(d, antes, 4 * n); memcpy(g, ga, 4 * ns); suma(esp); compara(d, suyo, n, 1); compara(g, gs, ns, 1); g_re[1] = ecx; g_esp = esp + 4; return RET(0, edx); }
#else
uint64_t F_1cafa50(uint32_t esp, uint32_t ecx, uint32_t edx) { uint32_t r = tono(P(M32(esp + 4)), M32(esp + 8), M32(esp + 12), M32(esp + 16), M32(esp + 20)); g_re[1] = ecx; g_esp = esp + 4; return RET(r, edx); }
uint64_t F_1caff30(uint32_t esp, uint32_t ecx, uint32_t edx) { suma(esp); g_re[1] = ecx; g_esp = esp + 4; return RET(0, edx); }
#endif

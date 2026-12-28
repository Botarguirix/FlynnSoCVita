/* Las dos funciones del mezclador de sonido que trabajan muestra a muestra, escritas a mano y rapidas. Mismo resultado que las del juego:
 * con X_VER mezcla tambien el juego y se comparan las muestras finales. Codigo propio. */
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
static void a16(const float *p, int16_t *q, uint32_t n, uint32_t por, uint32_t mx, uint32_t mn) { float k, a, b; memcpy(&k, &por, 4); memcpy(&a, &mx, 4); memcpy(&b, &mn, 4); uint32_t i = 0;
#ifdef __ARM_NEON
    float32x4_t A = vdupq_n_f32(a), B = vdupq_n_f32(b); for (; i + 8 <= n; i += 8) { int32x4_t u = vcvtq_s32_f32(vmaxq_f32(vminq_f32(vmulq_n_f32(vld1q_f32(p + i), k), A), B)), v = vcvtq_s32_f32(vmaxq_f32(vminq_f32(vmulq_n_f32(vld1q_f32(p + i + 4), k), A), B)); vst1q_s16(q + i, vcombine_s16(vmovn_s32(u), vmovn_s32(v))); }
#endif
    for (; i < n; i++) { float v = p[i] * k; v = a < v ? a : v; v = v > b ? v : b; q[i] = (int16_t)(int32_t)v; } }
/* suma una voz a la mezcla con su volumen por canal, que cambia poco a poco durante las primeras 'ra' muestras */
typedef struct { int ne, ns, ra, off, n; float K[2][2], g0[8], g1[8]; } voz;
static void suma(voz *v, const float *src, float *dst) {
    int ne = v->ne, ns = v->ns, ra = v->ra, off = v->off, n = v->n; float *g0 = v->g0, inv = ra > 0 ? 1.0f / (float)ra : 0; const float *g1 = v->g1;
    float fijo[2] = {0, 0}; int des[2] = {n, n};
    if (ne == 2 && ns == 2 && ra > 0 && n > 0) { /* estereo a estereo con los dos volumenes cambiando: los dos canales a la vez (los cruces valen 0). Si solo cambia uno, el camino normal */
        float h[2], e[2]; int si = 1; for (int o = 0; o < 2; o++) { if (v->K[o][o] != 1.0f || v->K[!o][o] != 0) si = 0;
            h[o] = g0[o]; e[o] = (g1[o] - h[o]) * inv; if (!(fabsf(e[o]) > 1.1920928955078125e-07f)) si = 0; }
        if (si) { int m = n < ra ? n : ra; const float *p = src; float *q = dst + off * 2;
#ifdef __ARM_NEON
            float32x2_t G = vld1_f32(h), E = vld1_f32(e); for (int i = 0; i < m; i++, p += 2, q += 2) { vst1_f32(q, vadd_f32(vmul_f32(G, vld1_f32(p)), vld1_f32(q))); G = vadd_f32(G, E); } vst1_f32(h, G);
#else
            for (int i = 0; i < m; i++, p += 2, q += 2) { q[0] = h[0] * p[0] + q[0]; q[1] = h[1] * p[1] + q[1]; h[0] += e[0]; h[1] += e[1]; }
#endif
            for (int o = 0; o < 2; o++) { if (m == ra) h[o] = g1[o]; g0[o] = h[o]; } if (m == n) return;
            for (int o = 0; o < 2; o++) if (fabsf(h[o]) > 0.0010000000474974513f) fijo[o] = h[o], des[o] = m; goto estable; } }
    for (int e = 0; e < ne; e++) for (int o = 0; o < ns; o++) { float k = ne == 1 ? 1.0f : v->K[e][o];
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
/* datos de una voz tal como los pasa el juego. El juego lleva siempre dos altavoces */
static void lee_voz(voz *v, uint32_t esp) { v->ne = M32(esp + 4); v->ns = M32(esp + 12); v->ra = M32(esp + 28); v->off = M32(esp + 32); v->n = M32(esp + 36); if (v->ns != 2 || v->ne < 1 || v->ne > 2) x_trap(0x3e2c1a20); memcpy(v->g0, P(M32(esp + 20)), 8); memcpy(v->g1, P(M32(esp + 24)), 8);
    static float K[2][2]; static int ya; if (!ya) { ya = 1; for (int e = 0; e < 2; e++) for (int o = 0; o < 2; o++) { uint32_t q = (esp - 256) & ~15u; M32(q) = 0; M32(q + 4) = 2; M32(q + 8) = e; M32(q + 12) = o; F_1cb0720(q, 0, 0); K[e][o] = (float)g_st0; } } memcpy(v->K, K, sizeof K); }
/* --- Mezcla en otro nucleo ---
 * El nucleo del juego solo apunta que voces suenan, con una copia de las muestras que hacen falta; las cuentas las hace otra tarea, que no toca la memoria del juego.
 * En el PC se hace en el acto, por el mismo camino. */
#define ANI (512u << 10)
#define NMAX 4096
enum { INI = 1, VOZ, FINM, CRUDO, SALTO };
typedef struct { uint32_t tam, tipo, n, seg, ap, d, k[3], nada[7]; voz v; } ord; /* detras, los tramos o las muestras */
typedef struct { uint32_t tipo, n, fr, paso; } tramo; /* 0 seguido, 1 entre muestras, 2 entre muestras a saltos (parejas) */
static uint8_t ani[ANI] __attribute__((aligned(64))); static uint32_t cab, col, pub; static float mezclado[NMAX * 2] __attribute__((aligned(64))), una[NMAX * 2] __attribute__((aligned(64))); static int16_t sal[NMAX * 2]; static ord *pen; static int firmas; /* con pruebamezcla: firma de todo lo que suena, cada 50 mezclas */ uint32_t g_mez2_us, g_mez_llena; int g_mez_modo;
extern void (*g_sonido)(uint32_t, const void *, uint32_t);
#define LEE(v) __atomic_load_n(&v, __ATOMIC_ACQUIRE)
#define PON(v, x) __atomic_store_n(&v, x, __ATOMIC_RELEASE)
static void rinde(const uint8_t *z, uint32_t seg, float *d) { const float k = 1 / 32768.0f; for (; seg--;) { const tramo *t = (const tramo *)z; const int16_t *p = (const int16_t *)(t + 1); uint32_t m = t->n, q = 0, fr = t->fr, paso = t->paso, nb;
        if (!t->tipo) { nb = 4 * m;
#ifdef __ARM_NEON
            for (; q + 4 <= m; q += 4, p += 8, d += 8) { int16x8_t w = vld1q_s16(p); vst1q_f32(d, vcvtq_n_f32_s32(vmovl_s16(vget_low_s16(w)), 15)); vst1q_f32(d + 4, vcvtq_n_f32_s32(vmovl_s16(vget_high_s16(w)), 15)); }
#endif
            for (; q < m; q++, p += 2, d += 2) d[0] = p[0] * k, d[1] = p[1] * k;
        } else { int sa = t->tipo == 2; nb = sa ? 8 * m : 4 * ((uint32_t)((fr + (uint64_t)(m - 1) * paso) >> 14) + 2);
            for (; q < m; q++, d += 2) { float f = (float)(int32_t)fr * 6.103515625e-05f, a = 1.0f - f;
#ifdef __ARM_NEON
                float32x4_t w = vcvtq_n_f32_s32(vmovl_s16(vld1_s16(p)), 15); vst1_f32(d, vadd_f32(vmul_n_f32(vget_low_f32(w), a), vmul_n_f32(vget_high_f32(w), f)));
#else
                d[0] = p[0] * k * a + p[2] * k * f; d[1] = p[1] * k * a + p[3] * k * f;
#endif
                fr += paso; p += sa ? 4 : (fr >> 14) * 2; fr &= 0x3fff; } }
        z += sizeof(tramo) + (nb + 7 & ~7u); } }
static void haz(ord *o) { switch (o->tipo) {
    case INI: memset(mezclado, 0, 8 * o->n); break;
    case VOZ: { const float *s = (const float *)(o + 1); if (o->seg) rinde((const uint8_t *)(o + 1), o->seg, una), s = una; suma(&o->v, s, mezclado + o->d); break; }
    case FINM: a16(mezclado, sal, 2 * o->n, o->k[0], o->k[1], o->k[2]); if (firmas) { static uint64_t f = 1469598103934665603ull; static uint32_t c; for (uint32_t i = 0; i < 2 * o->n; i++) f = (f ^ (uint16_t)sal[i]) * 1099511628211ull; if (++c % 50 == 0) linea("SONIDO %u firma %08x%08x", c, (uint32_t)(f >> 32), (uint32_t)f); } if (g_sonido) g_sonido(o->ap, sal, o->n); break;
    case CRUDO: if (g_sonido) g_sonido(o->ap, o + 1, o->n); break; } }
static void consume(void) { while (LEE(pub) != col) { ord *o = (ord *)(ani + col % ANI); uint32_t t = o->tam; haz(o); PON(col, col + t); } }
#ifdef __vita__
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
static SceUID hay = -1, tar = -1;
static int mezclador(SceSize n, void *a) { for (;;) { sceKernelWaitSema(hay, 1, 0); uint64_t t0 = sceKernelGetProcessTimeWide(); consume(); g_mez2_us += sceKernelGetProcessTimeWide() - t0; } return 0; }
void nota(const char *f, ...);
static int listo(void) { static int ya; if (!ya) { ya = 1; hay = sceKernelCreateSema("mezcla_hay", 0, 0, 0x7fffffff, 0); tar = sceKernelCreateThread("mezclador", mezclador, 0x10000100 - 8, 32768, 0, SCE_KERNEL_CPU_MASK_USER_1, 0); int e = tar < 0 ? tar : sceKernelStartThread(tar, 0, 0); if (e < 0) tar = -1; nota("mezcla de sonido %s (%x)", e < 0 ? "en el nucleo del juego" : "en el nucleo 1", e); } return tar >= 0; }
static void publica(void) { PON(pub, cab); sceKernelSignalSema(hay, 1); }
static void hueco(uint32_t t) { while (cab + t - LEE(col) > ANI) { g_mez_llena++; publica(); sceKernelDelayThread(200); } }
#else
static int listo(void) { return 1; }
static void publica(void) { PON(pub, cab); consume(); }
static void hueco(uint32_t t) { if (cab + t - col > ANI) g_mez_llena++, publica(); }
#endif
/* con el archivo pruebamezcla: 2000 mezclas al azar por el camino de la consola o del PC; la firma tiene que ser la misma en los dos */
static uint32_t azar_; static uint32_t azar(uint32_t n) { azar_ = azar_ * 1664525u + 1013904223u; return (azar_ >> 8) % n; }
static void prueba(void) { static uint8_t z[NMAX * 12]; uint64_t f = 1469598103934665603ull; azar_ = 7; uint32_t con = 0; float mx = 32767.0f, mn = -32768.0f, por = 32767.0f; uint32_t k[3]; memcpy(k, &por, 4); memcpy(k + 1, &mx, 4); memcpy(k + 2, &mn, 4);
    for (int c = 0; c < 2000; c++) { int n = 1 + azar(1600); memset(mezclado, 0, 8 * n); for (int w = 0; w < 4; w++) { uint8_t *y = z; int i = 0, seg = 0; while (i < n) { tramo *t = (tramo *)y; uint32_t m = 1 + azar(n - i); t->tipo = azar(3); t->n = m; t->paso = t->tipo ? 1 + azar(32768) : 16384; t->fr = t->tipo ? azar(16384) : 0; uint32_t nb = !t->tipo ? 4 * m : t->tipo == 2 ? 8 * m : 4 * ((uint32_t)((t->fr + (uint64_t)(m - 1) * t->paso) >> 14) + 2); if ((y - z) + nb + 64 > sizeof z) { nb = 4, t->tipo = 0, t->n = m = 1; } int16_t *q = (int16_t *)(t + 1); for (uint32_t j = 0; j < nb / 2; j++) q[j] = (int16_t)(azar(65536) - 32768); y += sizeof(tramo) + (nb + 7 & ~7u); i += m; seg++; if (y - z + 64 > (int)sizeof z) break; }
            memset(una, 0, 8 * n); rinde(z, seg, una); voz v = {2, 2, azar(3) ? (int)azar(1800) : 0, 0, n, {{1, 0}, {0, 1}}}; v.off = 0; for (int o = 0; o < 2; o++) v.g0[o] = azar(3) ? azar(1000) / 1000.f : 0, v.g1[o] = azar(3) ? azar(1000) / 1000.f : v.g0[o]; suma(&v, una, mezclado); }
        a16(mezclado, sal, 2 * n, k[0], k[1], k[2]); for (int i = 0; i < 2 * n; i++) f = (f ^ (uint16_t)sal[i]) * 1099511628211ull; con += 2 * n; }
    linea("PRUEBA de mezcla: %u muestras, firma %08x%08x", con, (uint32_t)(f >> 32), (uint32_t)f); }
/* sitio seguido para una orden de hasta t bytes; no cuenta hasta que se llama a pon() */
static ord *sitio(uint32_t t, int tipo) { t = (t + 63) & ~63u; uint32_t p = cab % ANI, s = p + t > ANI ? ANI - p : 0; hueco(s + t); if (s) { ord *o = (ord *)(ani + p); o->tam = s; o->tipo = SALTO; cab += s; } ord *o = (ord *)(ani + cab % ANI); o->tipo = tipo; o->seg = 0; return o; }
static void pon(ord *o, uint32_t t) { o->tam = (t + 63) & ~63u; cab += o->tam; }
/* lo mismo que tono(), pero sin hacer las cuentas: copia las muestras que se van a usar y apunta los tramos. Devuelve cuantas saldran */
static uint32_t apunta(ord *o, int n, uint32_t b, uint32_t v, uint32_t ap) {
    float x = MF(v + 0xd4) * MF(v + 0x5c); x *= (float)(int32_t)M32(b + 0x1c); x /= (float)(double)M32(ap + 12); x *= 16384.0f; uint32_t paso = (uint32_t)(int32_t)x, fr = M32(v + 0xb8);
    uint32_t dat = M32(b + 16), c = dat + 4 * M32(v + 0xb4), s = c + 4, bucle = M8(v + 0xad); if ((int32_t)s >= (int32_t)(dat + M32(b + 20))) s = c; uint8_t *z = (uint8_t *)(o + 1);
    int i = 0; while (i < n) {
        uint32_t tot = M32(b + 0x30), idx = (uint32_t)((int32_t)(c - dat) >> 2); tramo *t = (tramo *)z; int16_t *q = (int16_t *)(t + 1); t->fr = fr; t->paso = paso; o->seg++;
        if (paso == 16384 && !fr && idx < tot) { uint32_t m = tot - idx; if (m > (uint32_t)(n - i)) m = n - i; t->tipo = 0; t->n = m; memcpy(q, P(c), 4 * m); z = (uint8_t *)q + (4 * m + 7 & ~7u); i += m - 1; c += 4 * (m - 1);
        } else if (idx + 1 < tot && s == c + 4 && paso && (uint64_t)idx * 16384 + fr + paso < (uint64_t)(tot - 1) * 16384) {
            uint64_t m = ((uint64_t)(tot - 1) * 16384 - 1 - ((uint64_t)idx * 16384 + fr)) / paso; if (m > (uint32_t)(n - i)) m = n - i; t->n = m;
            if (paso <= 32768) { uint32_t nb = 4 * ((uint32_t)((fr + (m - 1) * paso) >> 14) + 2); t->tipo = 1; memcpy(q, P(c), nb); z = (uint8_t *)q + (nb + 7 & ~7u); }
            else { t->tipo = 2; for (uint32_t j = 0; j < (uint32_t)m; j++, q += 4) memcpy(q, P(c + 4 * (uint32_t)((fr + (uint64_t)j * paso) >> 14)), 8); z = (uint8_t *)q; }
            uint64_t w = fr + m * paso; c += 4 * (uint32_t)(w >> 14); fr = w & 0x3fff; i += (int)m; s = c + 4; continue;
        } else { t->tipo = 2; t->n = 1; memcpy(q, P(c), 4); memcpy(q + 2, P(s), 4); z = (uint8_t *)(q + 4); }
        uint32_t w = fr + paso; fr = w & 0x3fff; c += (w >> 14) * 4; uint32_t e = (uint32_t)((int32_t)(c - dat) >> 1);
        if (e >= tot * 2) { e /= 2; if (bucle) c = dat + (M32(b + 0x2c) - tot + e) * 4; else { e -= tot; b = M32(b + 8); if (!b) break; dat = M32(b + 16); tot = M32(b + 0x30); c = dat + (M32(b + 0x2c) + e) * 4; } }
        s = c + 4; e = (uint32_t)((int32_t)(s - dat) >> 1); if (e >= tot * 2) s = bucle ? dat + (e / 2 + M32(b + 0x2c) - tot) * 4 : c;
        i++; }
    o->n = z - (uint8_t *)o; return i < n ? i : n; }
static uint32_t m_ap, m_d, m_n; static int m_fin; int g_mez_modo_visto(void) { return m_ap != 0; } /* hay mezcla en otro nucleo: ahi va incluida la entrega al altavoz */
/* empieza y acaba una mezcla: (aparato, destino, cuantas). Solo a 16 bits y dos altavoces, que es lo que usa el juego */
void mezcla_ini(uint32_t ap, uint32_t d, uint32_t n) { static int no = -1; if (no < 0) { char r[300]; snprintf(r, 300, "%s/mezclaaqui", g_dir_juego); FILE *f = fopen(r, "rb"); no = !!f; if (f) fclose(f); snprintf(r, 300, "%s/pruebamezcla", g_dir_juego); if ((f = fopen(r, "rb"))) { fclose(f); prueba(); firmas = 1; } } g_mez_modo = !no && d && n && n <= NMAX && M32(ap + 8) == 0x1103 && listo(); if (!g_mez_modo) return; m_ap = ap; m_d = d; m_n = n; m_fin = 0; pen = 0; ord *o = sitio(sizeof *o, INI); o->n = n; pon(o, sizeof *o); }
/* devuelve 1 si el sonido ya va camino del altavoz */
int mezcla_fin(void) { if (!g_mez_modo) return 0; if (!m_fin) { uint32_t t = sizeof(ord) + 4 * m_n; ord *o = sitio(t, CRUDO); o->ap = m_ap; o->n = m_n; memcpy(o + 1, P(m_d), 4 * m_n); pon(o, t); } publica(); g_mez_modo = 0; return 1; }
static uint32_t voz_tono(uint32_t esp) { int n = M32(esp + 8); if (n < 0 || n > NMAX) x_trap(0x3e2c1a21); pen = sitio(sizeof(ord) + 40 * n + 256, VOZ); return apunta(pen, n, M32(esp + 12), M32(esp + 16), M32(esp + 20)); }
static void voz_suma(uint32_t esp) { voz v; lee_voz(&v, esp); if (v.n < 0 || v.n > NMAX) x_trap(0x3e2c1a22); uint32_t t = pen ? pen->n : sizeof(ord) + 4 * v.ne * v.n; ord *o = pen; if (!o) { o = sitio(t, VOZ); memcpy(o + 1, P(M32(esp + 8)), 4 * v.ne * v.n); } pen = 0; if (o->seg && v.ne != 2) x_trap(0x3e2c1a23);
    o->v = v; o->d = (M32(esp + 16) - M32(D(0x23a3ae8))) / 4; if (o->d + 2 * (v.off + v.n) > 2 * NMAX) x_trap(0x3e2c1a24); pon(o, t); }
#ifndef X_VER
void x_a16(uint32_t s, uint32_t d, uint32_t n, uint32_t por, uint32_t mx, uint32_t mn) { if (!g_mez_modo) { a16(P(s), P(d), n, por, mx, mn); return; } ord *o = sitio(sizeof *o, FINM); o->ap = m_ap; o->n = n / 2; o->k[0] = por; o->k[1] = mx; o->k[2] = mn; pon(o, sizeof *o); m_fin = 1;
#ifndef __vita__
    publica(); memcpy(P(d), sal, 2 * n);
#endif
}
#endif
#ifdef X_VER
/* el juego mezcla con lo suyo y ademas se apunta para la mezcla propia; al final se comparan los 16 bits */
uint64_t F_1cafa50(uint32_t esp, uint32_t ecx, uint32_t edx) { uint32_t m = g_mez_modo ? voz_tono(esp) : 0, r = (uint32_t)O_1cafa50(esp, ecx, edx); if (g_mez_modo) { if (m != r) { linea("MEZCLA cuenta %u y %u", m, r); x_trap(0x3e2c1a10); } g_mz[1]++; if (pen->seg > 1) g_mz[2]++; tramo *t = (tramo *)(pen + 1); if (t->paso != 16384) g_mz[3]++; } return RET(r, edx); }
uint64_t F_1caff30(uint32_t esp, uint32_t ecx, uint32_t edx) { if (g_mez_modo) voz_suma(esp); return O_1caff30(esp, ecx, edx); }
void x_a16(uint32_t s, uint32_t d, uint32_t n, uint32_t por, uint32_t mx, uint32_t mn) { static int16_t mio[NMAX * 2]; float k, a, b; memcpy(&k, &por, 4); memcpy(&a, &mx, 4); memcpy(&b, &mn, 4); const float *p = P(s); int16_t *q = P(d); for (uint32_t i = 0; i < n; i++) { float v = p[i] * k; v = a < v ? a : v; v = v > b ? v : b; q[i] = (int16_t)(int32_t)v; } if (!g_mez_modo) return;
    ord *o = sitio(sizeof *o, FINM); o->ap = m_ap; o->n = n / 2; o->k[0] = por; o->k[1] = mx; o->k[2] = mn; pon(o, sizeof *o); m_fin = 1; publica(); static uint32_t mal, con, tope_, nan_; static uint64_t suma_ = 1469598103934665603ull; for (uint32_t i = 0; i < n; i++) { con += q[i] != 0; tope_ += q[i] >= 32767 || q[i] <= -32767; suma_ = suma_ * 1099511628211ull ^ (uint16_t)q[i]; if (!(p[i] == p[i])) nan_++; if (q[i] != sal[i]) { if (mal++ < 5) linea("MEZCLA distinta en %u: %d y %d", i, q[i], sal[i]); } }
    if (!(g_mz[0]++ % 200)) linea("MEZCLAS %u: voces %u (varios tramos %u, otro tono %u), muestras con sonido %u, distintas %u, anillo lleno %u, al tope %u, invalidas %u, firma %llx, valores %d %d %d %d", g_mz[0], g_mz[1], g_mz[2], g_mz[3], con, mal, g_mez_llena, tope_, nan_, (unsigned long long)suma_, q[0], q[1], q[n / 2], q[n - 1]); }
#else
uint64_t F_1cafa50(uint32_t esp, uint32_t ecx, uint32_t edx) { uint32_t r = g_mez_modo ? voz_tono(esp) : tono(P(M32(esp + 4)), M32(esp + 8), M32(esp + 12), M32(esp + 16), M32(esp + 20)); g_re[1] = ecx; g_esp = esp + 4; return RET(r, edx); }
uint64_t F_1caff30(uint32_t esp, uint32_t ecx, uint32_t edx) { if (g_mez_modo) voz_suma(esp); else { voz v; lee_voz(&v, esp); suma(&v, P(M32(esp + 8)), P(M32(esp + 16))); memcpy(P(M32(esp + 20)), v.g0, 8); } g_re[1] = ecx; g_esp = esp + 4; return RET(0, edx); }
#endif

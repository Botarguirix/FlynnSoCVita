/* Descompresor LZ4 (formato publico), propio. Devuelve los bytes escritos o -1. Puede escribir hasta 32 bytes de mas: el destino lleva margen. */
#include <arm_neon.h>
static int deslz(const uint8_t *s, uint32_t n, uint8_t *d, uint32_t tope) { const uint8_t *e = s + n; uint8_t *o = d, *f = d + tope;
    while (s < e) { uint32_t t = *s++, l = t >> 4, m = t & 15; if (l == 15) { uint32_t b; do { if (s >= e) return -1; b = *s++; l += b; } while (b == 255); } if (l > (uint32_t)(e - s) || l > (uint32_t)(f - o)) return -1;
        if (l <= 16 && e - s >= 16) vst1q_u8(o, vld1q_u8(s)); else memcpy(o, s, l); o += l; s += l; if (s >= e) break;
        if (e - s < 2) return -1; uint32_t q = s[0] | s[1] << 8; s += 2; if (m == 15) { uint32_t b; do { if (s >= e) return -1; b = *s++; m += b; } while (b == 255); } m += 4; if (!q || q > (uint32_t)(o - d) || m > (uint32_t)(f - o)) return -1;
        const uint8_t *r = o - q; uint8_t *h = o + m; if (q == 1) memset(o, *r, m); else if (q >= 16) { do { vst1q_u8(o, vld1q_u8(r)); o += 16; r += 16; } while (o < h); } else while (o < h) *o++ = *r++; o = h; }
    return o - d; }

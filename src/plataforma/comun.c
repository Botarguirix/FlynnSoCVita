/* Lo que comparten el banco del PC y la consola: huella de lo dibujado y botones grabados. Codigo propio. */
#include "d3d.h"
/* huella de lo que se manda dibujar: vertices, textura, sombreador, constantes, mezcla y destino. Sirve para comparar dos ejecuciones */
uint64_t g_huella; static void hu(const void *p, uint32_t n) { const uint8_t *b = p; uint64_t h = g_huella; for (; n >= 8; n -= 8, b += 8) { uint64_t v; memcpy(&v, b, 8); h = (h ^ v) * 0x9E3779B97F4A7C15ull; h ^= h >> 29; } while (n--) h = (h ^ *b++) * 0x100000001b3ull; g_huella = h; }
/* diagnostico: con VERHUELLA=frame (PC) o el archivo "verhuella" (consola) se escribe todo lo que entra en la huella de ese frame */
int g_verhuella = -1; static void vuelca_w(uint32_t d, const char *que, const uint32_t *q, uint32_t nw) { for (uint32_t i = 0; i < nw; i += 8) { char t[220]; int l = sprintf(t, "HU %u %s %u:", d, que, i); for (uint32_t j = i; j < i + 8 && j < nw; j++) l += sprintf(t + l, " %x", q[j]); linea("%s", t); } }
void huella(uint32_t n, uint32_t first) {
    uint32_t v[8] = {n, S.topo, S.vstride, S.rt ? S.rt->id : 0, S.tex[0] ? S.tex[0]->id : 0, S.ps ? S.ps->hash : 0, S.vs ? S.vs->hash : 0}; hu(v, 32); hu(S.vb->d + S.voff + first * S.vstride, n * S.vstride);
    if (S.vcb[0]) hu(S.vcb[0]->d, S.vcb[0]->n); if (S.blend) { uint32_t q[8]; memcpy(q, S.blend->desc + 2, 32); q[7] &= 255; /* el resto es relleno sin valor */ hu(q, 32); }
    if (S.pcb[0]) for (uint32_t i = 0; i < S.pcb[0]->n; i += 4) { /* sin los huecos de relleno, que traen restos de memoria */ uint32_t w = M32(S.pcb[0]->d + i); float f = __builtin_fabsf(F32(w)); if (w < 65536 || (f > 1e-7f && f < 1e7f)) hu(&w, 4); } hu(S.vp, 24);
    static int hd = -2; if (hd == -2) hd = getenv("VERHUELLA") ? atoi(getenv("VERHUELLA")) : g_verhuella; if (g_frame == hd) { static int d; uint32_t i = d++; vuelca_w(i, "D", v, 7); vuelca_w(i, "V", (void *)(S.vb->d + S.voff + first * S.vstride), n * S.vstride / 4); if (S.vcb[0]) vuelca_w(i, "C", (void *)S.vcb[0]->d, S.vcb[0]->n / 4 < 80 ? S.vcb[0]->n / 4 : 80); if (S.pcb[0]) vuelca_w(i, "P", (void *)S.pcb[0]->d, S.pcb[0]->n / 4);
#ifdef __vita__
        { void vuelca(void); vuelca(); }
#endif
    } }
/* p = "frame:boton[:duracion[:hasta]],..." ; con hasta, repite cada 40 */
void pulsa(const char *p) { static const struct { const char *n; int b; } B[] = {{"UP", 1}, {"DOWN", 2}, {"LEFT", 4}, {"RIGHT", 8}, {"START", 16}, {"BACK", 32}, {"LB", 256}, {"RB", 512}, {"A", 4096}, {"B", 8192}, {"X", 16384}, {"Y", 32768}}; while (p && *p) { int f, d = 6, z = 0; char b[8]; if (sscanf(p, "%d:%7[A-Z]:%d:%d", &f, b, &d, &z) < 2) break; if (z && g_frame >= f && g_frame < z) f += (g_frame - f) / 40 * 40; if (g_frame >= f && g_frame < f + d) { for (int i = 0; i < 12; i++) if (!strcmp(b, B[i].n)) g_mando.botones |= B[i].b; if (!strcmp(b, "RT")) g_mando.rt = 255; if (!strcmp(b, "LT")) g_mando.lt = 255; } p = strchr(p, ','); if (p) p++; } }

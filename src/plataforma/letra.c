/* Cambio de letra: cada letra del juego se sustituye por otra con las mismas medidas maximas (tools/letras.py). Codigo propio.
 * La imagen nueva ocupa el sitio de la pagina de letras japonesas, que con los demas idiomas no se usa. */
#include <math.h>
#include "d3d.h"
#include "gml.h"
#include "mods.h"
#define TABLA M32(D(0x2165f4c)) /* letras del motor. En cada una: +8 sitio en la pagina, +14 signos, +80 cuantos, +84 y +88 escala */
int g_letra, g_letra_an, g_letra_al, g_nletras; char g_letras[24][32]; static uint32_t orig[32]; static uint32_t *copia[32];
void gpu_letra(void); /* la imagen ha cambiado */
void letras_ini(void) { char r[300], t[64]; snprintf(r, 300, "%s/letras/lista.txt", g_dir_juego); FILE *f = fopen(r, "r"); strcpy(g_letras[0], "Original"); g_nletras = 1; if (!f) return; while (g_nletras < 24 && fgets(t, 64, f)) { t[strcspn(t, "\r\n")] = 0; if (*t) snprintf(g_letras[g_nletras++], 32, "%s", t); } fclose(f); }
void letra_pon(int k) { if (k < 0 || k >= g_nletras) k = 0; if (k == g_letra) return; for (int i = 0; i < 32; i++) if (orig[i]) { M32(TABLA + 4 * i) = orig[i]; orig[i] = 0; } g_letra = 0;
    if (k) { char r[300]; snprintf(r, 300, "%s/letras/%d.dat", g_dir_juego, k); FILE *f = fopen(r, "rb"); static uint8_t *b; if (!f) { linea("FALTA %s", r); return; } fseek(f, 0, 2); long n = ftell(f); rewind(f); free(b); b = malloc(n + 16); n = fread(b, 1, n, f); fclose(f); if (n < 12 || memcmp(b, "LETR", 4)) return;
        uint16_t *h = (void *)b; g_letra_an = h[2]; g_letra_al = h[3]; int nl = h[4]; uint8_t *p = b + 12; uint32_t sitio = M32(M32(TABLA) + 8);
        for (int l = 0; l < nl; l++) { uint16_t id = *(uint16_t *)p, ns = ((uint16_t *)p)[1]; uint32_t o = M32(TABLA + 4 * id); free(copia[id]); uint32_t *c = copia[id] = malloc(0xa0 + 4 * ns + 16 * ns); memcpy(c, P(o), 0xa0); uint8_t *g = (uint8_t *)c + 0xa0 + 4 * ns; c[2] = sitio; c[5] = U(c + 40); c[0x80 / 4] = ns; memcpy(c + 0x84 / 4, p + 4, 8); p += 12;
            c[0x78 / 4] = (uint32_t)(int)lrintf((int)M32(o + 0x78) / *(float *)(c + 0x88 / 4)); for (int i = 0; i < ns; i++, p += 16) { memcpy(g + 16 * i, p, 16); c[40 + i] = U(g + 16 * i); } orig[id] = o; M32(TABLA + 4 * id) = U(c); } g_letra = k; }
    gpu_letra(); linea("letra: %s", g_letras[k]); }

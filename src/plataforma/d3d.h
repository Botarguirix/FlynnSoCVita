/* Lo que el sustituto de Direct3D entrega a quien dibuja (raster.c en el PC, vitaGL en la consola). Codigo propio. */
#pragma once
#include "plataforma.h"
enum { T_DEV = 1, T_CTX, T_FACT, T_ADAP, T_OUT, T_SWAP, T_TEX, T_BUF, T_VIEW, T_LAYOUT, T_SHADER, T_BLEND, T_DEPTH, T_RASTER, T_SAMP, T_QUERY, T_DXGI, T_DINPUT };
typedef struct com { uint32_t vt; int ref, tipo; uint32_t id;
    /* textura */ int w, h, bpp, fmt; uint8_t *px; uint32_t uso; void *gpu; int sucia;
    /* bufer */ uint32_t n; uint8_t *d;
    /* vista */ struct com *res;
    /* disposicion */ int ne; struct { char sem[12]; int idx, fmt, off; } e[8];
    /* sombreador, estado */ uint32_t hash; int ps, mvp; /* posicion en bytes de la matriz mundo*vista*proyeccion */ uint8_t *cod; uint32_t ncod; uint32_t desc[70]; int gir; /* la matriz esta girada (sombreadores propios del juego) */ int pag, letra; /* letra: la de letras japonesas (PC). pagina convertida, desde 1 */ } com;
typedef struct { com *vb, *ib, *layout, *vs, *ps, *blend, *raster, *depth, *samp[4], *rt, *tex[4], *vcb[8], *pcb[8]; uint32_t vstride, voff, ifmt, ioff; int topo; float vp[6]; int sc[4]; float bf[4]; } estado;
extern estado S;
void pinta(uint32_t n, uint32_t first, int indexado, int base);
void limpia(com *t, const float *c);
void gpu_espera(void); /* que no quede nada por pintar: antes de tocar una textura */ void gpu_libera(com *c); int gpu_copia(com *d, int dx, int dy, com *s, int x, int y, int w, int h); /* 1 si la ha hecho la GPU */
void huella(uint32_t n, uint32_t first); extern uint64_t g_huella; void pulsa(const char *p); extern com *g_back; extern uint32_t g_ficha[4], g_ndib;
int rdef(const uint8_t *b, const char *var);
/* matriz de posicion del sombreador de vertices actual, siempre en el mismo orden */
static inline const float *matriz(void) { const float *m = (const float *)(S.vcb[0]->d + S.vs->mvp); static float t[16]; if (!S.vs->gir) return m; for (int i = 0; i < 16; i++) t[i] = m[i % 4 * 4 + i / 4]; return t; }

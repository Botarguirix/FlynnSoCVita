/* Pintar en otro nucleo. El juego (nucleo 0) apunta aqui cada dibujo con una copia de sus datos y sigue con lo suyo; una tarea en el nucleo 2 los pasa a vitaGL
 * en el mismo orden. Antes de presentar, o de tocar una textura, el juego espera a que la cola este vacia: ni cambia el resultado ni se retrasa la imagen. */
#include "../plataforma/d3d.h"
#include <malloc.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
void nota(const char *f, ...); extern int g_huellas; int omitido(com *t);
void gl_pinta(uint32_t n), gl_limpia(com *t, const float *c), gl_copia(com *d, int dx, int dy, com *s, int x, int y, int w, int h);
estado g_est; uint32_t f_espera; /* el estado del dibujo que se esta pintando; microsegundos que el juego ha esperado en este frame */
enum { ANILLO = 2 << 20, TOPE = 1 << 19 }; enum { SALTO, PINTA, LIMPIA, COPIA };
typedef struct { uint32_t tam, tipo, n, ov, ok[3]; com *d, *s; int x[6]; float c[4]; estado e; } orden;
static uint8_t anillo[ANILLO] __attribute__((aligned(64))); static uint32_t cab, col; /* bytes escritos y hechos desde el principio */
static int duerme, espero; static SceUID hay, listo, tarea = -1; static com kv, k[3];
static void haz(orden *o) { uint8_t *b = (uint8_t *)o; switch (o->tipo) {
    case PINTA: g_est = o->e; kv.d = b + o->ov; g_est.vb = &kv; g_est.voff = 0; for (int i = 0; i < 3; i++) if (o->ok[i]) { k[i].d = b + o->ok[i]; *(i == 2 ? &g_est.pcb[0] : &g_est.vcb[i]) = &k[i]; } gl_pinta(o->n); break;
    case LIMPIA: gl_limpia(o->d, o->c); break;
    case COPIA: gl_copia(o->d, o->x[0], o->x[1], o->s, o->x[2], o->x[3], o->x[4], o->x[5]); break; } }
#define LEE(v) __atomic_load_n(&v, __ATOMIC_SEQ_CST)
#define PON(v, x) __atomic_store_n(&v, x, __ATOMIC_SEQ_CST)
static int pintor(SceSize n, void *a) { for (;;) { uint32_t c = col; if (LEE(cab) == c) { if (__atomic_exchange_n(&espero, 0, __ATOMIC_SEQ_CST)) sceKernelSignalSema(listo, 1); PON(duerme, 1); if (LEE(cab) == c) sceKernelWaitSema(hay, 1, 0); PON(duerme, 0); continue; }
        orden *o = (orden *)(anillo + c % ANILLO); haz(o); PON(col, c + o->tam); } return 0; }
const char *cola_estado(void) { static char t[160]; SceKernelThreadInfo i = {sizeof i}; if (tarea >= 0) sceKernelGetThreadInfo(tarea, &i); snprintf(t, 160, "pintor: hechas %u de %u, espero %d duerme %d, estado %x espera %x sobre %x", (unsigned)col, (unsigned)cab, (int)espero, (int)duerme, i.status, i.waitType, i.waitId); return t; }
void gpu_espera(void) { if (LEE(col) == cab) return; uint64_t t = sceKernelGetProcessTimeWide(); while (LEE(col) != cab) { PON(espero, 1); if (LEE(col) == cab && __atomic_exchange_n(&espero, 0, __ATOMIC_SEQ_CST)) break; sceKernelWaitSema(listo, 1, 0); } f_espera += sceKernelGetProcessTimeWide() - t; }
void cola_ini(void) { char r[300]; snprintf(r, 300, "%s/sincola", g_dir_juego); FILE *f = fopen(r, "rb"); if (f) { fclose(f); nota("pintar en el nucleo del juego"); return; }
    hay = sceKernelCreateSema("cola_hay", 0, 0, 0x7fffffff, 0); listo = sceKernelCreateSema("cola_listo", 0, 0, 0x7fffffff, 0); tarea = sceKernelCreateThread("pintor", pintor, 0x10000100, 512 << 10, 0, SCE_KERNEL_CPU_MASK_USER_2, 0); int e = tarea < 0 ? tarea : sceKernelStartThread(tarea, 0, 0); if (e < 0) { nota("sin tarea de pintar: %x", e); tarea = -1; } else nota("se pinta en el nucleo 2"); }
/* sitio para una orden de tam bytes: en el anillo, o aparte si es enorme o no hay tarea */
static orden *pide(uint32_t *tam) { uint32_t t = *tam = (*tam + 63) & ~63u; static uint8_t *ap; static uint32_t nap;
    if (tarea < 0 || t > TOPE) { gpu_espera(); if (nap < t) { free(ap); ap = memalign(64, nap = t); } return (orden *)ap; }
    uint32_t p = cab % ANILLO, q = p + t > ANILLO ? ANILLO - p : 0; if (cab + q + t - LEE(col) > ANILLO) gpu_espera(); if (q) { orden *o = (orden *)(anillo + p); o->tam = q; o->tipo = SALTO; PON(cab, cab + q); } return (orden *)(anillo + cab % ANILLO); }
static void manda(orden *o, uint32_t t) { o->tam = t; if ((uint8_t *)o < anillo || (uint8_t *)o >= anillo + ANILLO) { haz(o); return; } PON(cab, cab + t); if (LEE(duerme)) sceKernelSignalSema(hay, 1); }
void pinta(uint32_t n, uint32_t first, int indexado, int base) { g_ndib++; static int av; if (!S.rt || !S.vb || !S.layout || !S.vcb[0] || !S.ps || !S.vs || !n) { if (av++ < 5) nota("dibujo sin destino o datos"); return; } if (g_huellas && !indexado) huella(n, first);
    if (omitido(S.rt)) return; com *c[3] = {S.vcb[0], S.vcb[1], S.pcb[0]}; uint32_t vs = S.vstride, ov = (sizeof(orden) + 15) & ~15u, t = ov + n * vs, ok[3] = {0}; for (int i = 0; i < 3; i++) if (c[i]) { ok[i] = t = (t + 15) & ~15u; t += c[i]->n; }
    orden *o = pide(&t); uint8_t *b = (uint8_t *)o; o->tipo = PINTA; o->n = n; o->ov = ov; o->e = S; for (int i = 0; i < 3; i++) { o->ok[i] = ok[i]; if (c[i]) memcpy(b + ok[i], c[i]->d, c[i]->n); }
    const uint8_t *v = S.vb->d + S.voff + (indexado ? base : (int)first) * (int)vs; if (!indexado) memcpy(b + ov, v, n * vs); else for (uint32_t i = 0; i < n; i++) { uint32_t j = S.ifmt == 57 ? ((uint16_t *)(S.ib->d + S.ioff))[first + i] : ((uint32_t *)(S.ib->d + S.ioff))[first + i]; memcpy(b + ov + i * vs, v + (int)j * (int)vs, vs); }
    manda(o, t); }
void limpia(com *t, const float *c) { if (t->bpp != 4 || omitido(t)) return; uint32_t l = sizeof(orden); orden *o = pide(&l); o->tipo = LIMPIA; o->d = t; memcpy(o->c, c, 16); manda(o, l); }
int gpu_copia(com *d, int dx, int dy, com *s, int x, int y, int w, int h) { if (!(s->uso & 0x20)) return 0; if (omitido(d)) return 1; uint32_t l = sizeof(orden); orden *o = pide(&l); o->tipo = COPIA; o->d = d; o->s = s; int q[6] = {dx, dy, x, y, w, h}; memcpy(o->x, q, 24); manda(o, l); return 1; }

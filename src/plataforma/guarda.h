/* Partidas en memoria. Escribir en la tarjeta de la Vita paraba el juego 70-450 ms en cada guardado: el juego lee y escribe una copia en memoria y otra tarea la pasa a la tarjeta.
 * Nunca se pisa la partida buena: X.tmp -> X.nuevo (ya entera) -> se quita X -> X.nuevo pasa a ser X. Si se corta a medias, al abrir se recupera X.nuevo. */
#ifdef __vita__
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
static SceUID g_cg = -1, g_ag = -1;
#define G_COGE() sceKernelWaitSema(g_cg, 1, 0)
#define G_DEJA() sceKernelSignalSema(g_cg, 1)
#define G_DUERME(us) sceKernelDelayThread(us)
#else
#define G_COGE() (void)0
#define G_DEJA() (void)0
#define G_DUERME(us) (void)0
#endif
enum { NG = 48, GMAX = 4 << 20 };
typedef struct { char r[200]; uint8_t *d; uint32_t n, cap; int abiertos, escribe; volatile int sucio; } gfile; static gfile gf[NG]; static volatile int g_en = -1; /* cual se esta pasando a la tarjeta */
static int es_guardado(const char *r) { return !strncmp(r, g_dir_guardar, strlen(g_dir_guardar)); }
static gfile *g_busca(const char *r) { for (int i = 0; i < NG; i++) if (gf[i].r[0] && !strcasecmp(gf[i].r, r)) return &gf[i]; return 0; }
static int g_cabe(gfile *g, uint32_t n) { if (n <= g->cap) return 1; uint32_t c = n + n / 2 + 4096; G_COGE(); uint8_t *d = realloc(g->d, c); if (d) g->d = d, g->cap = c; G_DEJA(); return !!d; }
int g_paso; /* por donde va el guardado, para el vigilante de las pruebas */
#ifdef __vita__ /* solo llamadas del sistema: esta tarea no comparte nada con los archivos del juego */
static int g_graba(const char *r, const uint8_t *d, uint32_t n) { char t[220], v[220]; snprintf(t, 220, "%s.tmp", r); snprintf(v, 220, "%s.nuevo", r); g_paso = 1; SceUID f = sceIoOpen(t, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666); if (f < 0) return 0; uint32_t q = 0; g_paso = 2; while (q < n) { int l = sceIoWrite(f, d + q, n - q); if (l <= 0) break; q += l; } g_paso = 3; int e = sceIoClose(f); g_paso = 4; if (q < n || e < 0) { sceIoRemove(t); return 0; }
    SceIoStat s; if (sceIoGetstat(v, &s) >= 0) sceIoRemove(v); g_paso = 5; if (sceIoRename(t, v) < 0) return 0; g_paso = 6; if (sceIoGetstat(r, &s) >= 0) sceIoRemove(r); g_paso = 7; e = sceIoRename(v, r); g_paso = 0; return e >= 0; }
#else
static int g_graba(const char *r, const uint8_t *d, uint32_t n) { char t[220], v[220]; snprintf(t, 220, "%s.tmp", r); snprintf(v, 220, "%s.nuevo", r); FILE *f = fopen(t, "wb"); if (!f) return 0; int ok = fwrite(d, 1, n, f) == n; if (fclose(f)) ok = 0; if (!ok) { remove(t); return 0; } remove(v); if (rename(t, v)) return 0; remove(r); return !rename(v, r); }
#endif
/* pasa a la tarjeta lo pendiente; todo=1: tambien lo que siga abierto (al salir) */
static void g_pasa(int todo) { for (int i = 0; i < NG; i++) { gfile *g = &gf[i]; if (!g->sucio) continue; if (todo && g_en >= 0) return; char r[200]; uint32_t n; uint8_t *c; G_COGE(); if (!g->sucio || g_en >= 0 || (g->escribe && !todo)) { G_DEJA(); continue; } n = g->n; c = malloc(n + 1); if (!c) { G_DEJA(); continue; } memcpy(c, g->d, n); strcpy(r, g->r); g->sucio = 0; g_en = i; G_DEJA();
        int ok = 0; for (int k = 0; k < 3 && !ok; k++) { if (k) G_DUERME(200000); ok = g_graba(r, c, n); } if (!ok) linea("NO SE PUDO GUARDAR %s (%u bytes)", r, n); else if (g_verboso) linea("guardado %s, %u bytes", r, n); free(c); g_en = -1; } }
/* al salir (o ante un fallo) se espera a que todo este en la tarjeta */
void guarda_acaba(void) { for (int v = 0; v < 500; v++) { int q = g_en >= 0; for (int i = 0; i < NG && !q; i++) q = gf[i].sucio; if (!q) return; if (g_en < 0) g_pasa(1); G_DUERME(10000); } }
#ifdef __vita__
static int g_tarea(SceSize z, void *a) { for (;;) { sceKernelWaitSema(g_ag, 1, 0); g_pasa(0); } return 0; }
#endif
static void g_avisa(void) {
#ifdef __vita__
    sceKernelSignalSema(g_ag, 1);
#else
    g_pasa(0);
#endif
}
static void g_ini(void) { static int ya; if (ya) return; ya = 1; atexit(guarda_acaba);
#ifdef __vita__
    g_cg = sceKernelCreateSema("guarda", 0, 1, 1, 0); g_ag = sceKernelCreateSema("guarda_av", 0, 0, 1000, 0); SceUID t = sceKernelCreateThread("guarda", g_tarea, 0x10000100 + 20, 32768, 0, SCE_KERNEL_CPU_MASK_USER_2, 0); if (t >= 0) sceKernelStartThread(t, 0, 0);
#endif
}
static void g_recupera(const char *r) { struct stat s; char v[220]; if (!stat(r, &s)) return; snprintf(v, 220, "%s.nuevo", r); if (!stat(v, &s) && !rename(v, r)) linea("partida recuperada: %s", r); }
/* la copia en memoria de un archivo de guardado; la crea leyendo la tarjeta si hace falta. 0: no existe o no cabe */
static gfile *g_trae(const char *r, int crear) { g_ini(); gfile *g = g_busca(r); if (g) return g; if (strlen(r) > 199) return 0; for (int i = 0; i < NG && !g; i++) if (!gf[i].r[0]) g = &gf[i]; for (int i = 0; i < NG && !g; i++) if (!gf[i].abiertos && !gf[i].sucio && g_en != i) { g = &gf[i]; free(g->d); memset(g, 0, sizeof *g); } if (!g) return 0;
    g_recupera(r); FILE *f = fopen(r, "rb"); if (!f && !crear) return 0; if (f) { fseek(f, 0, 2); long n = ftell(f); fseek(f, 0, 0); if (n < 0 || n > GMAX || !g_cabe(g, n)) { fclose(f); return 0; } int ok = fread(g->d, 1, n, f) == (size_t)n; fclose(f); if (!ok) return 0; g->n = n; } else if (!g_cabe(g, 0)) return 0; strcpy(g->r, r); return g; }
static int g_borra(const char *r) { gfile *g = g_busca(r); char v[220]; if (g) { if (g->abiertos) return 0; int i = g - gf; G_COGE(); g->sucio = 0; G_DEJA(); while (g_en == i) G_DUERME(1000); G_COGE(); free(g->d); memset(g, 0, sizeof *g); G_DEJA(); } snprintf(v, 220, "%s.nuevo", r); remove(v); return !remove(r) || g; }

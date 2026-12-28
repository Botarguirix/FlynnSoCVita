/* Tareas paralelas del juego, por turnos: solo corre una cada vez y el cambio ocurre en Sleep, en una espera o al presentar.
 * Asi el orden es siempre el mismo. Codigo propio. */
#include "plataforma.h"
#define MAXH 16
#ifdef __vita__ /* cada tarea es un hilo de la consola: la consola exige que cada hilo use su propia pila, no vale cambiarla a mano */
#include <psp2/kernel/threadmgr.h>
typedef SceUID turno_t;
#define ESPERA(t) sceKernelWaitSema(t, 1, 0)
#define AVISA(t) sceKernelSignalSema(t, 1)
#else
#include <pthread.h>
#include <semaphore.h>
typedef sem_t turno_t;
#define ESPERA(t) sem_wait(&(t))
#define AVISA(t) sem_post(&(t))
#endif
typedef struct { int usado, fin; uint32_t func, param; uint64_t despierta; uint32_t espera, *seccion; uint32_t tls[256], err; } hilo;
static hilo h[MAXH] = {{1}}; static turno_t turno[MAXH]; /* aparte: la ficha de una tarea se borra al reutilizarla */ static int yo; static struct { int usado, manual, puesto; uint64_t vence; /* temporizador */ } ev[256];
int hilo_actual(void) { return yo; }
uint32_t *hilo_tls(void) { return h[yo].tls; } uint32_t *hilo_error(void) { return &h[yo].err; }
/* se cumple la espera del hilo i? un suceso automatico se consume aqui */
static int listo_obj(uint32_t o) { if (o >= 0x400 && o < 0x500) { int e = o - 0x400; if (ev[e].vence && g_reloj_ns >= ev[e].vence) ev[e].puesto = 1, ev[e].vence = 0; if (!ev[e].puesto) return 0; if (!ev[e].manual) ev[e].puesto = 0; return 1; } if (o >= 0x600 && o < 0x600 + MAXH) return h[o - 0x600].fin; return 1; }
static int res[MAXH]; /* 0 cumplida, 258 fin de plazo */
static int listo(int i) { hilo *p = &h[i]; if (!p->usado || p->fin) return 0; if (p->seccion) { if (p->seccion[3] && p->seccion[3] != 4u * (i + 1)) return 0; p->seccion = 0; return 1; } if (p->espera && listo_obj(p->espera)) { res[i] = 0; p->espera = 0; return 1; } if (g_reloj_ns >= p->despierta) { res[i] = p->espera ? 258 : 0; p->espera = 0; return 1; } return 0; }
void hilo_guarda(int i); void hilo_pon(int i); void hilo_prepara(int i); uint32_t hilo_corre(int i, uint32_t f, uint32_t p); /* dependen de como se ejecute el codigo */
/* se mira si la tarea que cede ha terminado ANTES de avisar: despues su ficha puede estar ya reutilizada */
#ifdef __vita__
#include <psp2/kernel/processmgr.h>
uint32_t g_otras_n, g_otras_us; /* veces que la tarea principal cede el turno y cuanto tarda en volver */
#endif
static void pasa(int m, int i) { int acabada = h[m].fin;
#ifdef __vita__
    uint64_t t_ = m ? 0 : sceKernelGetProcessTimeWide();
#endif
    AVISA(turno[i]); if (!acabada) ESPERA(turno[m]);
#ifdef __vita__
    if (!m) g_otras_us += sceKernelGetProcessTimeWide() - t_, g_otras_n++;
#endif
}
static void cede(void);
#ifdef __vita__
#define PILAN (512 << 10)
static int entra(SceSize n, void *a) { int i = *(int *)a; ESPERA(turno[i]); hilo_corre(i, h[i].func, h[i].param); h[i].fin = 1; cede(); return sceKernelExitDeleteThread(0); }
static SceUID ids[MAXH]; static int crea(int i) { if (turno[i] <= 0) turno[i] = sceKernelCreateSema("turno", 0, 0, 1, 0); hilo_prepara(i); SceUID t = sceKernelCreateThread("tarea", entra, sceKernelGetThreadCurrentPriority(), PILAN, 0, SCE_KERNEL_CPU_MASK_USER_0, 0); ids[i] = t; if (t < 0 || sceKernelStartThread(t, sizeof i, &i) < 0) { linea("no se crea el hilo de la tarea %d: %x", i, t); return 0; } return 1; }
/* lo que ha trabajado cada tarea del juego desde la llamada anterior */
void hilos_cpu(char *o, int n, int escribir) { static uint64_t c[MAXH]; static SceUID de[MAXH]; int l = 0; for (int i = 1; i < MAXH; i++) { if (ids[i] <= 0) continue; SceKernelThreadInfo ti = {sizeof ti}; if (sceKernelGetThreadInfo(ids[i], &ti) < 0) continue; uint64_t d = de[i] == ids[i] ? ti.runClocks - c[i] : ti.runClocks; c[i] = ti.runClocks; de[i] = ids[i]; if (escribir && d > 200 && l < n - 40) l += snprintf(o + l, n - l, " %d(%x) %.1f ms", i, h[i].func, d / 1000.0); } }
#else
static void *entra(void *a) { int i = (int)(intptr_t)a; hilo_prepara(i); ESPERA(turno[i]); hilo_corre(i, h[i].func, h[i].param); h[i].fin = 1; cede(); return 0; }
static int crea(int i) { sem_init(&turno[i], 0, 0); pthread_t t; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 1 << 20); pthread_attr_setdetachstate(&at, 1); return !pthread_create(&t, &at, entra, (void *)(intptr_t)i); }
#endif
static uint32_t cambios; static void cede(void) { int m = yo; for (;;) { for (int k = 1; k <= MAXH; k++) { int i = (m + k) % MAXH; if (!listo(i)) continue; if (i == m) return; hilo_guarda(m); yo = i; cambios++; hilo_pon(i); pasa(m, i); return; }
        uint64_t mn = ~0ull; for (int i = 0; i < MAXH; i++) if (h[i].usado && !h[i].fin && !h[i].seccion && h[i].despierta < mn) mn = h[i].despierta; if (mn == ~0ull) { linea("BLOQUEO: todas las tareas esperan"); for (int i = 0; i < MAXH; i++) if (h[i].usado && !h[i].fin) linea(" tarea %d func %x espera %x", i, h[i].func, h[i].espera); fflush(0); exit(6); } g_reloj_ns = mn; } }
#define W(name) static uint64_t w_##name(uint32_t *a)
W(CreateThread) { int i = 1; while (i < MAXH && h[i].usado && !h[i].fin) i++; if (i == MAXH) return 0; memset(&h[i], 0, sizeof h[i]); h[i].usado = 1; h[i].func = a[2]; h[i].param = a[3]; if (g_verboso) linea("tarea %d func %x", i, a[3] ? M32(a[3] + 16) : 0); if (!crea(i)) return 0; if (a[5]) M32(a[5]) = 4 * (i + 1); return 0x600 + i; }
W(Sleep) { h[yo].despierta = g_reloj_ns + a[0] * 1000000ull + 1000; cede(); return 0; }
W(WaitForSingleObject) { if (listo_obj(a[0])) return 0; if (!a[1]) return 258; h[yo].espera = a[0]; h[yo].despierta = a[1] == ~0u ? ~0ull : g_reloj_ns + a[1] * 1000000ull; uint64_t v = a[0] >= 0x400 && a[0] < 0x500 ? ev[a[0] - 0x400].vence : 0; if (v && v < h[yo].despierta) h[yo].despierta = v; int m = yo; cede(); return res[m]; }
static uint32_t evento(int manual, int puesto) { for (int i = 0; i < 192; i++) if (!ev[i].usado) { ev[i].usado = 1; ev[i].manual = manual; ev[i].puesto = puesto; ev[i].vence = 0; return 0x400 + i; } linea("sin sitio para sucesos"); return 0; }
/* el juego no cierra todos sus temporizadores: se reciclan en circulo (cada uno se usa y se olvida enseguida) */
static uint32_t temporizador(int manual) { static int k; int i = 192 + (k++ & 63); ev[i].usado = 1; ev[i].manual = manual; ev[i].puesto = 0; ev[i].vence = 0; return 0x400 + i; }
W(CreateEventW) { return evento(!!a[1], !!a[2]); } W(CreateEventExW) { return evento(a[2] & 1, a[2] >> 1 & 1); }
W(CreateWaitableTimerW) { return temporizador(!!a[1]); } W(SetWaitableTimer) { int64_t d = (int64_t)M64(a[1]); int i = a[0] - 0x400; if (i < 0 || i > 255) return 0; ev[i].puesto = 0; ev[i].vence = g_reloj_ns + (d < 0 ? -d * 100 : 0) + 1; return 1; }
W(SetEvent) { if (a[0] >= 0x400 && a[0] < 0x500) ev[a[0] - 0x400].puesto = 1; return 1; } W(ResetEvent) { if (a[0] >= 0x400 && a[0] < 0x500) ev[a[0] - 0x400].puesto = 0; return 1; }
W(GetExitCodeThread) { uint32_t i = a[0] - 0x600; M32(a[1]) = i < MAXH && !h[i].fin ? 259 : 0; return 1; }
W(EnterCriticalSection) { uint32_t *c = P(a[0]), id = 4 * (yo + 1); if (c[3] && c[3] != id) { h[yo].seccion = c; h[yo].despierta = ~0ull; cede(); h[yo].despierta = 0; } c[3] = id; c[2]++; return 0; }
W(LeaveCriticalSection) { uint32_t *c = P(a[0]); if (c[2] && !--c[2]) c[3] = 0; return 0; }
W(InitCS) { memset(P(a[0]), 0, 24); return 1; }
W(GetCurrentThreadId) { return 4 * (yo + 1); }
void hilo_cierra(uint32_t o) { if (o >= 0x400 && o < 0x500) ev[o - 0x400].usado = 0; }
/* una tarea que espera a otro nucleo deja paso a las demas; 0 si nadie mas podia seguir */
int hilo_suelta(void) { uint32_t c = cambios; h[yo].despierta = g_reloj_ns + 1; cede(); return cambios != c; }
/* al presentar un frame se deja paso a las demas tareas */
void hilo_frame(void) { h[yo].despierta = g_reloj_ns + 1; cede(); }
void hilos_ini(void) {
#ifdef __vita__
    turno[0] = sceKernelCreateSema("turno", 0, 0, 1, 0); sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), SCE_KERNEL_CPU_MASK_USER_0); /* las tareas, en el mismo nucleo: corren de una en una */
#else
    sem_init(&turno[0], 0, 0);
#endif
#define E(n, x) sys_reg(#x, n, w_##x)
    E(6, CreateThread); E(1, Sleep); E(2, WaitForSingleObject); sys_reg("WaitForSingleObjectEx", 3, w_WaitForSingleObject); E(4, CreateEventW); E(4, CreateEventExW); E(1, SetEvent); E(3, CreateWaitableTimerW); E(6, SetWaitableTimer); E(1, ResetEvent); E(2, GetExitCodeThread); E(1, EnterCriticalSection); E(1, LeaveCriticalSection); sys_reg("InitializeCriticalSectionAndSpinCount", 2, w_InitCS); sys_reg("DeleteCriticalSection", 1, w_InitCS); E(0, GetCurrentThreadId); }

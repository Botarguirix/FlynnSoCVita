/* Arranque en la consola: carga los datos del juego, prepara las tareas y entra en el codigo traducido. Codigo propio. */
#include "../plataforma/d3d.h"
#include <psp2/ctrl.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <psp2/touch.h>
#include "gml.h"
#include "mods.h"
int recorrido(const char *);
#include <stdarg.h>
#include <sys/stat.h>
#include <malloc.h>
#define RAIZ "ux0:data/flynn"
int _newlib_heap_size_user = 176 << 20; unsigned int sceUserMainThreadStackSize = 4 << 20;
uint8_t g_img[X_IMG1 - X_IMG0] __attribute__((aligned(64))), g_cab[1024] __attribute__((aligned(16)));
uint32_t g_esp, g_re[8], *g_fsp; double g_st0; xmm_t g_x0, g_x[8]; int g_frame;
/* ---- registro */
/* escribir en la tarjeta para el frame decenas de ms: el texto se deja en memoria y lo escribe otra tarea en otro nucleo;
 * solo al acabar (o ante un fallo) se escribe en el momento */
static SceUID freg = -1, cerr = -1, avisa = -1; static char breg[32768], breg2[sizeof breg]; static int nreg;
#define COGE_R() if (cerr >= 0) sceKernelWaitSema(cerr, 1, 0)
#define DEJA_R() if (cerr >= 0) sceKernelSignalSema(cerr, 1)
void vuelca(void) { static SceUID uno = -1; if (freg < 0) return; if (uno < 0) uno = sceKernelCreateSema("escribe", 0, 1, 1, 0); sceKernelWaitSema(uno, 1, 0); COGE_R(); int n = nreg; memcpy(breg2, breg, n); nreg = 0; DEJA_R(); if (n) sceIoWrite(freg, breg2, n); sceKernelSignalSema(uno, 1); }
static int escritor(SceSize z, void *a) { for (;;) { sceKernelWaitSema(avisa, 1, 0); sceKernelDelayThread(100000); vuelca(); } return 0; }
static void reg_ini(void) { cerr = sceKernelCreateSema("registro", 0, 1, 1, 0); avisa = sceKernelCreateSema("registro_av", 0, 0, 1, 0); SceUID t = sceKernelCreateThread("registro", escritor, 0x10000100 + 20, 16384, 0, SCE_KERNEL_CPU_MASK_USER_2, 0); if (t >= 0) sceKernelStartThread(t, 0, 0); }
int reg_v(const char *f, va_list v) { char t[1024]; int n = vsnprintf(t, sizeof t, f, v); if (n > 1023) n = 1023; COGE_R(); if (nreg + n + 1 <= (int)sizeof breg) memcpy(breg + nreg, t, n), nreg += n; DEJA_R(); if (avisa >= 0) sceKernelSignalSema(avisa, 1); return n; }
void nota(const char *f, ...) { va_list v; va_start(v, f); reg_v(f, v); va_end(v); COGE_R(); if (nreg < (int)sizeof breg) breg[nreg++] = '\n'; DEJA_R(); }
extern void guarda_acaba(void);
static volatile int acaba;
void fin(int c) { acaba = 1; static int ya; if (!ya++) guarda_acaba(); extern void lam_nota(void); lam_nota(); nota("FIN codigo %d frame %d", c, g_frame); vuelca(); sceKernelExitProcess(c); for (;;) ; }
/* ---- pila de cada tarea */
#define TAR 16
static uint32_t pila[TAR], pila_n[TAR], b_s, ctx_[TAR], fsb[TAR][64], peb[128], tls0, tls1, tls2;
void hilo_guarda(int i) { ctx_[i] = b_s; } void hilo_pon(int i) { b_s = ctx_[i]; g_fsp = fsb[i]; }
void hilo_prepara(int i) { static uint32_t tv[TAR][4]; uint32_t *f = fsb[i]; if (!pila[i]) { pila_n[i] = i ? 512 << 10 : 2 << 20; pila[i] = U(memalign(64, pila_n[i])); if (!pila[i]) { nota("SIN MEMORIA para la tarea %d", i); fin(4); } } memset(f, 0, 256); uint8_t *t = calloc(1, tls1 + tls2 + 64); memcpy(t, g_img + tls0, tls1); tv[i][0] = U(t);
    f[0] = ~0u; f[1] = pila[i] + pila_n[i]; f[2] = pila[i]; f[6] = U(f); f[9] = 4 * (i + 1); f[11] = U(tv[i]); f[12] = U(peb); ctx_[i] = 0; }
uint32_t llama(uint32_t va, int n, const uint32_t *a) { int h = hilo_actual(); uint32_t e = (b_s ? b_s : pila[h] + pila_n[h] - 0x1000) - 0x400 - 4 * n; e &= ~15u; memcpy(P(e + 4), a, 4 * n); M32(e) = 0x7e7e7e7e; uint32_t s = b_s, r = x_dispatch(va, e, 0, 0); b_s = s; return r; }
uint32_t hilo_corre(int i, uint32_t f, uint32_t p) { return llama(f, 1, &p); }
/* ---- llamadas por direccion */
#define NH 131072
static struct { uint32_t va; x_fn f; int32_t pur; } th[NH]; /* y delante, las ultimas usadas */ static struct { uint32_t va; x_fn f; int32_t pur, z; } rap[1024]; static uint32_t ult[32]; static int nult;
/* tabla directa: una casilla por cada 16 bytes del ejecutable. Bits 0-3, final de la direccion; 4-6, bytes que quita de la pila / 4 + 1 (0: lo dice la funcion); 7-31, la funcion / 2 desde BASEF */
#define VA0 0x400000u
#define NPL ((0x1dc0000u - VA0) >> 4)
static uint32_t plana[NPL]; extern char __executable_start[];
#define BASEF ((uint32_t)(uintptr_t)__executable_start & ~1u)
static void a_plana(uint32_t va, x_fn f, int pur) { uint32_t i = (va - VA0) >> 4, o = (U(f) & ~1u) - BASEF; if (i >= NPL || pur > 24 || (pur > 0 && pur & 3) || o >> 26 || !o || (plana[i] && (plana[i] ^ va) & 15)) return; plana[i] = o >> 1 << 7 | (pur < 0 ? 0 : pur / 4 + 1) << 4 | (va & 15); }
static int busca(uint32_t va) { uint32_t k = va * 2654435761u >> 15; while (th[k].va) { if (th[k].va == va) return k; k = (k + 1) & (NH - 1); } return -1; }
static uint32_t *tope; void x_trap(uint32_t va) { nota("PARADA en %x frame %d tarea %d", va, g_frame, hilo_actual()); extern char __executable_start[]; uint32_t *s = (uint32_t *)&va; SceKernelThreadInfo ti = {sizeof ti}; uint32_t *fin_ = tope; if (hilo_actual() && sceKernelGetThreadInfo(sceKernelGetThreadId(), &ti) >= 0) fin_ = (uint32_t *)((char *)ti.stack + ti.stackSize); char t[900]; int l = 0; for (int i = 0, k = 0; i < 3000 && k < 60 && s + i < fin_; i++) { uint32_t v = s[i] - U(__executable_start); if ((v & 1) && v < 40u << 20) l += snprintf(t + l, 16, " %x", v), k++; } nota("PILAC%s", t); for (int i = nult > 12 ? nult - 12 : 0; i < nult; i++) nota("  antes: %s", g_sys[ult[i & 31]].name); fin(3); }
uint64_t x_extern(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx) { nota("FALTA la funcion %x", va); x_trap(va); return 0; }
uint64_t x_dispatch(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx) {
    if (va - SYS0 < 16 * SYSMAX) { uint32_t i = (va - SYS0) / 16; sysent *e = &g_sys[i]; ult[nult++ & 31] = i; if (i >= (uint32_t)g_nsys || e->n < -1) { nota("SIN HACER: %s", i < (uint32_t)g_nsys ? e->name : "?"); x_trap(va); } if (g_verboso > 1) linea("%s(%x,%x,%x)", e->name, M32(esp + 4), M32(esp + 8), M32(esp + 12)); uint32_t sv = b_s; b_s = esp; uint64_t r = e->f(P(esp + 4)); b_s = sv; g_esp = esp + 4 + (e->n > 0 ? 4 * e->n : 0); return r; }
    uint32_t np = (va - VA0) >> 4; if (__builtin_expect(np < NPL, 1)) { uint32_t e = plana[np]; if (__builtin_expect(e && !((e ^ va) & 15), 1)) { uint64_t r = ((x_fn)(uintptr_t)((BASEF + (e >> 7 << 1)) | 1))(esp, ecx, edx); uint32_t q = e >> 4 & 7; if (q) g_esp = esp + 4 * q; return r; } }
    uint32_t c = (va >> 4 ^ va >> 14) & 1023; if (__builtin_expect(rap[c].va != va, 0)) { int k = busca(va); if (k < 0) return x_extern(va, esp, ecx, edx); rap[c].va = va; rap[c].f = th[k].f; rap[c].pur = th[k].pur; }
    int32_t pu = rap[c].pur; uint64_t r = rap[c].f(esp, ecx, edx); if (pu >= 0) g_esp = esp + 4 + pu; return r; }
static x_jb jbs[64]; x_jb *x_jult; x_jb *x_jbuf(uint32_t va) { int i = va / 4 % 64; while (jbs[i].va && jbs[i].va != va) i = (i + 1) % 64; jbs[i].va = va; return &jbs[i]; }
uint32_t x_marca(void) { return 0; } void x_vuelve(uint32_t m) {} uint64_t x_longjmp(uint32_t esp) { x_jult = x_jbuf(M32(esp + 4)); uint32_t v = M32(esp + 8); longjmp(x_jult->b, v ? v : 1); }
/* ---- mando: cruz A, circulo B, cuadrado X, triangulo Y; L y R; tactil arriba a los lados = gatillos */
/* newlib de la consola reparte los FILE sin candado: dos tareas abriendo archivos a la vez podian recibir el mismo */
FILE *__real___sfp(struct _reent *); FILE *__wrap___sfp(struct _reent *r) { static volatile int c; while (__atomic_exchange_n(&c, 1, __ATOMIC_ACQUIRE)) sceKernelDelayThread(50); FILE *f = __real___sfp(r); __atomic_store_n(&c, 0, __ATOMIC_RELEASE); return f; }
struct toque g_toque; static char *guion; void mando(void) { SceCtrlData c; memset(&g_mando, 0, sizeof g_mando); if (sceCtrlPeekBufferPositive(0, &c, 1) > 0) { static const int T[][2] = {{SCE_CTRL_UP, 1}, {SCE_CTRL_DOWN, 2}, {SCE_CTRL_LEFT, 4}, {SCE_CTRL_RIGHT, 8}, {SCE_CTRL_START, 16}, {SCE_CTRL_SELECT, 32}, {SCE_CTRL_CROSS, 4096}, {SCE_CTRL_CIRCLE, 8192}, {SCE_CTRL_SQUARE, 16384}, {SCE_CTRL_TRIANGLE, 32768}};
        for (unsigned i = 0; i < sizeof T / 8; i++) if (c.buttons & T[i][0]) g_mando.botones |= T[i][1]; /* L y R de la consola son los gatillos LT y RT; LB y RB van en la pantalla y el panel trasero (mods.c) */ if (c.buttons & SCE_CTRL_LTRIGGER) g_mando.lt = 255; if (c.buttons & SCE_CTRL_RTRIGGER) g_mando.rt = 255; g_mando.eje[0] = (c.lx - 128) * 256; g_mando.eje[1] = (127 - c.ly) * 256; g_mando.eje[2] = (c.rx - 128) * 256; g_mando.eje[3] = (127 - c.ry) * 256; }
    memset(&g_toque, 0, sizeof g_toque); SceTouchData t; if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &t, 1) > 0) for (unsigned i = 0; i < t.reportNum && i < 6; i++) g_toque.x[g_toque.n] = t.report[i].x, g_toque.y[g_toque.n++] = t.report[i].y;
    if (sceTouchPeek(SCE_TOUCH_PORT_BACK, &t, 1) > 0) for (unsigned i = 0; i < t.reportNum && i < 4; i++) g_toque.xt[g_toque.nt] = t.report[i].x, g_toque.yt[g_toque.nt++] = t.report[i].y; /* con botones grabados (pruebas) solo cuenta el guion: lo que llegue de la consola se anota y se descarta */
    if (guion) { static int av; if ((g_mando.botones || g_mando.lt || g_mando.rt) && av < 40) { av++; nota("mando real ignorado: botones %x lt %d rt %d palanca %d %d, frame %d", g_mando.botones, g_mando.lt, g_mando.rt, g_mando.eje[0], g_mando.eje[1], g_frame); } memset(&g_mando, 0, sizeof g_mando); memset(&g_toque, 0, sizeof g_toque); pulsa(guion); } }
/* tras cada frame: ordenes de prueba, recorrido por las salas y menu MODS */
static char *lee_txt(const char *n) { char r[300]; snprintf(r, 300, "%s/%s", g_dir_juego, n); SceUID f = sceIoOpen(r, SCE_O_RDONLY, 0); if (f < 0) return 0; char *t = calloc(1, 4096); sceIoRead(f, t, 4095); sceIoClose(f); return t; }
void extras(void) { static char *ord, *tour; static int ya, sin; if (!ya) { ya = 1; ord = lee_txt("ordenes.txt"); tour = lee_txt("tour.txt"); SceIoStat st; sin = sceIoGetstat(RAIZ "/sinmods", &st) >= 0; if (!sin) mods_ini(); creditos_ini(); } if (ord) ordena(ord); if (tour && recorrido(tour) == 2) fin(0); if (!sin) mods_frame(); }
extern const char *g_dir_app;
gancho_fn gancho_pon(uint32_t va, gancho_fn f) { int k = busca(va); if (k < 0) { nota("gancho: no existe %x", va); return 0; } gancho_fn a = (gancho_fn)th[k].f; th[k].f = (x_fn)f; memset(rap, 0, sizeof rap); if (va - VA0 >> 4 < NPL) plana[va - VA0 >> 4] = 0; a_plana(va, (x_fn)f, th[k].pur); return a; }
/* solo en las pruebas: si el juego lleva 40 s parado (Vita3K, con el PC cargado, llega a tardar mas de 12 en una carga) se apunta por donde iba y se cierra, para no dejar la consola colgada */
extern int g_paso; static SceUID hprin; const char *cola_estado(void);
static int vigila(SceSize z, void *a) { int v = -1, n = 0; for (;;) { sceKernelDelayThread(1000000); if (g_frame != v) { v = g_frame; n = 0; continue; } if (acaba || g_frame < 1 || ++n < 40) continue; SceKernelThreadInfo t = {sizeof t}; sceKernelGetThreadInfo(hprin, &t);
        nota("VIGILANTE: parado en el frame %d; principal estado %x espera %x sobre %x; guardado en el paso %d; %s", g_frame, t.status, t.waitType, t.waitId, g_paso, cola_estado()); vuelca(); sceKernelDelayThread(300000); sceKernelExitProcess(3); } return 0; }
/* ---- principal */
extern const x_ent x_tab[]; extern const int x_ntab; void gpu_ini(void), gpu_prepara(void), sonido_ini(void); int g_huellas;
static void lee(SceUID f, void *p, uint32_t n) { uint32_t k = 0; while (k < n) { int r = sceIoRead(f, (char *)p + k, n - k); if (r <= 0) { nota("datos.bin incompleto"); fin(2); } k += r; } }
int main(void) { uint32_t alto; tope = &alto;
    sceIoMkdir(RAIZ, 0777); sceIoMkdir(RAIZ "/guardar", 0777); freg = sceIoOpen(RAIZ "/registro.txt", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777); reg_ini(); strcpy(g_dir_juego, RAIZ); strcpy(g_dir_guardar, RAIZ "/guardar");
    scePowerSetArmClockFrequency(444); scePowerSetBusClockFrequency(222); scePowerSetGpuClockFrequency(222); scePowerSetGpuXbarClockFrequency(166); /* el maximo normal; un perfil de PSVshell manda sobre esto */
    nota("Flynn: arranque; relojes CPU %d bus %d GPU %d xbar %d", scePowerGetArmClockFrequency(), scePowerGetBusClockFrequency(), scePowerGetGpuClockFrequency(), scePowerGetGpuXbarClockFrequency());
    SceIoStat st; if (sceIoGetstat(RAIZ "/verboso", &st) >= 0) g_verboso = st.st_size ? 2 : 1; g_huellas = sceIoGetstat(RAIZ "/huellas", &st) >= 0;
    SceUID f = sceIoOpen(RAIZ "/pulsa.txt", SCE_O_RDONLY, 0); if (f >= 0) { guion = calloc(1, 4096); sceIoRead(f, guion, 4095); sceIoClose(f); }
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG); sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START); sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_START);
    { extern int g_verhuella; char t_[16] = {0}; SceUID v = sceIoOpen(RAIZ "/verhuella", SCE_O_RDONLY, 0); if (v >= 0) { sceIoRead(v, t_, 15); sceIoClose(v); g_verhuella = atoi(t_); nota("se anota el frame %d", g_verhuella); } }
    /* las pruebas (botones grabados) guardan aparte: asi nunca tocan la partida de verdad y empiezan siempre igual */
    if (guion) { sceIoMkdir(RAIZ "/guardar_pruebas", 0777); strcpy(g_dir_guardar, RAIZ "/guardar_pruebas"); hprin = sceKernelGetThreadId(); SceUID w = sceKernelCreateThread("vigilante", vigila, 0x10000100 - 20, 16384, 0, SCE_KERNEL_CPU_MASK_USER_1, 0); if (w >= 0) sceKernelStartThread(w, 0, 0); }
    /* las carpetas de la partida, ya hechas: crearlas al guardar por primera vez paraba el juego 0,25 s */
    { char r[300]; snprintf(r, 300, "%s/Flynn_Son_of_Crimson", g_dir_guardar); sceIoMkdir(r, 0777); strcat(r, "/Data"); sceIoMkdir(r, 0777); }
    uint32_t h[8]; f = sceIoOpen(RAIZ "/datos.bin", SCE_O_RDONLY, 0); if (f < 0) { nota("FALTAN los datos del juego en " RAIZ); fin(2); } lee(f, h, 32); lee(f, g_cab, 1024); uint32_t *rel = malloc(4 * h[1]); lee(f, rel, 4 * h[1]); uint8_t *imp = malloc(64 * h[2]); lee(f, imp, 64 * h[2]); lee(f, g_img, sizeof g_img); sceIoClose(f);
    for (uint32_t i = 0; i < h[1]; i++) M32(g_img + rel[i]) += U(g_img) - X_IMG0; tls0 = h[4]; tls1 = h[5]; tls2 = h[6];
    g_dir_app = "app0:"; win32_ini(); gpu_ini(); gpu_prepara(); d3d_ini(); sonido_ini();
    for (uint32_t i = 0; i < h[2]; i++) { char *n = (char *)imp + 64 * i + 4; uint32_t a = sys_find(n); if (!a) a = sys_reg(n, -3, 0); M32(g_img + M32(imp + 64 * i)) = a; }
    M32(U(g_img) + h[7]) = 0; for (int i = 0; i < x_ntab; i++) { uint32_t va = x_tab[i].va, k = va * 2654435761u >> 15; while (th[k].va) k = (k + 1) & (NH - 1); th[k].va = va; th[k].f = x_tab[i].f; th[k].pur = x_tab[i].pur; a_plana(va, x_tab[i].f, x_tab[i].pur); } free(rel);
    hilo_prepara(0); hilo_pon(0); nota("entrada, %d funciones", x_ntab); llama(h[3], 0, 0); nota("la entrada ha vuelto"); fin(0); }

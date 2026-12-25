/* H2: mide la logica traducida y comprueba que da lo mismo que en el PC. Se compila para la Vita y, para probarlo antes, para PC.
 * Lee datos.bin y casos.txt (tools/datos_h2.py); escribe h2.txt. Codigo propio. */
#include "x86rt.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#define sigjmp_buf jmp_buf
#define siglongjmp longjmp
static uint8_t g_arena[0x300000] __attribute__((aligned(64))), g_stk[0x100000] __attribute__((aligned(64)));
#define ARENA ((uint32_t)(uintptr_t)g_arena)
#define STK ((uint32_t)(uintptr_t)g_stk)
uint8_t g_img[X_IMG1 - X_IMG0] __attribute__((aligned(4096)));
uint32_t g_fs[64], g_esp; double g_st0; xmm_t g_x0;
#include "motor_falso.h"
static uint32_t ajena;
uint64_t x_extern(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx) {
    uint64_t r; if (find(va)) { r = hook_c(va, esp, ecx, edx); g_esp = esp + 4 + g_pop; return r; }
    if (crt_c(va, esp, ecx, edx, &r)) { g_esp = esp + 4 + g_pop; return r; }
    ajena = va; why = 8; longjmp(jb, 1); }
uint64_t x_dispatch(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx) {
    if (va >= HOOKS && va < HOOKS + 0x1000) { uint64_t r = hook_c(va, esp, ecx, edx); g_esp = esp + 4 + g_pop; return r; }
    int lo = 0, hi = x_ntab - 1; while (lo <= hi) { int m = (lo + hi) / 2; if (x_tab[m].va == va) return x_tab[m].f(esp, ecx, edx); if (x_tab[m].va < va) lo = m + 1; else hi = m - 1; }
    return x_extern(va, esp, ecx, edx); }
void x_trap(uint32_t va) { ajena = va; why = 3; longjmp(jb, 1); }

#ifdef __vita__
#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/power.h>
#define BASE_L "app0:"
#define SALIDA "ux0:data/flynn/h2.txt"
int _newlib_heap_size_user = 32 * 1024 * 1024;
static uint64_t ahora(void) { return sceKernelGetProcessTimeWide() * 1000ull; }
static uint32_t *fb;
static void pinta(int x, int y, int w, int h, uint32_t c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) fb[j * 960 + i] = c; }
static void pantalla(void) { SceUID m = sceKernelAllocMemBlock("fb", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, 2 * 1024 * 1024, 0); sceKernelGetMemBlockBase(m, (void **)&fb); pinta(0, 0, 960, 544, 0xff402010);
    SceDisplayFrameBuf f = {sizeof f, fb, 960, 0, 960, 544}; sceDisplaySetFrameBuf(&f, 1); }
/* barra: azul en marcha; verde acabado y todo igual; rojo acabado con diferencias */
static void barra(int i, int n, uint32_t c) { pinta(80, 240, 800 * i / n, 64, c); }
#else
#include <time.h>
#define BASE_L ""
#define SALIDA "h2.txt"
static uint64_t ahora(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000ull + t.tv_nsec; }
static void pantalla(void) {}
static void barra(int i, int n, uint32_t c) {}
#endif
static char linea[200000];
#define REPS 6
int main(void) {
    pantalla(); FILE *o = fopen(SALIDA, "w"), *f = fopen(BASE_L "datos.bin", "rb"); if (!o || !f) { barra(1, 1, 0xff0000ff); return 1; } setvbuf(o, 0, _IOLBF, 512);
    uint32_t n[2]; fread(n, 4, 2, f); uint32_t *rel = malloc(4 * n[0]); fread(rel, 4, n[0], f); nids = n[1]; fread(ids, 4, nids, f); size_t k = fread(g_img, 1, sizeof g_img, f); fclose(f);
    for (uint32_t i = 0; i < n[0]; i++) M32(g_img + rel[i]) = D(M32(g_img + rel[i])); free(rel);
    snap = malloc(Z2 + N2 - Z1); memcpy(snap, (void *)D(Z1), Z2 + N2 - Z1); find_ini();
#ifdef __vita__
    fprintf(o, "RELOJ cpu %d bus %d gpu %d xbar %d\n", scePowerGetArmClockFrequency(), scePowerGetBusClockFrequency(), scePowerGetGpuClockFrequency(), scePowerGetGpuXbarClockFrequency());
#endif
    uint64_t t0 = ahora(); for (int i = 0; i < 2000; i++) ahora(); uint64_t coste = (ahora() - t0) / 2000; fprintf(o, "DATOS %u COSTE_RELOJ %u ns\n", (unsigned)k, (unsigned)coste);
    { /* cuanto cuesta el propio motor simulado */
        seed = 5; g_modo = 2; g_traza = 0; prepara(0); uint64_t a = ahora(), b, c, d; for (int i = 0; i < 400; i++) varref(OBJ(3), 100000 + i); b = ahora(); for (int k = 0; k < 10; k++) for (int i = 0; i < 400; i++) varref(OBJ(3), 100000 + i); c = ahora();
        uint32_t s = STK + 0x8000; M32(s + 12) = STK + 0x9000; M32(s + 16) = 0; for (int i = 0; i < 4000; i++) { M32(s + 20) = i; hook_c(0x1b236b0, s, 0, 0); } d = ahora();
        fprintf(o, "MOTOR variable_nueva %u variable %u integrada %u ns\n", (unsigned)((b - a) / 400), (unsigned)((c - b) / 4000), (unsigned)((d - c) / 4000)); }
    f = fopen(BASE_L "casos.txt", "r"); int total = 0, li = 0, mal = 0; while (fgets(linea, sizeof linea, f)) total++; rewind(f);
    const uint32_t esp = STK + STK_SZ - 0x400;
    while (fgets(linea, sizeof linea, f)) {
        char nm[128], *p = linea; int q = 0; sscanf(p, "%127s%n", nm, &q); p += q;
        uint32_t va = strtoul(p, &p, 10); int script = strtol(p, &p, 10), sd = strtol(p, &p, 10); uint64_t ht = strtoull(p, &p, 10), ha = strtoull(p, &p, 10); int nt = strtol(p, &p, 10); unsigned po = strtoul(p, &p, 10), pt = strtoul(p, &p, 10);
        memset(prof_, 0, sizeof prof_); for (int m = strtol(p, &p, 10); m > 0; m--) { int s = strtol(p, &p, 10); prof_[s] = strtol(p, &p, 10); }
        seed = mix(sd * 1000003ull + va); cur_va = va; g_modo = sd % 4 == 1 ? 1 : sd % 4 == 0 ? 0 : 2; ajena = 0;
        g_traza = 1; prepara(script); if (!setjmp(jb)) x_dispatch(va, esp, 0, 0);
        int bien = !why && trn == ht && ntr == nt && huella(script) == ha; int w = why, nn = ntr, dt = trn != ht;
        static volatile uint64_t suma, mejor; suma = 0; mejor = ~0ull; static volatile int r; static volatile uint64_t cal; static volatile int ncal, lcal, vcal; cal = 0; ncal = lcal = vcal = 0;
        if (!w) { g_traza = 0; for (r = 0; r < REPS; r++) { prepara(script); static volatile uint64_t a; a = ahora(); if (!setjmp(jb)) x_dispatch(va, esp, 0, 0); uint64_t d = ahora() - a; suma += d; if (d < mejor) mejor = d;
            if (r == 0 && !why) { static volatile int v; for (v = 0; v < 4; v++) { cnt = 0; ntr = 0; why = 0; nvar = 0; a = ahora(); if (!setjmp(jb)) x_dispatch(va, esp, 0, 0); d = ahora() - a; if (!why && v) { cal += d; ncal++; lcal += ntr; vcal += nvar; } } } } }
        fprintf(o, "%s %s semilla %d fin %d ajena %x llamadas %d/%d traza %d media %llu min %llu pc_orig %u pc_trad %u seguida %llu ll %d var %d\n", bien ? "IGUAL" : "DISTINTO", nm, sd, w, (unsigned)ajena, nn, nt, dt, (unsigned long long)suma / REPS, (unsigned long long)mejor, po, pt, (unsigned long long)(ncal ? cal / ncal : 0), ncal ? lcal / ncal : 0, ncal ? vcal / ncal : 0);
        mal += !bien; barra(++li, total, 0xffffa040); }
#ifdef __vita__
    fprintf(o, "RELOJ_FIN cpu %d\n", scePowerGetArmClockFrequency());
#endif
    fprintf(o, "FIN casos %d distintos %d\n", li, mal); fclose(o); barra(1, 1, mal ? 0xff0000ff : 0xff40c040);
#ifdef __vita__
    for (;;) sceKernelDelayThread(100000);
#endif
    return 0; }

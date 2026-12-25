/* Banco de pruebas: ejecuta cada funcion original (x86 nativo) y su traduccion a C sobre la misma memoria, la misma pila y el
 * mismo motor simulado, y compara memoria final, valor devuelto y registro de llamadas al motor.
 * Linux de 32 bits (WSL): gcc -m32 -no-pie. Codigo propio; carga el .exe de la copia del usuario en tiempo de ejecucion.
 * Uso: banco juego.exe raices.txt semilla_ini semilla_fin parte partes [funcion] */
#define _GNU_SOURCE
#include "x86rt.h"
#include <asm/ldt.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>

#define IMG 0x400000u
#define DATA 0x2051000u
#define ARENA 0x4000000u
#define STK 0x5000000u
static uint32_t img_end; static uint8_t *res_img, *res_ar;
#include "motor_falso.h"

/* ---- puentes entre x86 original y C */
uint32_t b_host, b_va, b_ecx, b_edx, b_s;
__asm__(".globl common_stub\ncommon_stub:\n pop b_va\n mov %ecx,b_ecx\n mov %edx,b_edx\n mov %esp,b_s\n push %ebp\n mov %esp,%ebp\n and $-16,%esp\n"
        " push b_edx\n push b_ecx\n push b_s\n push b_va\n call hook_c\n mov %ebp,%esp\n pop %ebp\n pop %ecx\n add g_pop,%esp\n cmpl $0,g_retfp\n je 1f\n fldl g_st0\n1: jmp *%ecx\n"
        ".globl call_x86\ncall_x86:\n push %ebx\n push %esi\n push %edi\n push %ebp\n mov 20(%esp),%eax\n mov 28(%esp),%ecx\n mov 32(%esp),%edx\n mov 24(%esp),%ebx\n mov %esp,b_host\n"
        " movl $2f,(%ebx)\n movups g_x0,%xmm0\n mov %ebx,%esp\n xor %ebx,%ebx\n xor %esi,%esi\n xor %edi,%edi\n xor %ebp,%ebp\n jmp *%eax\n2: mov %esp,g_esp\n movups %xmm0,g_x0\n mov b_host,%esp\n pop %ebp\n pop %edi\n pop %esi\n pop %ebx\n ret\n");
uint64_t call_x86(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx); extern char common_stub[];
static struct { uint32_t va; uint32_t n; } otras[256]; static int ajena; /* funciones de Windows usadas sin version propia */
static uint64_t callo(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx) {
    uint64_t r = call_x86(va, esp, ecx, edx); uint16_t sw; __asm__("fnstsw %0" : "=a"(sw));
    if (sw >> 11 & 7) __asm__("fstpl %0" : "=m"(g_st0)); return r; }
uint64_t x_extern(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx) {
    if (find(va)) { uint64_t r = hook_c(va, esp, ecx, edx); g_esp = esp + 4 + g_pop; return r; }
    uint64_t r; if (crt_c(va, esp, ecx, edx, &r)) { g_esp = esp + 4 + g_pop; return r; }
    ajena = 1; for (int i = 0; i < 256; i++) if (!otras[i].va || otras[i].va == va) { otras[i].va = va; otras[i].n++; break; }
    return callo(va, esp, ecx, edx); }
uint64_t x_dispatch(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx) {
    if (va >= HOOKS && va < HOOKS + 0x1000) { uint64_t r = hook_c(va, esp, ecx, edx); g_esp = esp + 4 + g_pop; return r; }
    int lo = 0, hi = x_ntab - 1; while (lo <= hi) { int m = (lo + hi) / 2; if (x_tab[m].va == va) return x_tab[m].f(esp, ecx, edx); if (x_tab[m].va < va) lo = m + 1; else hi = m - 1; }
    return x_extern(va, esp, ecx, edx); }
void x_trap(uint32_t va) { why = 3; siglongjmp(jb, 1); }
uint8_t g_hit[4096]; int g_mut = -1; /* errores a proposito (mutantes.py) */
static uint32_t fr[6]; static volatile int nfr;
static uint32_t fault, fret, feip, feax;
static void onsig(int s, siginfo_t *i, void *u) { fault = (uint32_t)i->si_addr; { uint32_t e_ = ((ucontext_t *)u)->uc_mcontext.gregs[REG_ESP]; fret = 0; for (int q_ = -4; q_ < 400 && e_ + 4 * q_ >= STK && e_ + 4 * q_ < STK + STK_SZ - 16 && nfr < 6; q_++) { uint32_t w_ = M32(e_ + 4 * q_); if (w_ > 0x401000 && w_ < 0x1db9000) fr[nfr++] = w_; } } feip = ((ucontext_t *)u)->uc_mcontext.gregs[REG_EIP]; feax = ((ucontext_t *)u)->uc_mcontext.gregs[REG_EAX]; why = s == SIGVTALRM ? 6 : s == SIGFPE ? 7 : 2; siglongjmp(jb, 1); }
static void timer(int ms) { struct itimerval t = {{0, 0}, {0, ms * 1000}}; setitimer(ITIMER_VIRTUAL, &t, 0); }
static void patch(uint32_t at, uint32_t va) { uint8_t *p = (void *)at; p[0] = 0x68; memcpy(p + 1, &va, 4); p[5] = 0xe9; uint32_t d = (uint32_t)common_stub - (at + 10); memcpy(p + 6, &d, 4); }

/* +8 de un RValue solo tiene significado en punteros (tipo 3): fuera de ahi es basura de pila copiada */
typedef struct { uint32_t ret, key; uint8_t antes, n; } sitio; static sitio ST[4096]; static int nst;
static long nrell;
static uint32_t difiere(const uint8_t *a, uint32_t b, uint32_t n) {
    for (uint32_t i = 0; i + 4 <= n; i += 4) { uint32_t x = *(uint32_t *)(a + i), y = M32(b + i); if (x == y) continue;
        if ((i & 7) == 0 && i + 8 <= n) { uint32_t k1 = *(uint32_t *)(a + i + 4), k2 = M32(b + i + 4); if (k1 == k2 && (k1 <= 2 || k1 == 5 || k1 == 7 || k1 == 13)) { nrell++; continue; } }
        return b + i; }
    return 0; }

int main(int c, char **v) {
    setvbuf(stdout, 0, _IOLBF, 0); FILE *f = fopen(v[1], "rb"); fseek(f, 0, 2); long n = ftell(f); rewind(f); uint8_t *x = malloc(n); if (fread(x, 1, n, f) != (size_t)n) return 1; fclose(f);
    uint32_t pe = *(uint32_t *)(x + 0x3c), sz = *(uint32_t *)(x + pe + 24 + 56); img_end = IMG + sz;
#define MAP(a, s) if (mmap((void *)(a), s, 7, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) != (void *)(a)) { perror("mmap"); return 1; }
    MAP(IMG, sz) MAP(HOOKS, 0x1000) MAP(ARENA, ARENA_SZ) MAP(STK, STK_SZ)
    int ns = *(uint16_t *)(x + pe + 6); uint8_t *sh = x + pe + 24 + *(uint16_t *)(x + pe + 20);
    for (int i = 0; i < ns; i++, sh += 40) memcpy((void *)(IMG + *(uint32_t *)(sh + 12)), x + *(uint32_t *)(sh + 20), *(uint32_t *)(sh + 16));
    for (int i = 0; i < NH; i++) patch(H[i].va, H[i].va); for (int i = 0; i < 256; i++) patch(HOOKS + 16 * i, HOOKS + 16 * i);
    snap = malloc(img_end - DATA); memcpy(snap, (void *)DATA, img_end - DATA); res_img = malloc(img_end - DATA); res_ar = malloc(ARENA_SZ);
    char cf[64]; snprintf(cf, 64, "cov_%s.bin", v[5]); FILE *cv = fopen(cf, "w+b"); if (ftruncate(fileno(cv), 0x1900000)) return 1; g_cov = mmap(0, 0x1900000, 3, MAP_SHARED, fileno(cv), 0);
    struct user_desc ud = {.entry_number = -1, .base_addr = (uint32_t)g_fs, .limit = 0xfffff, .seg_32bit = 1, .limit_in_pages = 1, .useable = 1};
    if (syscall(SYS_set_thread_area, &ud)) { perror("tls"); return 1; } __asm__("mov %w0,%%fs" ::"r"(ud.entry_number * 8 + 3));
    stack_t ss = {.ss_sp = malloc(65536), .ss_size = 65536}; sigaltstack(&ss, 0); struct sigaction sa = {.sa_sigaction = onsig, .sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER};
    int sg[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGTRAP, SIGVTALRM}; for (int i = 0; i < 6; i++) sigaction(sg[i], &sa, 0);
    { FILE *h = fopen("ids.txt", "r"); while (h && nids < 8192 && fscanf(h, "%x", &ids[nids]) == 1) nids++; }
    if (getenv("MUT")) g_mut = atoi(getenv("MUT"));
    find_ini();
    int s0 = atoi(v[3]), s1 = atoi(v[4]), part = atoi(v[5]), parts = atoi(v[6]), ok = 0, bad = 0, tmo = 0, fin[8] = {0}, li = 0, nf = 0, nfin = 0; char l[256]; f = fopen(v[2], "r"); long calls = 0;
    while (fgets(l, 256, f)) {
        if (li++ % parts != part) continue; uint32_t va; char nm[200]; if (sscanf(l, "%x %199s", &va, nm) != 2) continue; if (c > 7 && strcmp(v[7], nm)) continue;
        int script = !strncmp(nm, "gml_Script_", 11), shown = 0, comp = 0; nf++;
        memset(prof_, 0, sizeof prof_); memset(giros, 0, sizeof giros); nst = 0; memset(g_hit, 0, sizeof g_hit); /* cada funcion aprende sola: resultado repetible */
        for (int sd = s0; sd < s1; sd++) {
            int intento = 0; 
        otra:
            seed = mix(sd * 1000003ull + va); cur_va = va; g_modo = sd % 4 == 1 ? 1 : sd % 4 == 0 ? 0 : 2; uint64_t r1 = 0, r2 = 0, t1; int w1, n1; uint32_t e1 = 0, e2 = 0, f1, b1; uint32_t esp = STK + STK_SZ - 0x400;
            static rec T1[20000], T2[20000]; static volatile uint64_t vr; static volatile uint32_t ve;
            prepara(script); T = T1; fault = 0; vr = 0; ve = 0; nfr = 0; timer(150); if (!sigsetjmp(jb, 1)) { vr = callo(va, esp, 0, 0); ve = g_esp; } timer(0); r1 = vr; e1 = ve; w1 = why; n1 = ntr; t1 = trz; f1 = fault; b1 = brk_; uint32_t fs1 = g_fs[0], ip1 = feip, fr1[6]; memcpy(fr1, fr, sizeof fr1);
            if (w1 == 1 && strstr(errtxt, "not an array") && intento++ < 200) { /* aprender por punto de fallo: probar las ultimas variables leidas */
                sitio *q = 0; for (int i = 0; i < nst; i++) if (ST[i].ret == errret) q = &ST[i];
                if (!q && nst < 4096) { q = &ST[nst++]; memset(q, 0, sizeof *q); q->ret = errret; }
                if (q && q->n < 12) { if (q->key) prof_[kslot(q->key)] = q->antes;
                    int vistos = 0; uint32_t kk[16]; int lv[16]; for (int j = nrg - 1; j >= 0 && j > nrg - 60 && vistos <= q->n; j--) { reg *g = &RG[j & 8191]; int rep = 0; for (int m = 0; m < vistos; m++) rep |= kk[m] == g->key && lv[m] == g->lv; if (!rep && vistos < 16) { kk[vistos] = g->key; lv[vistos++] = g->lv; } }
                    if (vistos > q->n) { uint32_t z = kslot(kk[q->n]); q->key = kk[q->n]; q->antes = prof_[z]; if (lv[q->n] < 3) prof_[z] = lv[q->n] + 1; q->n++; goto otra; }
                    q->key = 0; q->n = 12; } }
            else if (w1 == 1 && errkey && errarr && intento++ < 200 && giros[kslot(errkey)] < 3) { prof_[kslot(errkey)] = errlv; giros[kslot(errkey)]++; goto otra; }
            memcpy(res_img, (void *)Z1, N1); memcpy(res_img + (Z2 - DATA), (void *)Z2, N2); memcpy(res_ar, (void *)ARENA, brk_ - ARENA); uint32_t rk1 = M32(esp + 0x10c); uint64_t rv1 = M64(esp + 0x100);
            prepara(script); T = T2; ajena = 0; fault = 0; vr = 0; ve = 0; timer(600); if (!sigsetjmp(jb, 1)) { vr = x_dispatch(va, esp, 0, 0); ve = g_esp; } timer(0); r2 = vr; e2 = ve;
            if (w1 == 6 || why == 6) { printf("TMO %s semilla %d orig %d trad %d llamadas %d/%d\n", nm, sd, w1, why, n1, ntr); tmo++; continue; }
            calls += n1; const char *q = 0; uint32_t at = 0;
            if (t1 != trz || n1 != ntr) q = "llamadas"; else if (w1 != why) q = "final"; else if (w1 == 2 && f1 != fault) q = "direccion del fallo"; else if (script && !w1 && (rk1 != M32(esp + 0x10c) || (rk1 != 1 && rv1 != M64(esp + 0x100)))) q = "resultado";
            else if (!w1 && ((uint32_t)r1 != (uint32_t)r2 && script)) q = "eax"; else if (e1 != e2) q = "esp"; else if (!w1 && (fs1 != g_fs[0] || g_fs[0] != ~0u)) q = "fs"; else if (b1 != brk_) q = "reservas";
            else if ((memcmp(res_img, (void *)Z1, N1) && (at = difiere(res_img, Z1, N1))) || (memcmp(res_img + (Z2 - DATA), (void *)Z2, N2) && (at = difiere(res_img + (Z2 - DATA), Z2, N2)))) q = "datos"; else if (memcmp(res_ar, (void *)ARENA, b1 - ARENA) && (at = difiere(res_ar, ARENA, b1 - ARENA))) q = "objetos";
            if (q) { bad++; if (shown++ < 1) { printf("DIF %s semilla %d: %s fin %d/%d llamadas %d/%d fallo %x/%x en %x\n", nm, sd, q, w1, why, n1, ntr, f1, fault, at);
                if (at) { uint8_t *o = at < ARENA ? res_img + (at - DATA) : res_ar + (at - ARENA); uint32_t k = at & 15; o -= k; printf("   orig %08x %08x %08x %08x trad %08x %08x %08x %08x\n", M32((uint32_t)o), M32((uint32_t)o + 4), M32((uint32_t)o + 8), M32((uint32_t)o + 12), M32(at - k), M32(at - k + 4), M32(at - k + 8), M32(at - k + 12)); }
                for (int i = 0; i < n1 || i < ntr; i++) if (i < 20000 && memcmp(&T1[i], &T2[i], sizeof(rec))) { printf("   #%d orig %x %llx [%x %x %x %x %x] trad %x %llx [%x %x %x %x %x]\n", i, T1[i].va, (long long)T1[i].h, T1[i].a[0], T1[i].a[1], T1[i].a[2], T1[i].a[3], T1[i].a[4], T2[i].va, (long long)T2[i].h, T2[i].a[0], T2[i].a[1], T2[i].a[2], T2[i].a[3], T2[i].a[4]); break; } } }
            else { ok++; static FILE *ex; if (!ex && getenv("EXPORTA")) { char nf_[64]; snprintf(nf_, 64, "casos_%s.txt", v[5]); ex = fopen(nf_, "w"); }
                if (ex && !w1 && !ajena) { uint64_t hh = huella(script), hn = trn, t0, t1_, mo = 0, mt = 0; int nn = ntr; g_traza = 0; struct timespec ts;
#define AHORA(x) (clock_gettime(CLOCK_MONOTONIC, &ts), x = ts.tv_sec * 1000000000ull + ts.tv_nsec)
                    for (int k = 0; k < 9; k++) { prepara(script); AHORA(t0); if (!sigsetjmp(jb, 1)) callo(va, esp, 0, 0); AHORA(t1_); mo += t1_ - t0; prepara(script); AHORA(t0); if (!sigsetjmp(jb, 1)) x_dispatch(va, esp, 0, 0); AHORA(t1_); mt += t1_ - t0; }
                    g_traza = 1; fprintf(ex, "%s %u %d %d %llu %llu %d %llu %llu", nm, va, script, sd, (long long)hn, (long long)hh, nn, (long long)mo / 9, (long long)mt / 9);
                    int np = 0; for (int i = 0; i < 1 << 20; i++) np += prof_[i] != 0; fprintf(ex, " %d", np); for (int i = 0; i < 1 << 20; i++) if (prof_[i]) fprintf(ex, " %d %d", i, prof_[i]); fputc('\n', ex); fflush(ex); } }
            if (w1 == 1) { printf("ERR %.60s\n", errtxt); if (strstr(errtxt, "not an array")) printf("ARR %s clave %x nivel %d es %d giros %d prof %d ret %x\n", nm, errkey, errlv, errarr, errkey ? giros[kslot(errkey)] : 0, errkey ? prof_[kslot(errkey)] : 0, errret); } if (w1 == 2) printf("MEM %s %x tras %x eip %x ret %x %x %x %x %x\n", nm, f1, n1 ? T1[n1 - 1].va : 0, ip1, fr1[0], fr1[1], fr1[2], fr1[3], fr1[4]); if (w1 == 6) printf("TMO %s\n", nm); fin[w1 & 7]++; if (!w1) comp = 1; } nfin += comp; for (int i = 0; i < 4096; i++) if (g_hit[i]) printf("PASA %d %s\n", i, nm);
        prepara(0); if (memcmp(snap, (void *)DATA, img_end - DATA)) { uint32_t w = DATA; int k = 0; for (; w < img_end; w += 4) { if (M32(w) != *(uint32_t *)(snap + (w - DATA))) { int esid = w == 0x2158448; for (int i = 0; i < nids; i++) esid |= ids[i] == w; if (!esid && !k++) printf("FUERA %s escribe en %x\n", nm, w); } } if (k) memcpy((void *)DATA, snap, img_end - DATA); } }
    for (int i = 0; i < 256 && otras[i].va; i++) printf("AJENA %x %u\n", otras[i].va, otras[i].n);
    printf("PARTE %d funciones %d completan %d iguales %d distintas %d tiempo %d | fin normal %d error_gm %d memoria %d trampa %d limite %d reserva %d div0 %d | llamadas %ld | rellenos %ld\n", part, nf, nfin, ok, bad, tmo, fin[0], fin[1], fin[2], fin[3], fin[4], fin[5], fin[7], calls, nrell);
    return 0; }

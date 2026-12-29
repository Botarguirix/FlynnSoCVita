#define _GNU_SOURCE
/* Arranca el juego en un proceso Linux de 32 bits con la capa propia (src/plataforma). MODO original: codigo x86 del .exe tal cual;
 * sirve para probar la capa por separado. Con -DTRADUCIDO usa el C de x86c.py. Uso: arranque juego.exe DIR_JUEGO DIR_GUARDAR FRAMES CADA */
#define _GNU_SOURCE
#include "../src/plataforma/d3d.h"
#include <asm/ldt.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <ucontext.h>
#include <unistd.h>
#define STK 0x4000000u
#define STK_SZ 0x400000u
uint32_t g_esp; double g_st0; xmm_t g_x0; uint8_t *g_cov; int g_frame; static int maxf, cada; static uint32_t peb[128];
uint32_t b_host, b_va, b_s, g_pop, b_ret; static uint32_t ult[64]; static int nult; static uint32_t veces[SYSMAX];
extern char common_stub[];
__asm__(".globl common_stub\ncommon_stub:\n pop b_va\n mov %esp,b_s\n push %ebx\n push %ebp\n mov %esp,%ebp\n and $-16,%esp\n sub $8,%esp\n push b_s\n push b_va\n call sys_c\n mov %ebp,%esp\n pop %ebp\n pop %ebx\n pop %ecx\n add g_pop,%esp\n jmp *%ecx\n"
        ".globl call_x86\ncall_x86:\n push %ebx\n push %esi\n push %edi\n push %ebp\n mov 20(%esp),%eax\n mov 24(%esp),%ebx\n mov b_host,%ecx\n push %ecx\n mov %esp,b_host\n movl $2f,(%ebx)\n mov %ebx,%esp\n jmp *%eax\n2: mov %esp,g_esp\n mov b_host,%esp\n pop %ecx\n mov %ecx,b_host\n pop %ebp\n pop %edi\n pop %esi\n pop %ebx\n ret\n");
uint32_t call_x86(uint32_t va, uint32_t esp); static int g_solo; /* SOLO=1: el codigo original queda prohibido */
uint32_t llama(uint32_t va, int n, const uint32_t *a) { uint32_t e = (b_s ? b_s : STK + STK_SZ * (hilo_actual() + 1) - 0x1000) - 0x400 - 4 * n; e &= ~15u; memcpy(P(e + 4), a, 4 * n); uint32_t s = b_s, r;
#ifdef TRADUCIDO
    if (g_solo) { uint64_t x_dispatch(uint32_t, uint32_t, uint32_t, uint32_t); M32(e) = 0x7e7e7e7e; r = x_dispatch(va, e, 0, 0); b_s = s; return r; }
#endif
    r = call_x86(va, e); b_s = s; return r; }

#ifdef TRADUCIDO
#include "puente.h"
#endif
/* cada tarea tiene su pila, su zona TLS y su segmento fs */
static uint32_t tls0, tls1, tls2, ctx_[16][3];
void hilo_guarda(int i) { ctx_[i][0] = b_host; ctx_[i][1] = b_s; }
static uint32_t fsb[16][64]; void hilo_pon(int i) { b_host = ctx_[i][0]; b_s = ctx_[i][1];
#ifdef TRADUCIDO
    g_fsp = fsb[i];
#endif
}
void hilo_prepara(int i) { static uint32_t tv[16][4]; uint32_t *f = fsb[i], b = STK + STK_SZ * i; memset(f, 0, 256); if (tls0) { uint8_t *t = calloc(1, tls1 + tls2 + 64); memcpy(t, P(tls0), tls1); tv[i][0] = U(t); }
    f[0] = ~0u; f[1] = b + STK_SZ; f[2] = b; f[6] = U(f); f[9] = 4 * (i + 1); f[11] = U(tv[i]); f[12] = U(peb); ctx_[i][0] = ctx_[i][1] = 0;
    struct user_desc ud = {.entry_number = i ? -1 : -1, .base_addr = U(f), .limit = 0xfffff, .seg_32bit = 1, .limit_in_pages = 1, .useable = 1}; if (syscall(SYS_set_thread_area, &ud)) { perror("tls"); exit(1); } __asm__("mov %w0,%%fs" ::"r"(ud.entry_number * 8 + 3));
    stack_t ss = {.ss_sp = malloc(65536), .ss_size = 65536}; sigaltstack(&ss, 0); uint16_t cw = 0x27f; __asm__("fldcw %0" ::"m"(cw)); }
uint32_t hilo_corre(int i, uint32_t f, uint32_t p) { return llama(f, 1, &p); }
static void rastro(uint32_t esp) { printf("pila:"); int k = 0; for (uint32_t p = esp, fin = ((esp - STK) / STK_SZ + 1) * STK_SZ + STK; p < fin && k < 24; p += 4) { uint32_t v = M32(p); if (v > 0x401000 && v < 0x1db9000 && (M8(v - 5) == 0xe8 || (M8(v - 6) == 0xff && M8(v - 5) == 0x15) || M8(v - 2) == 0xff || M8(v - 3) == 0xff)) { printf(" %x", v); k++; } } printf("\nultimas:"); int nu = nult; for (int i = nu > 14 ? nu - 14 : 0; i < nu; i++) printf(" %s", g_sys[ult[i & 63]].name); puts(""); fflush(0); }
uint64_t sys_c(uint32_t va, uint32_t s) { uint32_t i = (va - SYS0) / 16; if (i >= (uint32_t)g_nsys) { printf("llamada rara %x\n", va); rastro(s); exit(5); } ult[nult++ & 63] = i; veces[i]++; sysent *e = &g_sys[i];
    if (e->n < -1) { printf("SIN HACER: %s ret %x args %x %x %x %x\n", e->name, M32(s), M32(s + 4), M32(s + 8), M32(s + 12), M32(s + 16)); rastro(s); exit(4); } if (g_verboso > 1) printf("%s(%x,%x,%x) ret %x\n", e->name, M32(s + 4), M32(s + 8), M32(s + 12), M32(s)); uint32_t sv = b_s; uint64_t r = e->f(P(s + 4)); b_s = sv; g_pop = e->n > 0 ? 4 * e->n : 0; return r; }
static void rastro_c(uint32_t eip, uint32_t esp) { extern char __executable_start, etext; uint32_t a = U(&__executable_start), b = U(&etext); static uint32_t v[16384]; int fd = open("/proc/self/mem", O_RDONLY), n = 0, r; while (n < 65536 && (r = pread64(fd, (char *)v + n, 1024, (uint64_t)esp + n)) > 0) n += r;
    char t[1200]; int l = sprintf(t, "PILAC %x", eip); for (int i = 0, k = 0; i < n / 4 && k < 100; i++) if (v[i] > a && v[i] < b) l += sprintf(t + l, " %x", v[i]), k++; t[l++] = '\n'; write(1, t, l); }
#ifdef TRADUCIDO
static int marca(ucontext_t *c);
#else
#define marca(c) 0
#endif
static void onsig(int sg, siginfo_t *i, void *u) { ucontext_t *c = u; if (sg == SIGTRAP && marca(c)) return; uint32_t e = c->uc_mcontext.gregs[REG_ESP]; printf("SENAL %d dir %p eip %x eax %x ecx %x edx %x esi %x frame %d\n", sg, i->si_addr, (uint32_t)c->uc_mcontext.gregs[REG_EIP], (uint32_t)c->uc_mcontext.gregs[REG_EAX], (uint32_t)c->uc_mcontext.gregs[REG_ECX], (uint32_t)c->uc_mcontext.gregs[REG_EDX], (uint32_t)c->uc_mcontext.gregs[REG_ESI], g_frame); printf("tarea %d\n", hilo_actual()); if (e >= STK && e < STK + STK_SZ * 16) rastro(e); else rastro_c(c->uc_mcontext.gregs[REG_EIP], e); fflush(0); _exit(3); }
/* tiempo real por frame, sin contar el dibujo del PC ni el guardado de imagenes; cada 100 frames: media, mediana, maximo y llamadas de dibujo */
#include <time.h>
uint64_t g_ns_pinta; uint32_t g_ndib; static uint64_t ahora(void) { struct timespec t; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t); return t.tv_sec * 1000000000ull + t.tv_nsec; }
static int cmp(const void *a, const void *b) { return *(float *)a < *(float *)b ? -1 : 1; }
static void mide(void) { static uint64_t t0; static float v[100]; static int k; static double su; uint64_t t = ahora(); if (t0) { v[k++] = (t - t0 - g_ns_pinta) / 1e6f; su += v[k - 1]; static int todos = -1; if (todos < 0) todos = !!getenv("TODOS"); if (todos) printf("F %d %.3f\n", g_frame, v[k - 1]); } g_ns_pinta = 0; t0 = t; if (k == 100) { qsort(v, 100, 4, cmp); printf("TIEMPO hasta %d: media %.2f mediana %.2f p95 %.2f max %.2f ms, dibujos %u por frame\n", g_frame, su / 100, v[50], v[95], v[99], g_ndib / 100); k = 0; su = 0; g_ndib = 0; } }
/* PERFIL=frame: desde ese frame toma muestras de donde esta el programa y cuenta las llamadas al sistema */
#include <sys/time.h>
#include <pthread.h>
static uint32_t *mues, *mpil, fondo; static volatile int nmu; /* mpil: ademas, la cadena de llamadas de la tarea principal (PERFILP=1) */ static void onprof(int sg, siginfo_t *i, void *u) { ucontext_t *c = u; if (nmu < 400000) { mues[2 * nmu] = c->uc_mcontext.gregs[REG_EIP]; mues[2 * nmu + 1] = hilo_actual(); if (mpil && !hilo_actual()) { extern char etext; uint32_t *s = (uint32_t *)c->uc_mcontext.gregs[REG_ESP], *q = mpil + 256 * (nmu % 20000); int k = 0; for (int j = 0; j < 3000 && k < 255 && (uint32_t)(s + j) < fondo; j++) if (s[j] - 0x10000000u < U(&etext) - 0x10000000u) q[k++] = s[j]; q[k] = 0; } nmu++; } }
static void perfil(void) { static int f0 = -1; if (f0 < 0) f0 = getenv("PERFIL") ? atoi(getenv("PERFIL")) : 1 << 30; if (g_frame == f0) { mues = malloc(3200000); if (getenv("PERFILP")) { mpil = calloc(20000, 1024); pthread_attr_t a; void *b; size_t n; pthread_getattr_np(pthread_self(), &a); pthread_attr_getstack(&a, &b, &n); fondo = (uint32_t)b + n; } memset(veces, 0, sizeof veces); struct sigaction sa = {.sa_sigaction = onprof, .sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESTART}; sigaction(SIGALRM, &sa, 0); struct itimerval t = {{0, 199}, {0, 199}}; setitimer(ITIMER_REAL, &t, 0); }
    if (g_frame == maxf && f0 < maxf) { struct itimerval t = {{0, 0}, {0, 0}}; setitimer(ITIMER_REAL, &t, 0); FILE *f = fopen("perfil.txt", "w"); for (int i = 0; i < nmu; i++) fprintf(f, "%x %x\n", mues[2 * i], mues[2 * i + 1]); fclose(f); if (mpil) { f = fopen("pilas.txt", "w"); for (int i = 0; i < nmu && i < 20000; i++) if (!mues[2 * i + 1]) { fprintf(f, "%x", mues[2 * i]); for (uint32_t *q = mpil + 256 * i; *q; q++) fprintf(f, " %x", *q); fputc('\n', f); } fclose(f); } for (int i = 0; i < g_nsys; i++) if (veces[i] > (uint32_t)(maxf - f0) / 2) printf("LLAMADAS %s %.1f por frame\n", g_sys[i].name, veces[i] / (double)(maxf - f0)); } }
/* VIGILA=1: apunta que funcion toca primero cada pagina de las reservas de 4 MB o mas */
static struct { uint32_t p, n; int id; } zv[64]; static int nzv; static struct { uint32_t eip; int z; uint32_t n, off, fin; } zq[4096]; static int nzq;
static void vig_segv(int sg, siginfo_t *i, void *u) { ucontext_t *c = u; uint32_t d = U(i->si_addr);
    for (int k = 0; k < nzv; k++) if (d >= zv[k].p && d < zv[k].p + zv[k].n) { uint32_t e = c->uc_mcontext.gregs[REG_EIP]; int q = 0; while (q < nzq && (zq[q].eip != e || zq[q].z != k)) q++; if (q == nzq && nzq < 4095) { zq[q].eip = e; zq[q].z = k; zq[q].off = d - zv[k].p; nzq++; } if (getenv("VIGPILA") && k == atoi(getenv("VIGPILA")) && zq[q].n < 6) { printf("PILAZ "); fflush(0); rastro_c(e, c->uc_mcontext.gregs[REG_ESP]); } zq[q].n++; if (d - zv[k].p > zq[q].fin) zq[q].fin = d - zv[k].p; mprotect(P(d & ~4095u), 4096, 3); return; } onsig(sg, i, u); }
static void vigila(int que, void *v, uint32_t n) { if (que == 0) { if (nzv == 64) return; n = (n + 4096 + 4095) & ~4095u; uint32_t p = U(mmap(0, n, 3, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0)); M32(p + 4096 - 16) = n - 4096; printf("RESERVA %d %u bytes frame %d tarea %d\n", nzv, n - 4096, g_frame, hilo_actual()); rastro_c(0, U(&p)); zv[nzv].p = p + 4096; zv[nzv].n = n - 4096; mprotect(P(p + 4096), n - 4096, 0); nzv++; *(void **)v = P(p + 4096); }
    else for (int k = 0; k < nzv; k++) mprotect(P(zv[k].p), zv[k].n, que == 1 ? 3 : 0); }
static void vigila_fin(void) { for (int q = 0; q < nzq; q++) printf("TOCA %d eip %x veces %u desde %x hasta %x\n", zq[q].z, zq[q].eip, zq[q].n, zq[q].off, zq[q].fin); }
#ifdef TRADUCIDO /* USADAS=frame: en cuantos frames se usa cada funcion traducida, desde ese frame -> usadas.txt (para juntarlas en la memoria de la consola).
 * Pone una marca al principio de cada una; al pasar por ella se quita y se apunta, y en cada frame se vuelve a poner. */
#include <sys/mman.h>
static uint8_t *mr_o; static uint32_t *mr_n, *mr_i, mr_a, mr_b; static int mr_on;
static int marca(ucontext_t *c) { uint32_t e = (uint32_t)c->uc_mcontext.gregs[REG_EIP] - 1; if (!mr_on || e < mr_a || e >= mr_b || !mr_i[e - mr_a]) return 0; int k = mr_i[e - mr_a] - 1; if (*(uint8_t *)e == 0xcc) { *(uint8_t *)e = mr_o[k]; mr_n[k]++; } c->uc_mcontext.gregs[REG_EIP] = e; return 1; }
static void usadas(void) { static int d = -2; if (d == -2) d = getenv("USADAS") ? atoi(getenv("USADAS")) : -1; if (d < 0 || g_frame < d) return;
    if (!mr_on) { mr_on = 1; mr_a = ~0u; for (int i = 0; i < x_ntab; i++) { uint32_t q = U(x_tab[i].f); if (q < mr_a) mr_a = q; if (q >= mr_b) mr_b = q + 1; } mr_o = calloc(x_ntab, 1); mr_n = calloc(x_ntab, 4); mr_i = calloc(mr_b - mr_a, 4); for (int i = 0; i < x_ntab; i++) { uint32_t q = U(x_tab[i].f); mr_i[q - mr_a] = i + 1; mr_o[i] = *(uint8_t *)q; } if (mprotect((void *)(mr_a & ~4095u), (mr_b - (mr_a & ~4095u) + 4095) & ~4095u, 7)) perror("marcas"); }
    if (g_frame >= maxf - 1) { FILE *f = fopen("usadas.txt", "w"); for (int i = 0; i < x_ntab; i++) if (mr_n[i]) fprintf(f, "%u %x\n", mr_n[i], x_tab[i].va); fclose(f); return; }
    for (int i = 0; i < x_ntab; i++) if (mr_i[U(x_tab[i].f) - mr_a] == i + 1) *(uint8_t *)x_tab[i].f = 0xcc; }
#else
#define usadas()
#endif
void ordena(const char *); int recorrido(const char *); int g_foto, g_foto_va; struct toque g_toque; uint64_t reloj_us(void) { return ahora() / 1000; }
void al_presentar(const uint32_t *px, int w, int h) {
    if (getenv("ORDEN")) ordena(getenv("ORDEN"));
    mide(); usadas(); g_mando.botones = 0; g_mando.lt = g_mando.rt = 0; pulsa(getenv("PULSA")); if (recorrido(getenv("TOUR")) == 2) maxf = g_frame; { void mods_frame(void), mods_ini(void); static int u; if (!u++) { void creditos_ini(void); if (getenv("MODS")) mods_ini(); if (!getenv("SINCRE")) creditos_ini(); } mods_frame(); } perfil(); { extern uint64_t g_huella; static FILE *hf; if (!hf) hf = fopen("huella.txt", "w"); fprintf(hf, "%d %016llx\n", g_frame, g_huella); g_huella = 0; if (g_frame % 50 == 0) fflush(hf); } uint64_t t1 = ahora(); if (g_frame % cada == 0 || g_foto) { char n[64]; sprintf(n, g_foto ? "s%03d.ppm" : "f%05d.ppm", g_foto ? g_foto - 1 : g_frame); g_foto = 0; FILE *f = fopen(n, "wb"); fprintf(f, "P6 %d %d 255\n", w, h); uint8_t *b = malloc(w * h * 3); for (int i = 0; i < w * h; i++) memcpy(b + 3 * i, px + i, 3); fwrite(b, 3, w * h, f); free(b); fclose(f); } g_ns_pinta += ahora() - t1; extern int g_pinta; int pr = (g_frame + 1) % cada; g_pinta = getenv("TODO") || g_foto_va || pr == 0 || pr > cada - 2; /* el anterior tambien, por las superficies que se arrastran */
    if (g_frame >= maxf) { fflush(0); printf("FIN en frame %d\n", g_frame); if (g_vigila) vigila_fin();
#ifdef TRADUCIDO
        traduce_fin();
#endif
        fflush(0); _exit(0); } }
int main(int c, char **v) {
    setvbuf(stdout, 0, _IOLBF, 0); if (getenv("VER")) g_verboso = atoi(getenv("VER")); snprintf(g_dir_juego, 256, "%s", v[2]); snprintf(g_dir_guardar, 256, "%s", v[3]); maxf = atoi(v[4]); cada = atoi(v[5]);
    FILE *f = fopen(v[1], "rb"); fseek(f, 0, 2); long n = ftell(f); rewind(f); uint8_t *x = malloc(n); if (fread(x, 1, n, f) != (size_t)n) return 1; fclose(f);
    uint32_t pe = M32(x + 0x3c), sz = M32(x + pe + 80);
#define MAP(a, s) if (mmap(P(a), s, 7, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) != P(a)) { perror("mmap"); return 1; }
    MAP(0x400000, sz) MAP(SYS0, 0x4000) MAP(STK, STK_SZ * 16) int ns = M16(x + pe + 6); uint8_t *sh = x + pe + 24 + M16(x + pe + 20); memcpy(P(0x400000), x, 0x400); for (int i = 0; i < ns; i++, sh += 40) memcpy(P(0x400000 + M32(sh + 12)), x + M32(sh + 20), M32(sh + 16));
    win32_ini(); d3d_ini();
    /* importaciones; las que faltan quedan apuntadas con su nombre y paran si se usan */
    for (uint32_t d = 0x400000 + M32(x + pe + 24 + 96 + 8); M32(d + 12); d += 20) for (uint32_t k = 0, t; (t = M32(0x400000 + (M32(d) ? M32(d) : M32(d + 16)) + 4 * k)); k++) { char nb[80]; if (t >> 31) sprintf(nb, "#%d", t & 0xffff); else snprintf(nb, 80, "%s", (char *)P(0x400000 + t + 2)); uint32_t a = sys_find(nb); if (!a) a = sys_reg(strdup(nb), -3, 0); M32(0x400000 + M32(d + 16) + 4 * k) = a; }
    for (int i = 0; i < SYSMAX; i++) { uint8_t *p = P(SYS0 + 16 * i); uint32_t va = SYS0 + 16 * i, r = U(common_stub) - (va + 10); p[0] = 0x68; memcpy(p + 1, &va, 4); p[5] = 0xe9; memcpy(p + 6, &r, 4); }
    uint32_t td = M32(x + pe + 24 + 96 + 72); if (td) { td += 0x400000; tls0 = M32(td); tls1 = M32(td + 4) - tls0; tls2 = M32(td + 12); M32(M32(td + 8)) = 0; }
    hilo_prepara(0); hilo_pon(0);
#ifdef TRADUCIDO
    traduce_ini(); if (getenv("SOLO")) { g_solo = 1; if (mprotect(P(0x401000), 0x1db9000 - 0x401000, PROT_NONE)) perror("mprotect"); puts("codigo original bloqueado"); }
#endif
    struct sigaction sa = {.sa_sigaction = onsig, .sa_flags = SA_SIGINFO | SA_ONSTACK}; int sg[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGTRAP, SIGTERM}; for (int i = 0; i < 6; i++) sigaction(sg[i], &sa, 0);
    if (getenv("VIGILA")) { sa.sa_sigaction = vig_segv; sigaction(SIGSEGV, &sa, 0); g_vigila = vigila; }
    llama(0x400000 + M32(x + pe + 40), 0, 0); puts("la entrada ha vuelto"); return 0; }

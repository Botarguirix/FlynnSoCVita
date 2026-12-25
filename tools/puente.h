/* Convivencia en el PC de codigo traducido (C) y original (x86) en la misma ejecucion. Lo incluye arranque.c con -DTRADUCIDO.
 * - traducido -> original: x_extern carga los registros y salta; al volver los guarda.
 * - original -> traducido: el principio de cada funcion traducida se sustituye en memoria por un salto al puente.
 * TRAD=ini-fin limita que direcciones se traducen (para localizar errores). */
uint32_t g_re[8]; xmm_t g_x[8]; uint32_t *g_fsp; uint32_t r_va, r_esp, r_ret; extern uint32_t r_fp; static uint64_t n_ext, n_pue;
void salta(void); extern char puente[], desvio[];
__asm__(".globl salta\nsalta:\n push %ebx\n push %esi\n push %edi\n push %ebp\n push b_host\n mov %esp,b_host\n mov r_esp,%eax\n movl $2f,(%eax)\n"
        " movups g_x,%xmm0\n movups g_x+16,%xmm1\n movups g_x+32,%xmm2\n movups g_x+48,%xmm3\n movups g_x+64,%xmm4\n movups g_x+80,%xmm5\n movups g_x+96,%xmm6\n movups g_x+112,%xmm7\n"
        " mov g_re,%eax\n mov g_re+4,%ecx\n mov g_re+8,%edx\n mov g_re+12,%ebx\n mov g_re+20,%ebp\n mov g_re+24,%esi\n mov g_re+28,%edi\n mov r_esp,%esp\n jmp *r_va\n"
        "2: mov %eax,g_re\n mov %ecx,g_re+4\n mov %edx,g_re+8\n mov %ebx,g_re+12\n mov %ebp,g_re+20\n mov %esi,g_re+24\n mov %edi,g_re+28\n mov %esp,g_esp\n"
        " movups %xmm0,g_x\n movups %xmm1,g_x+16\n movups %xmm2,g_x+32\n movups %xmm3,g_x+48\n movups %xmm4,g_x+64\n movups %xmm5,g_x+80\n movups %xmm6,g_x+96\n movups %xmm7,g_x+112\n"
        " fxam\n fnstsw %ax\n and $0x4500,%eax\n cmp $0x4100,%eax\n je 3f\n fstpl g_st0\n3: mov b_host,%esp\n pop b_host\n pop %ebp\n pop %edi\n pop %esi\n pop %ebx\n ret\n"
        /* original -> traducido: en la pila, va de la funcion y direccion de vuelta */
        ".globl puente\npuente:\n mov %eax,g_re\n mov %ecx,g_re+4\n mov %edx,g_re+8\n mov %ebx,g_re+12\n mov %ebp,g_re+20\n mov %esi,g_re+24\n mov %edi,g_re+28\n"
        " movups %xmm0,g_x\n movups %xmm1,g_x+16\n movups %xmm2,g_x+32\n movups %xmm3,g_x+48\n movups %xmm4,g_x+64\n movups %xmm5,g_x+80\n movups %xmm6,g_x+96\n movups %xmm7,g_x+112\n"
        " pop %eax\n mov %esp,%ecx\n mov b_host,%esp\n push %ebx\n push %esi\n push %edi\n push %ebp\n mov %esp,%ebp\n and $-16,%esp\n sub $8,%esp\n push %ecx\n push %eax\n call puente_c\n mov %ebp,%esp\n pop %ebp\n pop %edi\n pop %esi\n pop %ebx\n"
        " cmpl $0,r_fp\n je 4f\n fldl g_st0\n4: movups g_x,%xmm0\n movups g_x+16,%xmm1\n movups g_x+32,%xmm2\n movups g_x+48,%xmm3\n movups g_x+64,%xmm4\n movups g_x+80,%xmm5\n movups g_x+96,%xmm6\n movups g_x+112,%xmm7\n"
        " mov g_esp,%esp\n testl $0xe8,r_fp+4\n jne 5f\n6: mov g_re,%eax\n mov g_re+4,%ecx\n mov g_re+8,%edx\n jmp *r_ret\n5: mov g_re+12,%ebx\n mov g_re+20,%ebp\n mov g_re+24,%esi\n mov g_re+28,%edi\n jmp 6b\n"
        ".globl desvio\ndesvio:\n push 12(%esp)\n push 12(%esp)\n push 12(%esp)\n push %eax\n call x_extern\n add $16,%esp\n ret\n"
        ".data\n.globl r_fp\n.align 4\nr_fp: .long 0,0\n.text\n");
static int g_solo; void x_trap(uint32_t);
#define r_dev (&r_fp)[1]
#define NH 131072
static struct { uint32_t va; int i; } th[NH]; static uint8_t *activa;
static int busca(uint32_t va) { uint32_t k = va * 2654435761u >> 15; while (th[k].va) { if (th[k].va == va) return th[k].i; k = (k + 1) & (NH - 1); } return -1; }
uint32_t *g_cuenta; static uint32_t *ext_n;
uint64_t x_extern(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx) { n_ext++; if (g_solo) { printf("FALTA la funcion %x\n", va); x_trap(va); } if (ext_n && va - 0x400000u < 0x1a00000u) ext_n[va - 0x400000u]++; g_re[1] = ecx; g_re[2] = edx; r_va = va; r_esp = esp; salta(); return RET(g_re[0], g_re[2]); }
static uint64_t sistema(uint32_t va, uint32_t esp) { uint32_t i = (va - SYS0) / 16; sysent *e = &g_sys[i]; if (i >= (uint32_t)g_nsys || e->n < -1) return x_extern(va, esp, 0, 0); ult[nult++ & 63] = i; veces[i]++; if (g_verboso > 1) printf("%s(%x,%x,%x)\n", e->name, M32(esp + 4), M32(esp + 8), M32(esp + 12)); uint32_t sv = b_s; b_s = esp; uint64_t r = e->f(P(esp + 4)); b_s = sv; g_esp = esp + 4 + (e->n > 0 ? 4 * e->n : 0); return r; }
static x_fn *sus; x_fn gancho_pon(uint32_t va, x_fn f) { if (!sus) sus = calloc(x_ntab, sizeof *sus); int i = busca(va); if (i < 0) { printf("gancho_pon: no esta %x\n", va); exit(6); } x_fn a = sus[i] ? sus[i] : x_tab[i].f; sus[i] = f; return a; }
uint64_t x_dispatch(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx) { if (va - SYS0 < 16 * SYSMAX) return sistema(va, esp); int i = busca(va); if (i >= 0 && activa[i]) { uint64_t r = (sus && sus[i] ? sus[i] : x_tab[i].f)(esp, ecx, edx); if (x_tab[i].pur >= 0) g_esp = esp + 4 + x_tab[i].pur; return r; } return x_extern(va, esp, ecx, edx); }
void puente_c(uint32_t va, uint32_t esp) { n_pue++; int i = busca(va); const x_ent *e = &x_tab[i]; uint32_t sv[8], ret = M32(esp); xmm_t sx[8]; memcpy(sv, g_re, 32); memcpy(sx, g_x, 128); uint64_t r = e->f(esp, g_re[1], g_re[2]); if (e->pur >= 0) g_esp = esp + 4 + e->pur;
    for (int k = 0; k < 8; k++) if (!(e->dev >> k & 1)) g_re[k] = sv[k]; for (int k = 0; k < 8; k++) if (!(e->dev >> (8 + k) & 1)) g_x[k] = sx[k]; g_re[0] = r; g_re[2] = r >> 32; r_ret = ret; r_fp = e->fp; r_dev = e->dev; }
static void rastro_c(uint32_t eip, uint32_t esp);
static x_jb jbs[64]; x_jb *x_jult; x_jb *x_jbuf(uint32_t va) { int i = va / 4 % 64; while (jbs[i].va && jbs[i].va != va) i = (i + 1) % 64; jbs[i].va = va; return &jbs[i]; }
static uint32_t marcas[256]; static int nmar; uint32_t x_marca(void) { marcas[nmar & 255] = b_host; return nmar++ & 255; } void x_vuelve(uint32_t m) { b_host = marcas[m]; }
void x_trap(uint32_t va) { printf("PARADA en %x frame %d tarea %d\n", va, g_frame, hilo_actual()); rastro_c(U(__builtin_return_address(0)), U(&va)); fflush(0); _exit(3); }
uint64_t x_longjmp(uint32_t esp) { x_jult = x_jbuf(M32(esp + 4)); uint32_t v = M32(esp + 8); printf("longjmp %d frame %d\n", v, g_frame); longjmp(x_jult->b, v ? v : 1); }
static void traduce_ini(void) { uint32_t a = 0, b = ~0u; if (getenv("TRAD")) sscanf(getenv("TRAD"), "%x-%x", &a, &b); uint32_t na = 1, nb = 0; if (getenv("NOTRAD")) sscanf(getenv("NOTRAD"), "%x-%x", &na, &nb); activa = calloc(1, x_ntab); if (getenv("EXTERNAS")) ext_n = calloc(0x1a00000, 4); static uint8_t *st; st = mmap(0, 16 * x_ntab, 7, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); int n = 0, corta = 0;
    for (int i = 0; i < x_ntab; i++) { uint32_t va = x_tab[i].va, k = va * 2654435761u >> 15; while (th[k].va) k = (k + 1) & (NH - 1); th[k].va = va; th[k].i = i; if (va < a || va >= b || (va >= na && va < nb)) { /* apagada: tambien las llamadas desde C van al original */ uint8_t *c = (void *)x_tab[i].f; mprotect(P(U(c) & ~4095u), 8192, 7); uint32_t r = U(desvio) - (U(c) + 10); c[0] = 0xb8; memcpy(c + 1, &va, 4); c[5] = 0xe9; memcpy(c + 6, &r, 4); continue; } activa[i] = 1;
        if (getenv("SOLO")) continue; if (i + 1 < x_ntab && x_tab[i + 1].va - va < 5) { corta++; continue; } n++; uint8_t *p = st + 16 * i, *q = P(va); uint32_t r = U(puente) - U(p + 10); p[0] = 0x68; memcpy(p + 1, &va, 4); p[5] = 0xe9; memcpy(p + 6, &r, 4); r = U(p) - (va + 5); q[0] = 0xe9; memcpy(q + 1, &r, 4); }
    printf("traducidas activas %d, sin puente por cortas %d\n", n, corta); }
static void traduce_fin(void) { printf("PASOS a original %llu, a traducido %llu\n", n_ext, n_pue); if (ext_n) { FILE *f = fopen("externas.txt", "w"); for (uint32_t i = 0; i < 0x1a00000; i++) if (ext_n[i]) fprintf(f, "%u %x\n", ext_n[i], i + 0x400000); fclose(f); } }

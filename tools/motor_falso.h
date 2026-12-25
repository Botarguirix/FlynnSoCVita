/* Motor simulado y determinista para probar y medir la logica traducida, comun al banco del PC y a la medida en la Vita.
 * Quien lo incluye define antes ARENA y STK (direcciones de 32 bits). Codigo propio. */
#pragma once
/* zonas de datos que se restauran y comparan en cada caso; el resto se comprueba al final de cada funcion */
#define Z1 0x2051000u
#define N1 0x120000u
#define Z2 0x2384000u
#define N2 0x22000u
#define HOOKS 0x3000000u
#define ARENA_SZ 0x300000u
#define STK_SZ 0x100000u
uint32_t g_fs[64]; uint32_t g_esp; double g_st0; xmm_t g_x0; uint8_t *g_cov;
static uint32_t brk_; static uint8_t *snap;
static const char *errtxt; static uint32_t errkey, errret; static int errlv, errarr; static int g_modo; static uint8_t giros[1 << 20]; static uint64_t seed; static uint32_t cnt; static uint64_t trz; static int ntr;
typedef struct { uint32_t va; uint64_t h; uint32_t a[6]; } rec;
static rec *T; static sigjmp_buf jb; static volatile int why;

static uint64_t mix(uint64_t x) { x += 0x9e3779b97f4a7c15ull; x = (x ^ x >> 30) * 0xbf58476d1ce4e5b9ull; x = (x ^ x >> 27) * 0x94d049bb133111ebull; return x ^ x >> 31; }
static uint32_t alto; /* 0: limpiar toda la arena */
static uint32_t alloc(uint32_t n) {
    if (n > 0x20000 || brk_ + n + 32 > ARENA + ARENA_SZ) { why = 5; siglongjmp(jb, 1); }
    uint32_t p = (brk_ + 15 + 16) & ~15u; M32(p - 4) = n; brk_ = p + n; if (brk_ > alto) alto = brk_; return p; }
/* valor de GameMaker inventado, siempre igual para la misma semilla */
#define MOD(h, n) ((uint32_t)((uint64_t)(uint32_t)(h) * (n) >> 32)) /* reparto sin division: en la Vita dividir es lento */
static void rv(uint32_t r, uint64_t h) {
    unsigned k = MOD(h, 100); h >>= 32; if (g_modo == 1 && k < 45) k = 94 + k % 3; else if (g_modo == 2 && k >= 94) k = 30; /* modo 1: muchos textos; 2: sin textos */ double d = 0; uint32_t kind = 0; M64(r) = 0; M32(r + 8) = 0;
    if (k < 25) d = (double)(int)MOD(h, 2); else if (k < 60) d = (double)(int)MOD(h, 14) - 2; else if (k < 68) d = (double)(int)MOD(h, 600);
    else if (k < 82) d = ((double)(int)MOD(h, 4000) - 1000) / 64.0 + 0.1; else if (k < 87) { kind = 7; M32(r) = MOD(h, 12); }
    else if (k < 94) { kind = 13; d = (double)(int)MOD(h, 2); }
    else if (k < 97) { static const char *S[] = {"", "a", "12", "Flynn", "jump"}; const char *q = S[MOD(h, 5)]; uint32_t n = strlen(q) + 1, s = alloc(n), o = alloc(12);
        memcpy((void *)s, q, n); M32(o) = s; M32(o + 4) = 1; M32(o + 8) = n - 1; M32(r) = o; M32(r + 12) = 1; return; }
    else if (k < 98) { M32(r + 12) = 5; return; }
    if (kind != 7) MD(r) = d;
    M32(r + 12) = kind; }
static uint64_t rvh(uint32_t r) {
    if (r < 0x1000) return r; uint32_t k = M32(r + 12) & 0xffffff;
    if (k == 0 || k == 13 || k == 10) return mix(M64(r) ^ k); if (k == 7) return mix(M32(r) ^ 0x700000000ull);
    if (k == 1 && M32(r)) { uint64_t h = 1; for (const char *p = (char *)M32(M32(r)); *p; p++) h = mix(h ^ (uint8_t)*p); return h; }
    return mix(k); }
/* claves (variable, funcion integrada) que el juego usa como lista: se aprenden de los errores del motor */
static uint8_t prof_[1 << 20]; 
typedef struct { uint32_t lo, hi, key; int lv; } reg; static reg RG[8192]; static int nrg;
static int g_traza = 1; static uint64_t trn; /* traza sin direcciones: igual en cualquier maquina */
/* direccion -> valor que no depende de donde este cargado */
static uint32_t canon(uint32_t x) { if (x == 0xffc00000u || x == 0xfff80000u) return x & 0x7fffffffu; /* NaN nuevo: negativo en x86, positivo en ARM */ if (x - ARENA < ARENA_SZ) return x - ARENA + 0x4000000u; if (x - STK < STK_SZ) return x - STK + 0x5000000u; if (x - D(0x1dba000u) < 0x610000u) return x - D(0x1dba000u) + 0x1dba000u; return x; }
static void regi(uint32_t lo, uint32_t n, uint32_t key, int lv) { if (!g_traza) return; RG[nrg++ & 8191] = (reg){lo, lo + n, key, lv}; }
static uint32_t kslot(uint32_t k) { return (uint32_t)(mix(k) >> 44); }
static void rvk(uint32_t r, uint64_t h, uint32_t key, int depth) {
    if (!depth) { rv(r, h); return; }
    uint32_t n = 24, o = alloc(0x90), d = alloc(n * 16); memset((void *)o, 0, 0x90); memset((void *)d, 0, n * 16);
    M32(o) = ARENA + 0x100; M32(o + 0x64) = 1; M32(o + 0x6c) = d; M32(o + 0x7c) = n; M32(o + 0x58) = 2;
    M64(r) = 0; M32(r) = o; M32(r + 8) = 0; M32(r + 12) = 2;
    regi(d, n * 16, key, prof_[kslot(key)] - depth + 1);
    if (depth > 1) n = 6, M32(o + 0x7c) = 6;
    for (uint32_t i = 0; i < n; i++) rvk(d + 16 * i, mix(h + i * 31 + 5), key, depth - 1); }
static void rvl(uint32_t r, uint64_t h, uint32_t key) { regi(r, 16, key, 0); rvk(r, h, key, prof_[kslot(key)]); }
/* objetos falsos: 64 bytes de vtable comun + tabla dispersa de variables */
#define NOBJ 8
#define OBJ(i) (ARENA + 0x1000 + (i)*0x5000)
static uint32_t nvar; static uint32_t varref(uint32_t o, uint32_t id) { nvar++;
    uint32_t t = o + 0x200, i = id * 2654435761u >> 22; int n = 0;
    while (M32(t + i * 4) && M32(M32(t + i * 4)) != id + 1) { i = (i + 1) & 1023; if (++n > 1000) { why = 5; siglongjmp(jb, 1); } }
    if (!M32(t + i * 4)) { uint32_t p = alloc(32); M32(p) = id + 1; rvk(p + 16, mix(seed ^ (uint64_t)id << 20 ^ canon(o)), id, prof_[kslot(id)]); M32(t + i * 4) = p; }
    regi(M32(t + i * 4) + 16, 16, id, 0);
    return M32(t + i * 4) + 16; }

uint32_t g_pop, g_retfp;
static void rec_(uint32_t va, uint64_t h, uint32_t s, int n) {
    if (!g_traza) { ntr++; return; }
    if (T && ntr < 20000) { rec *r = &T[ntr]; memset(r, 0, sizeof *r); r->va = va; r->h = h; for (int i = 0; i < n && i < 6; i++) r->a[i] = M32(s + 4 + 4 * i); }
    uint64_t x = va; for (int i = 0; i < n; i++) x = mix(x ^ canon(M32(s + 4 + 4 * i))); trz = trn = mix(trn ^ x ^ h); ntr++;
    if (ntr > 15000) { why = 4; siglongjmp(jb, 1); } }

typedef struct { uint32_t va; uint8_t kind, nargs, fp; } hk;
enum { NOP, ABRT, NEW, FREE_, REALLOC, NOPT4, GEN, LEGACY, GET, SET, WNEW, WNEXT, WDEL, OBJP };
static const hk H[] = {
 {0x1b37770, NEW}, {0x1b37020, NEW}, {0x1d89e09, NEW}, {0x1b379f0, FREE_}, {0x1b37040, FREE_}, {0x1b37cb0, REALLOC}, {0x1b0f7f0, FREE_},
 {0x1b33a50, NOP}, {0x1b358e0, NOP}, {0x1ba7e60, NOP}, {0x1ba7e70, NOP}, {0x1ba7e40, NOPT4}, {0x1b23440, ABRT},
 {0x1b236b0, LEGACY, 6}, {0x1b2a780, GET, 4}, {0x1b23a50, GET, 4}, {0x1b2a610, GET, 4}, {0x1b2b4d0, SET, 4}, {0x1b2b1c0, SET, 4},
 {0x1b2b260, SET, 4}, {0x1b2bd80, SET, 4}, {0x1b2bdc0, SET, 4}, {0x1b2b5d0, GET, 4}, {0x1b23b60, WNEW, 4}, {0x1b23f20, WNEXT, 3}, {0x1b23a20, WDEL, 3},
 {0x1b23af0, OBJP, 1}, {0x1b29280, GEN, 2}, {0x1b29310, GEN, 1}, {0x1b2b640, GEN, 1}, {0x1b2b7d0, GET, 4}, {0x1b2b8d0, GET, 4},
 {0x1b4c550, GEN, 1}, {0x1b4c600, GEN, 1}, {0x1b4c610, GEN, 1}, {0x1b4c630, GEN, 5}, {0x1b4c6a0, GEN, 10}, {0x1b4c750, GEN, 9}, {0x1b4c830, GEN, 1},
 {0x1b4f4e0, GEN, 3}, {0x1b546d0, GEN, 2}, {0x1b54700, GEN, 0}, {0x1b548d0, GEN, 2}, {0x1b54920, GEN, 3}, {0x1b54980, GEN, 3}, {0x1b549c0, GEN, 3},
 {0x1b549f0, GEN, 5}, {0x1b54b00, GEN, 0}, {0x1b5d420, GEN, 5}, {0x1b5f4b0, GEN, 1}, {0x1b67000, GEN, 3}, {0x1b68b10, GEN, 0}, {0x1b68b50, GEN, 1},
 {0x1b68bd0, GEN, 2}, {0x1b6e630, GEN, 0}, {0x1b5a6c0, GET, 2},
};
#define NH ((int)(sizeof H / sizeof *H))
static uint8_t hidx[1024]; /* tabla directa: indice+1 */
static void find_ini(void) { for (int i = 0; i < NH; i++) { uint32_t k = H[i].va * 2654435761u >> 22; while (hidx[k]) k = (k + 1) & 1023; hidx[k] = i + 1; } }
static const hk *find(uint32_t va) { for (uint32_t k = va * 2654435761u >> 22; hidx[k]; k = (k + 1) & 1023) if (H[hidx[k] - 1].va == va) return &H[hidx[k] - 1]; return 0; }

/* s apunta a la direccion de retorno; argumentos en s+4 */
uint64_t hook_c(uint32_t va, uint32_t s, uint32_t ecx, uint32_t edx) {
    g_pop = 0; g_retfp = 0; uint32_t a1 = M32(s + 4), a2 = M32(s + 8), a3 = M32(s + 12), a4 = M32(s + 16);
    if (va >= HOOKS && va < HOOKS + 0x1000) { uint32_t sl = (va - HOOKS) / 16; g_pop = 4; rec_(sl, a1 ^ (uint64_t)canon(ecx) << 32, s, 1); return sl == 1 || sl == 2 ? varref(ecx, a1) : 0; }
    const hk *h = find(va); uint64_t r = mix(seed ^ ++cnt * 77ull);
    switch (h->kind) {
    case NOP: return 0;
    case NOPT4: g_pop = 4; return ecx;
    case ABRT: errtxt = (char *)a1; errkey = 0; errret = M32(s); if (strstr(errtxt, "array")) for (int i = 1; i < 90 && !errkey; i++) { uint32_t w = M32(s + 4 * i); for (int j = nrg - 1; j >= 0 && j > nrg - 8000; j--) if (w >= RG[j & 8191].lo && w < RG[j & 8191].hi) { errkey = RG[j & 8191].key; errlv = RG[j & 8191].lv; errarr = (M32(w + 12) & 0xffffff) == 2; break; } }
        if (!errkey && strstr(errtxt, "array")) for (int i = 1; i < 60 && !errkey; i++) { uint32_t w = M32(s + 4 * i); if ((w & 7) || !((w >= STK && w < STK + STK_SZ - 16) || (w >= ARENA && w < brk_))) continue;
            for (int j = nrg - 1; j >= 0 && j > nrg - 4000; j--) { reg *q = &RG[j & 8191]; if (q->hi - q->lo == 16 && M64(q->lo) == M64(w) && M32(q->lo + 12) == M32(w + 12) && M64(w)) { errkey = q->key; errlv = q->lv; errarr = (M32(w + 12) & 0xffffff) == 2; break; } } } rec_(va, 0, s, 0); why = 1; siglongjmp(jb, 1);
    case NEW: { uint32_t p = alloc(a1); memset((void *)p, 0, a1); return p; }
    case FREE_: return 0;
    case REALLOC: { uint32_t p = alloc(a2); memset((void *)p, 0, a2); if (a1) memcpy((void *)p, (void *)a1, M32(a1 - 4) < a2 ? M32(a1 - 4) : a2); return p; }
    case LEGACY: { uint32_t n = M32(s + 16), id = M32(s + 20), av = M32(s + 24); uint64_t x = id; if (g_traza) for (uint32_t i = 0; i < n && i < 32; i++) x = mix(x ^ rvh(M32(av + 4 * i)));
        rec_(va, x, s, 5); rvl(a3, r, id | 1u << 31); return a3; }
    case GET: rec_(va, 0, s, h->nargs); if (h->nargs == 2) return varref(a1 & 0xffff ? OBJ(3) : OBJ(4), 9); rvl(a4, r, a2 | 1u << 30); return 1;
    case SET: rec_(va, g_traza ? rvh(a4) : 0, s, 4); return 1;
    case WNEW: { rec_(va, rvh(a4), s, 4); int n = MOD(r, 4); M32(a1) = M32(a2); M32(a1 + 4) = M32(a3); M32(a1 + 8) = n; M32(a1 + 12) = 0;
        if (n) { M32(a3) = M32(a1); M32(a2) = OBJ(3 + MOD(r >> 32, 4)); } return n; }
    case WNEXT: { rec_(va, 0, s, 3); int n = (int)M32(a1 + 8) - 1; if (n <= 0) return 0; M32(a1 + 8) = n; M32(a2) = OBJ(3 + MOD(r, 4)); return 1; }
    case WDEL: rec_(va, 0, s, 3); M32(a2) = M32(a1); M32(a3) = M32(a1 + 4); return 0;
    case OBJP: rec_(va, 0, s, 1); return OBJ(5);
    default: rec_(va, 0, s, h->nargs); return MOD(r, 6); } }

static uint32_t cur_va; static uint32_t ids[8192]; static int nids;
static void prepara(int script) {
    memcpy((void *)D(Z1), snap, N1); memcpy((void *)D(Z2), snap + (Z2 - Z1), N2); memset((void *)ARENA, 0, (alto ? alto : ARENA + ARENA_SZ) - ARENA); alto = ARENA + 0x1000; memset((void *)(STK + STK_SZ - 0x20000), 0, 0x20000);
    brk_ = OBJ(NOBJ); alto = brk_; nrg = 0; M32(ARENA) = ARENA + 0x800; cnt = 0; trz = trn = 0; ntr = 0; why = 0; g_st0 = 0; memset(g_fs, 0, sizeof g_fs); for (int i = 0; i < nids; i++) M32(D(ids[i])) = 1000 + i; g_fs[0] = ~0u; g_fs[1] = STK + STK_SZ; g_fs[2] = STK; g_fs[6] = (uint32_t)g_fs; g_fs[11] = ARENA;
    for (int i = 0; i < 16; i++) M32(ARENA + 0x100 + 4 * i) = HOOKS + 16 * i;
    for (int i = 0; i < NOBJ; i++) M32(OBJ(i)) = ARENA + 0x100;
    M32(ARENA) = ARENA + 0x800; M32(D(0x2158448u)) = OBJ(0); uint32_t s = STK + STK_SZ - 0x400; M32(s + 4) = OBJ(1); M32(s + 8) = OBJ(2);
    if (script) { uint32_t r = s + 0x100, v = s + 0x140, av = s + 0x110; M32(r + 12) = 5; int n = mix(seed) % 9; M32(s + 12) = r; M32(s + 16) = n; M32(s + 20) = av; for (int i = 0; i < 8; i++) { rvl(v + 16 * i, mix(seed + i + 1), 0x20000000u + cur_va + i); M32(av + 4 * i) = v + 16 * i; } }
#ifdef __i386__
    uint32_t mx = 0x1f80; uint16_t cw = 0x27f; __asm__("fninit; fldcw %0; ldmxcsr %1" ::"m"(cw), "m"(mx));
#endif
}



/* funciones de la biblioteca de C de Microsoft que usa el motor, en C normal */
#include <math.h>
#include <stdlib.h>
static int crt_c(uint32_t va, uint32_t s, uint32_t ecx, uint32_t edx, uint64_t *r) {
    uint32_t a1 = M32(s + 4), a2 = M32(s + 8), a3 = M32(s + 12); g_pop = 0; *r = 0;
    switch (va) {
    case 0x1d7871d: return 1;                                  /* comprobacion de pila */
    case 0x1d7b140: memmove((void *)a1, (void *)a2, a3); *r = a1; return 1;
    case 0x1d7bc20: memset((void *)a1, (int)a2, a3); *r = a1; return 1;
    case 0x1d78a80: g_x0.d[0] = (double)(int64_t)((uint64_t)edx << 32 | ecx); return 1;
    case 0x1d7896b: { double d = g_x0.d[0]; *r = d >= -9223372036854775808.0 && d < 9223372036854775808.0 ? (uint64_t)(int64_t)d : 0x8000000000000000ull; return 1; }
    case 0x1d78af0: g_pop = 16; *r = M64(s + 4) * M64(s + 12); return 1;
    case 0x1d89b32: { uint64_t v = M64(a1); uint32_t e = v >> 52 & 0x7ff; uint64_t m = v & 0xfffffffffffffull; int k = e == 0x7ff ? (m ? 2 : 1) : e ? -1 : m ? -2 : 0; *r = (uint32_t)k; return e == 0x7ff && m ? 0 : 1; } /* clase del numero */
    case 0x1d89770: { char *q; g_st0 = strtod((char *)a1, &q); if (a2) M32(a2) = (uint32_t)(uintptr_t)q; return 1; }
    case 0x1d93b58: { const uint8_t *x = (void *)a1, *y = (void *)a2; int p, q; do { p = *x++; q = *y++; if (p >= 'A' && p <= 'Z') p += 32; if (q >= 'A' && q <= 'Z') q += 32; } while (p && p == q); *r = (uint32_t)(p - q); return 1; }
    }
    return 0; }

/* parte alta de una direccion extendida a 64 bits: ffffffff en la Vita (direcciones >= 0x80000000), 0 en el PC */
static uint32_t alta(uint32_t a) { uint32_t x = M32(a), y = a == ARENA ? 0 : M32(a - 4); return x == ~0u && (y >> 31) && canon(y) != y ? 0 : canon(x); }
/* huella de los objetos y del resultado, sin direcciones ni el campo auxiliar +8 de los valores */
static uint64_t huella(int script) {
    uint64_t h = brk_ - ARENA; for (uint32_t a = ARENA; a + 4 <= brk_; a += 4) if ((a - ARENA & 15) != 8) h = (h ^ alta(a)) * 0x9fb21c651e98df25ull, h ^= h >> 29;
    uint32_t r = STK + STK_SZ - 0x400 + 0x100; if (script) h = mix(h ^ M32(r + 12)) ^ canon(M32(r)) ^ (uint64_t)alta(r + 4) << 32; return mix(h); }

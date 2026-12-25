/* Cabecera de apoyo del C generado por x86c.py. Codigo propio: no contiene nada del juego. */
#pragma once
#include <stdint.h>
#include <string.h>

typedef union { uint32_t u[4]; uint64_t q[2]; float f[4]; double d[2]; } xmm_t;
typedef uint8_t __attribute__((may_alias)) xuint8_t; typedef uint16_t __attribute__((may_alias)) xuint16_t; typedef uint32_t __attribute__((may_alias)) xuint32_t; typedef uint64_t __attribute__((may_alias)) xuint64_t;
#define PKD __attribute__((packed, may_alias))
typedef struct { uint8_t v; } PKD m8_t;
typedef struct { uint16_t v; } PKD m16_t;
typedef struct { uint32_t v; } PKD m32_t;
typedef struct { uint64_t v; } PKD m64_t;
typedef struct { float v; } PKD mf_t;
typedef struct { double v; } PKD md_t;
typedef struct { xmm_t v; } PKD mx_t;
#define M8(a) (((m8_t *)(uintptr_t)(a))->v)
#define M16(a) (((m16_t *)(uintptr_t)(a))->v)
#define M32(a) (((m32_t *)(uintptr_t)(a))->v)
#define M64(a) (((m64_t *)(uintptr_t)(a))->v)
#define MF(a) (((mf_t *)(uintptr_t)(a))->v)
#define MD(a) (((md_t *)(uintptr_t)(a))->v)
#define MX(a) (((mx_t *)(uintptr_t)(a))->v)
/* A..: direcciones que seguro son multiplo de 4 (pila, globales y valores del juego). La consola las lee y escribe de una vez;
 * con las M.. el compilador, al no saberlo, escribe las constantes byte a byte. Con X_VER se comprueba que es verdad. */
typedef struct { uint32_t v; } __attribute__((packed, may_alias, aligned(4))) a32_t;
typedef struct { float v; } __attribute__((packed, may_alias, aligned(4))) af_t;
#ifdef __arm__ /* se declaran de 8 para que use vldr/ldrd, que solo exigen multiplo de 4 */
typedef struct { uint64_t v; } __attribute__((may_alias, aligned(8))) a64_t;
typedef struct { double v; } __attribute__((may_alias, aligned(8))) ad_t;
#else
typedef m64_t a64_t; typedef md_t ad_t;
#endif
void x_trap(uint32_t va);
#ifdef X_VER
static inline uint32_t x_al(uint32_t a) { if (a & 3) x_trap(0xa1190000u); return a; }
#else
#define x_al(a) (a)
#endif
#define A32(a) (((a32_t *)(uintptr_t)x_al(a))->v)
#define A64(a) (((a64_t *)(uintptr_t)x_al(a))->v)
#define AF(a) (((af_t *)(uintptr_t)x_al(a))->v)
#define AD(a) (((ad_t *)(uintptr_t)x_al(a))->v)
#ifdef __arm__
static inline void K32(uint32_t a, uint32_t v) { __asm__("" : "+r"(v)); M32(a) = v; } /* constante en direccion dudosa: una sola escritura */
static inline void SD(uint32_t a, double d) { uint32_t l, h; __asm__("vmov %0,%1,%P2" : "=r"(l), "=r"(h) : "w"(d)); M32(a) = l; M32(a + 4) = h; }
#else
#define K32(a, v) (M32(a) = (v))
#define SD(a, d) (MD(a) = (d))
#endif
/* pila al volver: cuando se sabe cuanto retira la funcion, no hace falta pasar por g_esp */
#ifdef X_VER
#define SP(n) (g_esp = esp + (n))
#define ESPC(n) { if (g_esp != esp + (n)) x_trap(0xe5900000u); esp += (n); }
#else
#define SP(n) ((void)0)
#define ESPC(n) esp += (n)
#endif

/* datos de la imagen del juego: en el PC se carga en su direccion original */
#ifdef X_IMAGEN_FIJA
#define D(va) (va)
#else
#define X_IMG0 0x1dba000u
#define X_IMG1 0x23ca000u
extern uint8_t g_img[X_IMG1 - X_IMG0]; /* datos del .exe, desde X_IMG0, ya reubicados */
extern uint8_t g_cab[1024];              /* cabecera del .exe (0x400000) */
#define D(va) ((va) < X_IMG0 ? (uint32_t)(uintptr_t)g_cab + ((va) - 0x400000u) : (uint32_t)(uintptr_t)g_img + ((va) - X_IMG0))
#endif

#ifdef X_TODO /* juego entero: cada tarea tiene su bloque */
extern uint32_t *g_fsp;
#define FS(o) ((uint32_t)(uintptr_t)g_fsp + (o))
#else
extern uint32_t g_fs[64];
#define FS(o) ((uint32_t)(uintptr_t)g_fs + (o))
#endif
extern uint32_t g_re[8]; /* registros que se pasan o devuelven fuera de lo normal: eax ecx edx ebx esp ebp esi edi */
extern xmm_t g_x[8];
extern uint32_t g_esp;   /* esp al volver de la ultima funcion */
extern double g_st0;     /* double devuelto */
extern xmm_t g_x0;       /* xmm0 en las pocas funciones que lo reciben */

/* cobertura, solo en el banco de pruebas */
#ifdef X_COBERTURA
extern uint8_t *g_cov;
#define CV(va) (g_cov[(va) - 0x400000u] = 1)
#else
#define CV(va) ((void)0)
#endif

#define PAR(r) ((uint32_t)!__builtin_parity((uint8_t)(r)))
#define RET(lo, hi) (((uint64_t)(hi) << 32) | (uint32_t)(lo))

typedef uint64_t (*x_fn)(uint32_t esp, uint32_t ecx, uint32_t edx);
typedef struct { uint32_t va; x_fn f; const char *name; uint32_t dev, fp; int32_t pur; /* que devuelve de mas: registros (bits 0-7), xmm (8-15); double en st0; pur: lo que retira de la pila, o -1 si lo deja en g_esp */ } x_ent;
extern const x_ent x_tab[];
extern const int x_ntab;

/* setjmp/longjmp del juego sobre los de C. x_marca/x_vuelve guardan lo que lleve quien ejecuta (puente del PC) */
#include <setjmp.h>
typedef struct { uint32_t va, r[5], st; jmp_buf b; } x_jb;
x_jb *x_jbuf(uint32_t va); extern x_jb *x_jult; uint32_t x_marca(void); uint64_t x_longjmp(uint32_t esp); void x_vuelve(uint32_t);

uint64_t x_dispatch(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx);
uint64_t x_extern(uint32_t va, uint32_t esp, uint32_t ecx, uint32_t edx);
void x_trap(uint32_t va);

/* conversiones a entero con las reglas del x86: fuera de rango = 0x8000... */
static inline int64_t x_d2i_trunc(double d) {
    if (d > -2147483649.0 && d < 2147483648.0) return (int32_t)d;
    if (!(d > -9223372036854775808.0 && d < 9223372036854775808.0)) return INT64_MIN;
    return (int64_t)d;
}
static inline int64_t x_d2i(double d, uint32_t cw) {
    if (((cw >> 10) & 3) == 0) d = __builtin_rint(d);
    else if (((cw >> 10) & 3) == 1) d = __builtin_floor(d);
    else if (((cw >> 10) & 3) == 2) d = __builtin_ceil(d);
    return x_d2i_trunc(d);
}
static inline uint32_t x_mskb(const xmm_t *x) { uint32_t r = 0; const uint8_t *b = (const uint8_t *)x; for (int i = 0; i < 16; i++) r |= (uint32_t)(b[i] >> 7) << i; return r; }
static inline double x_fmod(double a, double b) { return __builtin_fmod(a, b); }
static inline double x_atan2(double y, double x) {
#ifdef __i386__
    double r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r;
#else
    return __builtin_atan2(y, x);
#endif
}
static inline double x_rint(double d, uint32_t cw) { switch ((cw >> 10) & 3) { case 0: return __builtin_rint(d); case 1: return __builtin_floor(d); case 2: return __builtin_ceil(d); } return __builtin_trunc(d); }
static inline uint32_t x_sat32(int64_t v) { return v < INT32_MIN || v > INT32_MAX ? 0x80000000u : (uint32_t)(int32_t)v; }
static inline uint16_t x_sat16(int64_t v) { return v < -32768 || v > 32767 ? 0x8000u : (uint16_t)(int16_t)v; }

/* a entero de 32 bits: cortando (x_t32) o al par mas cercano (x_r32); fuera de rango, 0x80000000 */
#ifdef __arm__
static uint32_t __attribute__((noinline, unused)) x_t32_(double d, uint32_t r) { return d != d || d >= 2147483648.0 ? 0x80000000u : r; }
#define X_T32(n, T, i, P) static inline uint32_t n(T d) { float s; uint32_t r; __asm__(i " %0,%" P "1" : "=t"(s) : "w"(d)); __asm__("vmov %0,%1" : "=r"(r) : "t"(s)); return __builtin_expect(r == 0x7fffffffu || (!r && d != d), 0) ? x_t32_(d, r) : r; }
X_T32(x_t32, double, "vcvt.s32.f64", "P") X_T32(x_r32, double, "vcvtr.s32.f64", "P")
static inline uint32_t x_t32f(float d) { float s; uint32_t r; __asm__("vcvt.s32.f32 %0,%1" : "=t"(s) : "t"(d)); __asm__("vmov %0,%1" : "=r"(r) : "t"(s)); return __builtin_expect(r == 0x7fffffffu || (!r && d != d), 0) ? x_t32_(d, r) : r; }
static inline uint32_t x_r32f(float d) { float s; uint32_t r; __asm__("vcvtr.s32.f32 %0,%1" : "=t"(s) : "t"(d)); __asm__("vmov %0,%1" : "=r"(r) : "t"(s)); return __builtin_expect(r == 0x7fffffffu || (!r && d != d), 0) ? x_t32_(d, r) : r; }
#else
static inline uint32_t x_t32(double d) { return x_sat32(x_d2i_trunc(d)); }
static inline uint32_t x_r32(double d) { return x_sat32(x_d2i(d, 0x27f)); }
static inline uint32_t x_t32f(float d) { return x_t32(d); }
static inline uint32_t x_r32f(float d) { return x_r32(d); }
#endif
/* division de 64 entre 32: casi siempre el dividendo cabe en 32 y la consola no tiene division en el procesador */
#define X_DIV(b_) { uint32_t b = b_; if (!edx) { uint32_t q_ = eax / b; edx = eax - q_ * b; eax = q_; } else { uint64_t a = ((uint64_t)edx << 32) | eax; eax = (uint32_t)(a / b); edx = (uint32_t)(a % b); } }
#define X_IDIV(b_) { int32_t b = (int32_t)(b_); if (edx == (uint32_t)((int32_t)eax >> 31) && b != -1) { int32_t q_ = (int32_t)eax / b; edx = eax - (uint32_t)q_ * (uint32_t)b; eax = (uint32_t)q_; } else { int64_t a = (int64_t)(((uint64_t)edx << 32) | eax); eax = (uint32_t)(a / b); edx = (uint32_t)(a % b); } }

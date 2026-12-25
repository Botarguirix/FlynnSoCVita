/* Capa propia que sustituye a Windows, Direct3D y el sonido. La usan el banco del PC y la Vita. Codigo propio. */
#pragma once
#include "x86rt.h"
#include <stdio.h>
#include <stdlib.h>
/* cada funcion del sistema recibe un puntero a sus argumentos de 32 bits; n = cuantos retira de la pila (-1: los retira quien llama) */
typedef uint64_t (*sysfn)(uint32_t *a);
typedef struct { const char *name; int n; sysfn f; } sysent;
#define SYS0 0x3000000u              /* direcciones ficticias: SYS0 + 16*indice */
#define SYSMAX 1024
extern sysent g_sys[SYSMAX]; extern int g_nsys;
uint32_t sys_reg(const char *name, int n, sysfn f); /* da la direccion de la funcion */
uint32_t sys_find(const char *name);                /* 0 si no existe */
/* botones como en XInput: arriba 1 abajo 2 izq 4 der 8 start 10 back 20 L3 40 R3 80 LB 100 RB 200 A 1000 B 2000 X 4000 Y 8000 */
extern struct mando { uint16_t botones; uint8_t lt, rt; int16_t eje[4]; } g_mando;
extern struct toque { int n, nt; short x[6], y[6], xt[4], yt[4]; } g_toque; /* dedos en la pantalla (1920x1088) y en el panel trasero */
void win32_ini(void); void hilos_ini(void); void hilo_frame(void); void hilo_cierra(uint32_t o); int hilo_actual(void); uint32_t *hilo_tls(void), *hilo_error(void); void d3d_ini(void);
extern void (*g_vigila)(int, void *, uint32_t); void linea(const char *f, ...);                     /* registro */
extern int g_verboso; extern uint64_t g_reloj_ns; extern int g_frame;
extern char g_dir_juego[256], g_dir_guardar[256];
void al_presentar(const uint32_t *px, int w, int h); /* un frame terminado, RGBA */
uint32_t llama(uint32_t va, int n, const uint32_t *a); /* llama a codigo del juego (stdcall) */
#ifdef __vita__
void fin(int c); void vuelca(void);
#define exit fin
#endif
#define P(x) ((void *)(uintptr_t)(x))
#define U(p) ((uint32_t)(uintptr_t)(p))
static inline float F32(uint32_t x) { float f; memcpy(&f, &x, 4); return f; }

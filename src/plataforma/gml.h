/* Hablar con el motor del juego desde codigo propio: variables, funciones del motor (gm_*) y scripts. Codigo propio. */
#pragma once
#include "plataforma.h"
typedef struct __attribute__((aligned(8))) { union { double r; uint32_t p[2]; int64_t i; } v; uint32_t fl, k; } rv; /* valor del juego: k 0 numero, 1 texto, 2 lista, 5 vacio, 7 entero, 10 entero largo, 13 si/no */
#define SELLO_GLOBAL M32(D(0x2158448))
typedef uint64_t (*gancho_fn)(uint32_t esp, uint32_t ecx, uint32_t edx);
gancho_fn gancho_pon(uint32_t va, gancho_fn f); /* sustituye una funcion que se llama por su direccion (sucesos de objetos); devuelve la anterior */
extern uint32_t g_pila; /* dentro de un gancho: su esp. Fuera (al presentar): 0 */
uint32_t gcall(uint32_t va, int n, const uint32_t *a);
rv R(double x); rv Rs(const char *s); double num(rv v); const char *txt(rv v); /* "" si no es texto */
rv gm(uint32_t va, uint32_t yo, int n, const rv *a);       /* funcion del motor */
rv scr(uint32_t va, uint32_t yo, int n, const rv *a);      /* script del juego */
#define GM(va, ...) gm(va, 0, sizeof((rv[]){__VA_ARGS__}) / sizeof(rv), (rv[]){__VA_ARGS__})
double glo(const char *n); rv glo_v(const char *n); void glo_pon(const char *n, double x); int glo_hay(const char *n);
double ins(double id, const char *n); void ins_pon(double id, const char *n, double x); int ins_hay(double id, const char *n);
double busca_ins(int obj, int k); int cuantas(int obj); int sala(void); void ir_sala(int r);
void ordena(const char *s); /* ordenes de prueba: ver gml.c */

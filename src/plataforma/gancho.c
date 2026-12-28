/* Sustituye tres puntos del juego para no tener en memoria la musica ni las texturas enteras. Codigo propio.
 * El convertidor deja en data.win y audiogroup1.dat solo una ficha en lugar de cada pagina de textura y de cada cancion. */
#include "d3d.h"
#include <fcntl.h>
#include <unistd.h>
uint64_t O_1d357a0(uint32_t, uint32_t, uint32_t), O_1c5f020(uint32_t, uint32_t, uint32_t), O_1cb02f0(uint32_t, uint32_t, uint32_t);
/* lectura de musica: (destino, tamano, cuantos, flujo). La ficha es "FLYNMUS1" y la posicion en musica.dat */
uint64_t F_1d357a0(uint32_t esp, uint32_t ecx, uint32_t edx) {
    uint32_t ds = M32(esp + 16), snd = M32(ds + 0x2bc), base = M32(snd + 0x3c); if (memcmp(P(base), "FLYNMUS1", 8)) return O_1d357a0(esp, ecx, edx);
    static int fd = -2; if (fd == -2) { char r[300]; snprintf(r, 300, "%s/musica.dat", g_dir_juego); fd = open(r, O_RDONLY); if (fd < 0) linea("FALTA %s", r); }
    uint32_t pos = M32(ds + 0x2c0), n = M32(esp + 8) * M32(esp + 12), q = M32(snd + 0x40) - pos; if (n > q) n = q; int l = 0; if (fd >= 0 && n) { lseek(fd, M32(base + 8) + pos, SEEK_SET); l = read(fd, P(M32(esp + 4)), n); if (l < 0) l = 0; }
    M32(ds + 0x2c0) = pos + l; g_re[1] = ecx; g_esp = esp + 4; return RET(l, edx); }
/* abrir un PNG: (datos, tamano, &ancho, &alto, opcion). La ficha va tras la cabecera: "FLYT" y numero de pagina */
uint64_t F_1c5f020(uint32_t esp, uint32_t ecx, uint32_t edx) {
    uint32_t p = M32(esp + 4); if (M32(p + 33) != 0x54594c46) {
#ifndef __vita__ /* en el PC las paginas vienen enteras: se reconoce la de letras japonesas por su principio */
        static uint8_t fi[64]; static int hay; if (!hay) { char r[300]; snprintf(r, 300, "%s/letras/firma.bin", g_dir_juego); FILE *f = fopen(r, "rb"); hay = f && fread(fi, 1, 64, f) == 64 ? 1 : -1; if (f) fclose(f); } extern int g_es_letra; if (hay > 0 && !memcmp(P(p + 33), fi, 64)) g_es_letra = 1;
#endif
        return O_1c5f020(esp, ecx, edx); }
    g_ficha[0] = 0x54594c46; g_ficha[1] = M32(p + 37); g_ficha[2] = __builtin_bswap32(M32(p + 16)); g_ficha[3] = __builtin_bswap32(M32(p + 20)); M32(M32(esp + 12)) = g_ficha[2]; M32(M32(esp + 16)) = g_ficha[3];
    g_re[1] = ecx; g_esp = esp + 4; return RET(U(g_ficha), edx); }
/* solo las medidas del PNG: (datos, tamano, &ancho, &alto) */
uint64_t O_1c5f160(uint32_t, uint32_t, uint32_t);
uint64_t F_1c5f160(uint32_t esp, uint32_t ecx, uint32_t edx) { uint32_t p = M32(esp + 4); if (M32(p + 33) != 0x54594c46) return O_1c5f160(esp, ecx, edx);
    M32(M32(esp + 12)) = __builtin_bswap32(M32(p + 16)); M32(M32(esp + 16)) = __builtin_bswap32(M32(p + 20)); g_re[1] = ecx; g_esp = esp + 4; return RET(1, edx); }
/* Espera del motor hasta el siguiente frame: (microsegundos en 64 bits, dormir). Al final da vueltas mirando el reloj y los mensajes de la ventana, que aqui no hay.
 * Como cada consulta adelanta el reloj 0,1 ms, se sabe en que vuelta acaba: se adelanta de golpe hasta la penultima. El reloj queda exactamente igual. */
uint64_t O_1ba3c90(uint32_t, uint32_t, uint32_t), O_1b96840(uint32_t, uint32_t, uint32_t); static int64_t esp_us; uint32_t g_vueltas;
uint64_t F_1ba3c90(uint32_t esp, uint32_t ecx, uint32_t edx) { int64_t t = (int64_t)((uint64_t)M32(esp + 8) << 32 | M32(esp + 4)); esp_us = !M8(esp + 12) || t <= 0 ? 0 : t < 3000000 ? t : 3000000; uint64_t r = O_1ba3c90(esp, ecx, edx); esp_us = 0; return r; }
uint64_t F_1b96840(uint32_t esp, uint32_t ecx, uint32_t edx) {
    if (esp_us) { uint32_t c = esp + 4; uint64_t t0 = (uint64_t)M32(c + 0x10) << 32 | M32(c + 0x20), fin = 100 * ((uint64_t)M32(D(0x2161df4)) << 32 | M32(D(0x2161df0))) + 1000 * (t0 + esp_us); /* ns en que se cumple */
        if (fin > g_reloj_ns) { uint64_t k = (fin - g_reloj_ns + 99999) / 100000; if (k > 1) g_reloj_ns += (k - 1) * 100000, g_vueltas += k - 1; } }
    return O_1b96840(esp, ecx, edx); }
/* mezcla de sonido: (aparato, destino, cuantos, 1). Cuando termina, el sonido listo se entrega a la plataforma */
#ifdef __vita__
#include <psp2/kernel/processmgr.h>
uint32_t g_mezcla_us;
#define RELOJ(t) uint64_t t = sceKernelGetProcessTimeWide()
#define MIDE(t) g_mezcla_us += sceKernelGetProcessTimeWide() - t
#else
#define RELOJ(t)
#define MIDE(t)
#endif
void mezcla_ini(uint32_t, uint32_t, uint32_t); int mezcla_fin(void); /* mezcla.c */
void (*g_sonido)(uint32_t aparato, const void *d, uint32_t n);
uint64_t F_1cb02f0(uint32_t esp, uint32_t ecx, uint32_t edx) { uint32_t a = M32(esp + 4), d = M32(esp + 8), n = M32(esp + 12); RELOJ(t0); mezcla_ini(a, d, n); uint64_t r = O_1cb02f0(esp, ecx, edx); int ya = mezcla_fin(); MIDE(t0); if (!ya && g_sonido && d) g_sonido(a, P(d), n); return r; }
#ifndef __vita__ /* en el PC la musica sigue por el camino traducido; en la consola, src/vita/musica.c */
#define V(a) uint64_t O_##a(uint32_t, uint32_t, uint32_t); uint64_t F_##a(uint32_t s, uint32_t c, uint32_t d) { return O_##a(s, c, d); }
V(1d341b0) V(1d351c0) V(1d34d10) V(1d341f0) V(1d35340) V(1d34120) V(1d34c90) V(1d34c70) V(1d34010)
#endif

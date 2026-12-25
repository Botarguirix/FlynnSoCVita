/* Saca por el altavoz el sonido que el propio juego mezcla. El juego deja muestras en un anillo y una tarea aparte las toca. Codigo propio. */
#include "../plataforma/d3d.h"
#include <psp2/audioout.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
void nota(const char *f, ...); extern void (*g_sonido)(uint32_t, const void *, uint32_t);
#define N 16384 /* muestras por canal en el anillo */
static int16_t an[N * 2]; static volatile uint32_t esc, lei; static volatile int hz; uint32_t g_son_us, g_son_vacios, g_son_pico; /* tiempo de copia, huecos y volumen maximo */
static int toca(SceSize s, void *a) { int p = sceAudioOutOpenPort(hz == 48000 ? SCE_AUDIO_OUT_PORT_TYPE_MAIN : SCE_AUDIO_OUT_PORT_TYPE_BGM, 512, hz, SCE_AUDIO_OUT_MODE_STEREO); if (p < 0) { nota("sonido: no se abre la salida %x", p); return 0; } static int16_t b[2][1024]; int k = 0, lleno = 0;
    for (;;) { uint32_t q = esc - lei; int16_t *o = b[k ^= 1]; if (!lleno && q < 2048) memset(o, 0, 2048); else if (q < 512) { memset(o, 0, 2048); lleno = 0; g_son_vacios++; } else { lleno = 1; for (int i = 0; i < 512; i++) { uint32_t j = (lei + i) % N * 2; o[2 * i] = an[j]; o[2 * i + 1] = an[j + 1]; } __sync_synchronize(); lei += 512; } sceAudioOutOutput(p, o); } }
static inline int16_t a16(float f) { f *= 32767; return f > 32767 ? 32767 : f < -32768 ? -32768 : (int16_t)f; }
static void llega(uint32_t ap, const void *d, uint32_t n) { static uint32_t ff; uint32_t fm = M32(ap + 8); if (fm != ff) { ff = fm; nota("sonido: formato %x, %u Hz, trozos de %u", fm, M32(ap + 12), M32(ap + 16)); } if (!hz) { hz = M32(ap + 12); SceUID t = sceKernelCreateThread("sonido", toca, 64, 16384, 0, SCE_KERNEL_CPU_MASK_USER_2, 0); sceKernelStartThread(t, 0, 0); }
    uint64_t t0 = sceKernelGetProcessTimeWide(); if (esc - lei + n > N) return; /* va sobrado: se descarta */
    const int16_t *s = d; const float *f = d; int fl = fm >= 0x10000, m = fm == 0x1101 || fm == 0x10010; for (uint32_t i = 0; i < n; i++) { uint32_t j = (esc + i) % N * 2; int16_t l, r; if (fl) l = a16(f[m ? i : 2 * i]), r = m ? l : a16(f[2 * i + 1]); else l = s[m ? i : 2 * i], r = m ? l : s[2 * i + 1]; an[j] = l; an[j + 1] = r; uint32_t v = l < 0 ? -l : l; if (v > g_son_pico) g_son_pico = v; }
    __sync_synchronize(); esc += n; g_son_us += sceKernelGetProcessTimeWide() - t0; }
void sonido_ini(void) { char r[300]; snprintf(r, 300, "%s/mudo", g_dir_juego); FILE *f = fopen(r, "rb"); if (f) fclose(f); else g_sonido = llega; }

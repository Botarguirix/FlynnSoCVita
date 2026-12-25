/* La musica del juego se descomprime con la libvorbis de la consola en vez de con la copia traducida. Codigo propio.
 * Una tarea en otro nucleo va descomprimiendo por adelantado; el juego solo copia lo ya hecho. El contenido es el mismo tanto si va adelantada como si hay que esperarla.
 * Se sustituyen las llamadas publicas (abrir, leer, buscar, cerrar) de los flujos que lee el propio motor; cualquier otro sigue por el camino traducido. */
#include "../plataforma/plataforma.h"
#include <vorbis/vorbisfile.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/io/fcntl.h>
#define V(a) uint64_t F_##a(uint32_t esp, uint32_t ecx, uint32_t edx), O_##a(uint32_t, uint32_t, uint32_t)
V(1d341b0); V(1d351c0); V(1d34d10); V(1d341f0); V(1d35340); V(1d34120); V(1d34c90); V(1d34c70); V(1d34010); uint64_t F_1d357a0(uint32_t, uint32_t, uint32_t);
#define N 24
#define AN 65536 /* bytes adelantados por cancion: ~0,37 s */
/* un descompresor ya preparado. Prepararlo cuesta 10-15 ms y el juego abre uno cada vez que suena un efecto, asi que al cerrarlo se conserva */
typedef struct { const uint8_t *mem; /* 0: se lee de musica.dat; si no, del sonido ya cargado */ uint32_t base, tam, pos, usado; uint8_t firma[32]; int ocupada, guardada; OggVorbis_File o; } fuente;
#define NF 64
static fuente *fu[NF]; static uint32_t turno_f;
typedef struct { uint32_t vf, ds; OggVorbis_File *o; fuente *f; uint8_t *an; volatile uint32_t esc, lei; volatile int fin; /* 1: acabada; <0: error */ int64_t toca; int canales; SceUID cer; } mus;
static mus t[N]; uint32_t g_mus_abre, g_mus_espera, g_mus_us; static SceUID aviso, hecho, fd = -1;
static mus *cual(uint32_t vf) { for (int i = 0; i < N; i++) if (t[i].vf == vf) return &t[i]; return 0; }
/* lectura directa (de musica.dat o de la memoria), sin pasar por el codigo del juego: la usa la otra tarea */
static size_t lee(void *p, size_t a, size_t n, void *d) { fuente *m = d; uint32_t k = a * n, q = m->tam - m->pos; if (k > q) k = q; if (!k) return 0; int r = k; if (m->mem) memcpy(p, m->mem + m->pos, k); else r = sceIoPread(fd, p, k, m->base + m->pos); if (r <= 0) return 0; m->pos += r; return r / a; }
static int busca(void *d, ogg_int64_t o, int w) { fuente *m = d; int64_t p = w == SEEK_SET ? o : w == SEEK_CUR ? (int64_t)m->pos + o : (int64_t)m->tam + o; if (p < 0 || p > m->tam) return -1; m->pos = p; return 0; }
static long donde(void *d) { return ((fuente *)d)->pos; }
static fuente *abre(const uint8_t *mem, uint32_t base, uint32_t tam, uint32_t pos, int *r) { uint8_t firma[32] = {0}; if (mem && tam >= 32) memcpy(firma, mem, 16), memcpy(firma + 16, mem + tam - 16, 16);
    if (!pos) for (int i = 0; i < NF; i++) { fuente *f = fu[i]; if (f && !f->ocupada && f->mem == mem && f->base == base && f->tam == tam && !memcmp(f->firma, firma, 32)) { if (ov_pcm_seek(&f->o, 0)) continue; f->ocupada = 1; f->usado = ++turno_f; *r = 0; return f; } }
    fuente *f = calloc(1, sizeof *f); if (!f) { *r = -1; return 0; } f->mem = mem; f->base = base; f->tam = tam; f->pos = pos; f->ocupada = 1; f->usado = ++turno_f; memcpy(f->firma, firma, 32);
    *r = ov_open_callbacks(f, &f->o, 0, 0, (ov_callbacks){lee, busca, 0, donde}); if (*r) { free(f); return 0; }
    if (!pos) { int v = -1; for (int i = 0; i < NF; i++) { if (!fu[i]) { v = i; break; } if (!fu[i]->ocupada && (v < 0 || fu[i]->usado < fu[v]->usado)) v = i; } if (v >= 0) { if (fu[v]) ov_clear(&fu[v]->o), free(fu[v]); fu[v] = f; f->guardada = 1; } } return f; }
/* descomprime un trozo si cabe; se llama con el cerrojo de la cancion */
static int avanza(mus *m) { if (!m->o || m->fin || m->esc - m->lei > AN - 4096) return 0; uint32_t j = m->esc % AN, k = AN - j; int b; long r = ov_read(m->o, (char *)m->an + j, k < 4096 ? k : 4096, 0, 2, 1, &b); if (r <= 0) m->fin = r ? r : 1; else { __sync_synchronize(); m->esc += r; } return 1; }
static int tarea(SceSize z, void *a) { for (;;) { int algo = 0; for (int i = 0; i < N; i++) if (t[i].vf) { sceKernelWaitSema(t[i].cer, 1, 0); uint64_t t0 = sceKernelGetProcessTimeWide(); algo |= avanza(&t[i]); g_mus_us += sceKernelGetProcessTimeWide() - t0; sceKernelSignalSema(t[i].cer, 1); } if (!algo) sceKernelWaitSema(aviso, 1, 0); } }
static void ini(void) { static int ya; if (ya) return; ya = 1; char r[300]; snprintf(r, 300, "%s/musica.dat", g_dir_juego); fd = sceIoOpen(r, SCE_O_RDONLY, 0); aviso = sceKernelCreateSema("musica", 0, 0, 1, 0); for (int i = 0; i < N; i++) t[i].cer = sceKernelCreateSema("cancion", 0, 1, 1, 0); SceUID h = sceKernelCreateThread("musica", tarea, 0x10000100, 65536, 0, SCE_KERNEL_CPU_MASK_USER_1, 0); sceKernelStartThread(h, 0, 0); }
#define COGE(m) sceKernelWaitSema((m)->cer, 1, 0)
#define DEJA(m) (sceKernelSignalSema((m)->cer, 1), sceKernelSignalSema(aviso, 1))
#define FIN(x) { uint64_t r_ = (uint64_t)(int64_t)(x); g_re[1] = ecx; g_esp = esp + 4; return r_; } /* lo devuelto va en eax y edx */
uint64_t F_1d341b0(uint32_t esp, uint32_t ecx, uint32_t edx) { uint32_t ds = M32(esp + 4), vf = M32(esp + 8), snd = M32(ds + 0x2bc), b = M32(snd + 0x3c); ini(); mus *m = cual(0); /* vale para las canciones (en musica.dat) y para los efectos comprimidos, que el juego tambien descomprime al vuelo: con la copia traducida
     * tardaban hasta 28 ms de golpe en el nucleo del juego */
    int disco = M32(esp + 20) == 0x1d357a0 && b && fd >= 0 && !memcmp(P(b), "FLYNMUS1", 8), memoria_ = M32(esp + 20) == 0x1d357a0 && b && !disco && !memcmp(P(b), "OggS", 4);
    if ((!disco && !memoria_) || M32(esp + 12) || !m || cual(vf)) return O_1d341b0(esp, ecx, edx);
    COGE(m); m->ds = ds; int r; uint64_t t0 = sceKernelGetProcessTimeWide(); fuente *f = abre(disco ? 0 : P(b), disco ? M32(b + 8) : 0, M32(snd + 0x40), M32(ds + 0x2c0), &r); { uint32_t us = sceKernelGetProcessTimeWide() - t0; static int av; if (us > 3000 && av < 80) { av++; linea("sonido abierto en %.1f ms (%u bytes)", us / 1000.0, M32(snd + 0x40)); } }
    m->esc = m->lei = 0; m->fin = 0; m->toca = 0; if (!r && !m->an && !(m->an = malloc(AN))) r = -1; if (!r) { m->f = f; m->o = &f->o; m->canales = ov_info(m->o, -1)->channels; __sync_synchronize(); m->vf = vf; g_mus_abre++; } else if (f) f->ocupada = 0; DEJA(m); FIN(r) }
uint64_t F_1d351c0(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d351c0(esp, ecx, edx); uint32_t n = M32(esp + 12), q; if (M32(esp + 16)) M32(M32(esp + 16)) = 0;
    /* se entrega siempre lo pedido (salvo al final): si dependiera de lo adelantada que va la otra tarea, el juego haria cosas distintas de una vez a otra */
    if (n > AN - 8192) n = AN - 8192; if (m->esc - m->lei < n && !m->fin) { g_mus_espera++; COGE(m); while (m->esc - m->lei < n && !m->fin && avanza(m)) ; DEJA(m); }
    __sync_synchronize(); q = m->esc - m->lei; if (!q) FIN(m->fin < 0 ? m->fin : 0) uint32_t j = m->lei % AN; if (n > q) n = q; if (n > AN - j) n = AN - j; n -= n % (2 * m->canales); memcpy(P(M32(esp + 8)), m->an + j, n); __sync_synchronize(); m->lei += n; m->toca += n / (2 * m->canales); sceKernelSignalSema(aviso, 1); FIN(n) }
/* saltar a otro punto: se tira lo adelantado */
#define SALTA(m, e) { COGE(m); int r = e; m->esc = m->lei = 0; m->fin = 0; m->toca = ov_pcm_tell(m->o); DEJA(m); FIN(r) }
uint64_t F_1d34d10(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d34d10(esp, ecx, edx); SALTA(m, ov_raw_seek(m->o, M64(esp + 8))) }
uint64_t F_1d341f0(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d341f0(esp, ecx, edx); SALTA(m, ov_pcm_seek(m->o, M64(esp + 8))) }
uint64_t F_1d35340(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d35340(esp, ecx, edx); SALTA(m, ov_time_seek(m->o, (int64_t)M64(esp + 8) / 1000.0)) }
uint64_t F_1d34120(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d34120(esp, ecx, edx); vorbis_info *v = ov_info(m->o, M32(esp + 8)); g_re[1] = ecx; g_esp = esp + 4; return RET(U(v), edx); }
uint64_t F_1d34c90(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d34c90(esp, ecx, edx); FIN(ov_pcm_total(m->o, M32(esp + 8))) }
uint64_t F_1d34c70(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d34c70(esp, ecx, edx); FIN(m->toca) }
uint64_t F_1d34010(uint32_t esp, uint32_t ecx, uint32_t edx) { uint32_t vf = M32(esp + 4); mus *m = vf ? cual(vf) : 0; if (!m) return O_1d34010(esp, ecx, edx); COGE(m); m->vf = 0; if (m->f->guardada) m->f->ocupada = 0; else ov_clear(m->o), free(m->f); m->o = 0; m->f = 0; DEJA(m); memset(P(vf), 0, 0x298); FIN(0) }

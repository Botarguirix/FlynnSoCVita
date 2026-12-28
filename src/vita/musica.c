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
/* un efecto corto ya descomprimido. El juego lo pide otra vez entero cada vez que suena (cada moneda, cada golpe), y descomprimir su principio lo paraba 11 ms: se hace una vez y se guarda.
 * Lo va llenando un solo descompresor, siempre de principio a fin; quien lo toca solo copia. Se crea y se tira en la tarea del juego, y solo si nadie lo usa */
typedef struct { const uint8_t *mem; uint32_t tam, usado, cap, usos; uint8_t firma[32]; fuente *f; uint8_t *pcm; volatile uint32_t n; volatile int comp; /* 1 entero, <0 error al llegar a n */ int64_t total; vorbis_info vi; SceUID cer; } corto;
#define NC 128
#define CORTO (1536u << 10) /* hasta ~8 s */
#define TOPEC (10u << 20)
static corto co[NC]; static uint32_t co_bytes; uint32_t g_cor_si, g_cor_no; uint32_t cortos_kib(void) { return co_bytes >> 10; }
typedef struct { corto *c; uint32_t dec; /* por donde va del corto */ uint32_t vf, ds; OggVorbis_File *o; fuente *f; uint8_t *an; volatile uint32_t esc, lei; volatile int fin; /* 1: acabada; <0: error */ int64_t toca; int canales; SceUID cer; } mus;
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
static void firma_de(const uint8_t *mem, uint32_t tam, uint8_t *f) { memset(f, 0, 32); if (tam >= 32) memcpy(f, mem, 16), memcpy(f + 16, mem + tam - 16, 16); }
static corto *corto_hay(const uint8_t *mem, uint32_t tam) { uint8_t f[32]; firma_de(mem, tam, f); for (int i = 0; i < NC; i++) if (co[i].pcm && co[i].mem == mem && co[i].tam == tam && !memcmp(co[i].firma, f, 32)) { co[i].usado = ++turno_f; return &co[i]; } return 0; }
static void corto_tira(corto *c) { if (c->f) { if (c->f->guardada) c->f->ocupada = 0; else ov_clear(&c->f->o), free(c->f); } free(c->pcm); co_bytes -= c->cap; c->pcm = 0; c->f = 0; }
/* guarda sitio para un efecto recien abierto; 0 si es largo o no cabe */
static corto *corto_nuevo(fuente *f) { int64_t tot = ov_pcm_total(&f->o, -1); vorbis_info *v = ov_info(&f->o, -1); if (!f->mem || tot <= 0 || ov_streams(&f->o) != 1 || tot * 2 * v->channels > CORTO) return 0; uint32_t cap = tot * 2 * v->channels; corto *c = 0;
    for (;;) { c = 0; corto *viejo = 0; for (int i = 0; i < NC; i++) { if (!co[i].pcm) { if (!c) c = &co[i]; } else if (!co[i].usos && (!viejo || co[i].usado < viejo->usado)) viejo = &co[i]; } if (c && co_bytes + cap <= TOPEC) break; if (!viejo) return 0; corto_tira(viejo); }
    SceUID s = c->cer; memset(c, 0, sizeof *c); c->cer = s > 0 ? s : sceKernelCreateSema("corto", 0, 1, 1, 0); if (!(c->pcm = malloc(cap))) return 0; co_bytes += cap; c->mem = f->mem; c->tam = f->tam; firma_de(f->mem, f->tam, c->firma); c->f = f; c->cap = cap; c->total = tot; c->vi = *v; c->vi.codec_setup = 0; c->usado = ++turno_f; return c; }
/* un trozo mas del corto, si nadie lo ha hecho ya */
static void corto_sigue(corto *c, uint32_t desde) { sceKernelWaitSema(c->cer, 1, 0); if (!c->comp && c->n == desde) { int b; static char sobra[4096]; uint32_t k = c->cap - c->n; long r = ov_read(&c->f->o, k ? (char *)c->pcm + c->n : sobra, k && k < 4096 ? k : 4096, 0, 2, 1, &b);
        if (r > 0 && k) { __sync_synchronize(); c->n += r; } else { c->comp = r < 0 ? r : 1; if (c->f->guardada) c->f->ocupada = 0; else ov_clear(&c->f->o), free(c->f); c->f = 0; } } sceKernelSignalSema(c->cer, 1); }
static int avanza_corto(mus *m) { corto *c = m->c; uint32_t n = c->n; __sync_synchronize(); if (m->fin || m->esc - m->lei > AN - 4096) { if (c->comp) return 0; corto_sigue(c, n); return 1; } /* de sobra: se adelanta para la proxima vez */
    if (m->dec < n) { uint32_t j = m->esc % AN, k = AN - j, q = n - m->dec; if (k > 4096) k = 4096; if (k > q) k = q; memcpy(m->an + j, c->pcm + m->dec, k); m->dec += k; __sync_synchronize(); m->esc += k; return 1; }
    if (c->comp) { if (c->n == n) m->fin = c->comp; } else corto_sigue(c, n); return 1; }
/* descomprime un trozo si cabe; se llama con el cerrojo de la cancion */
static int avanza(mus *m) { if (m->c) return avanza_corto(m); if (!m->o || m->fin || m->esc - m->lei > AN - 4096) return 0; uint32_t j = m->esc % AN, k = AN - j; int b; long r = ov_read(m->o, (char *)m->an + j, k < 4096 ? k : 4096, 0, 2, 1, &b); if (r <= 0) m->fin = r ? r : 1; else { __sync_synchronize(); m->esc += r; } return 1; }
static int tarea(SceSize z, void *a) { for (;;) { int algo = 0; for (int i = 0; i < N; i++) if (t[i].vf) { sceKernelWaitSema(t[i].cer, 1, 0); uint64_t t0 = sceKernelGetProcessTimeWide(); algo |= avanza(&t[i]); g_mus_us += sceKernelGetProcessTimeWide() - t0; sceKernelSignalSema(t[i].cer, 1); } if (!algo) sceKernelWaitSema(aviso, 1, 0); } }
int g_sincortos; /* con el archivo sincortos no se guarda ninguno, para comparar */
static void ini(void) { static int ya; if (ya) return; ya = 1; char r[300]; snprintf(r, 300, "%s/sincortos", g_dir_juego); { FILE *q = fopen(r, "rb"); if (q) fclose(q), g_sincortos = 1; } snprintf(r, 300, "%s/musica.dat", g_dir_juego); fd = sceIoOpen(r, SCE_O_RDONLY, 0); aviso = sceKernelCreateSema("musica", 0, 0, 1, 0); for (int i = 0; i < N; i++) t[i].cer = sceKernelCreateSema("cancion", 0, 1, 1, 0); SceUID h = sceKernelCreateThread("musica", tarea, 0x10000100, 65536, 0, SCE_KERNEL_CPU_MASK_USER_1, 0); sceKernelStartThread(h, 0, 0); }
/* Preparar un sonido nuevo cuesta ~20 ms (canciones, mas). Si lo pide una tarea del juego que no es la principal, lo hace otro nucleo y el juego sigue pintando, como en Windows, donde esas tareas van a la vez */
static struct { const uint8_t *mem; uint32_t base, tam, pos; int cor, r; fuente *f; corto *c; } pe; static volatile int pe_hecho; static volatile int pe_uso; static SceUID pe_av, pe_h = -1; int hilo_actual(void), hilo_suelta(void);
static int abridor(SceSize z, void *a) { for (;;) { sceKernelWaitSema(pe_av, 1, 0); pe.f = abre(pe.mem, pe.base, pe.tam, pe.pos, &pe.r); pe.c = !pe.r && pe.cor ? corto_nuevo(pe.f) : 0; __sync_synchronize(); pe_hecho = 1; } return 0; }
static void espera_turno(volatile int *v, int q) { uint32_t re[8], esp = g_esp; xmm_t x[8], x0 = g_x0; double st = g_st0; memcpy(re, g_re, 32); memcpy(x, g_x, sizeof x); while (*v != q) if (!hilo_suelta()) sceKernelDelayThread(200); __sync_synchronize(); memcpy(g_re, re, 32); memcpy(g_x, x, sizeof x); g_x0 = x0; g_st0 = st; g_esp = esp; }
static fuente *abre_aparte(const uint8_t *mem, uint32_t base, uint32_t tam, uint32_t pos, int cor, int *r, corto **c) { if (pe_h < 0) { pe_av = sceKernelCreateSema("abre", 0, 0, 1, 0); pe_h = sceKernelCreateThread("abridor", abridor, 0x10000100 + 8, 65536, 0, SCE_KERNEL_CPU_MASK_USER_1, 0); if (pe_h >= 0) sceKernelStartThread(pe_h, 0, 0); }
    if (pe_h < 0) { fuente *f = abre(mem, base, tam, pos, r); *c = !*r && cor ? corto_nuevo(f) : 0; return f; } pe.mem = mem; pe.base = base; pe.tam = tam; pe.pos = pos; pe.cor = cor; pe_hecho = 0; __sync_synchronize(); sceKernelSignalSema(pe_av, 1); if (hilo_actual()) espera_turno(&pe_hecho, 1); else while (!pe_hecho) sceKernelDelayThread(100); *r = pe.r; *c = pe.c; return pe.f; }
#define COGE(m) sceKernelWaitSema((m)->cer, 1, 0)
#define DEJA(m) (sceKernelSignalSema((m)->cer, 1), sceKernelSignalSema(aviso, 1))
#define FIN(x) { uint64_t r_ = (uint64_t)(int64_t)(x); g_re[1] = ecx; g_esp = esp + 4; return r_; } /* lo devuelto va en eax y edx */
uint64_t F_1d341b0(uint32_t esp, uint32_t ecx, uint32_t edx) { uint32_t ds = M32(esp + 4), vf = M32(esp + 8), snd = M32(ds + 0x2bc), b = M32(snd + 0x3c); ini(); if (pe_uso) { if (!hilo_actual()) while (!pe_hecho) sceKernelDelayThread(100); espera_turno(&pe_uso, 0); } mus *m = cual(0); /* vale para las canciones (en musica.dat) y para los efectos comprimidos, que el juego tambien descomprime al vuelo: con la copia traducida
     * tardaban hasta 28 ms de golpe en el nucleo del juego */
    int disco = M32(esp + 20) == 0x1d357a0 && b && fd >= 0 && !memcmp(P(b), "FLYNMUS1", 8), memoria_ = M32(esp + 20) == 0x1d357a0 && b && !disco && !memcmp(P(b), "OggS", 4);
    if ((!disco && !memoria_) || M32(esp + 12) || !m || cual(vf)) return O_1d341b0(esp, ecx, edx);
    pe_uso = 1; int r; uint64_t t0 = sceKernelGetProcessTimeWide(); int cor = memoria_ && !M32(ds + 0x2c0) && !g_sincortos; corto *c = cor ? corto_hay(P(b), M32(snd + 0x40)) : 0; fuente *f = 0; if (c) r = 0, g_cor_si++; else { g_cor_no++; f = abre_aparte(disco ? 0 : P(b), disco ? M32(b + 8) : 0, M32(snd + 0x40), M32(ds + 0x2c0), cor, &r, &c); } { uint32_t us = sceKernelGetProcessTimeWide() - t0; static int av; if (us > 3000 && av < 80) { av++; linea("sonido abierto en %.1f ms (%u bytes)", us / 1000.0, M32(snd + 0x40)); } }
    COGE(m); m->ds = ds; m->esc = m->lei = 0; m->fin = 0; m->toca = 0; if (!r && !m->an && !(m->an = malloc(AN))) r = -1; m->c = 0; m->dec = 0; if (!r) { if (c) { c->usos++; m->c = c; m->f = 0; m->o = 0; m->canales = c->vi.channels; } else { m->f = f; m->o = &f->o; m->canales = ov_info(m->o, -1)->channels; } __sync_synchronize(); m->vf = vf; g_mus_abre++; } else if (f && !c) f->ocupada = 0; DEJA(m); pe_uso = 0; FIN(r) }
uint64_t F_1d351c0(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d351c0(esp, ecx, edx); uint32_t n = M32(esp + 12), q; if (M32(esp + 16)) M32(M32(esp + 16)) = 0;
    /* se entrega siempre lo pedido (salvo al final): si dependiera de lo adelantada que va la otra tarea, el juego haria cosas distintas de una vez a otra */
    if (n > AN - 8192) n = AN - 8192; if (m->esc - m->lei < n && !m->fin) { g_mus_espera++; COGE(m); while (m->esc - m->lei < n && !m->fin && avanza(m)) ; DEJA(m); }
    __sync_synchronize(); q = m->esc - m->lei; if (!q) FIN(m->fin < 0 ? m->fin : 0) uint32_t j = m->lei % AN; if (n > q) n = q; if (n > AN - j) n = AN - j; n -= n % (2 * m->canales); memcpy(P(M32(esp + 8)), m->an + j, n); __sync_synchronize(); m->lei += n; m->toca += n / (2 * m->canales); sceKernelSignalSema(aviso, 1); FIN(n) }
/* saltar a otro punto: se tira lo adelantado */
static int corto_salta(mus *m, int64_t p) { if (p < 0 || p > m->c->total) return OV_EINVAL; m->esc = m->lei = 0; m->fin = 0; m->dec = p * 2 * m->canales; m->toca = p; return 0; }
/* saltar a un byte del archivo no se puede con lo guardado: pasa a tener descompresor propio */
static void corto_deja(mus *m) { while (pe_uso && !pe_hecho) sceKernelDelayThread(100); corto *c = m->c; int r; fuente *f = abre(c->mem, 0, c->tam, 0, &r); if (!r) { m->f = f; m->o = &f->o; m->c = 0; c->usos--; } }
#define SALTA(m, e) { COGE(m); int r = e; m->esc = m->lei = 0; m->fin = 0; m->toca = ov_pcm_tell(m->o); DEJA(m); FIN(r) }
uint64_t F_1d34d10(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d34d10(esp, ecx, edx); if (m->c) { COGE(m); corto_deja(m); DEJA(m); if (m->c) FIN(OV_EINVAL) } SALTA(m, ov_raw_seek(m->o, M64(esp + 8))) }
uint64_t F_1d341f0(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d341f0(esp, ecx, edx); if (m->c) { COGE(m); int r = corto_salta(m, M64(esp + 8)); DEJA(m); FIN(r) } SALTA(m, ov_pcm_seek(m->o, M64(esp + 8))) }
uint64_t F_1d35340(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d35340(esp, ecx, edx); if (m->c) { double s = (int64_t)M64(esp + 8) / 1000.0; COGE(m); int r = s < 0 || s >= (double)m->c->total / m->c->vi.rate ? OV_EINVAL : corto_salta(m, (int64_t)(s * m->c->vi.rate)); DEJA(m); FIN(r) } SALTA(m, ov_time_seek(m->o, (int64_t)M64(esp + 8) / 1000.0)) }
uint64_t F_1d34120(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d34120(esp, ecx, edx); vorbis_info *v = m->c ? &m->c->vi : ov_info(m->o, M32(esp + 8)); g_re[1] = ecx; g_esp = esp + 4; return RET(U(v), edx); }
uint64_t F_1d34c90(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d34c90(esp, ecx, edx); if (m->c) FIN(m->c->total) FIN(ov_pcm_total(m->o, M32(esp + 8))) }
uint64_t F_1d34c70(uint32_t esp, uint32_t ecx, uint32_t edx) { mus *m = cual(M32(esp + 4)); if (!m) return O_1d34c70(esp, ecx, edx); FIN(m->toca) }
uint64_t F_1d34010(uint32_t esp, uint32_t ecx, uint32_t edx) { uint32_t vf = M32(esp + 4); mus *m = vf ? cual(vf) : 0; if (!m) return O_1d34010(esp, ecx, edx); COGE(m); m->vf = 0; if (m->c) m->c->usos--, m->c = 0; else if (m->f->guardada) m->f->ocupada = 0; else ov_clear(m->o), free(m->f); m->o = 0; m->f = 0; DEJA(m); memset(P(vf), 0, 0x298); FIN(0) }

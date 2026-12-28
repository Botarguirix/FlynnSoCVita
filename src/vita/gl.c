/* Dibujo en la consola con vitaGL de lo que el juego pide a Direct3D. Codigo propio.
 * Todo se pinta en texturas (tambien la pantalla) con la fila 0 arriba, como en Direct3D; al presentar se copia a la pantalla. */
#include "../plataforma/d3d.h"
#include <malloc.h>
/* lo de este archivo trabaja con la copia del estado que trae cada orden de la cola (cola.c) */
extern estado g_est; void gpu_espera(void), cola_ini(void); extern uint32_t f_espera;
static inline const float *matriz_r(void) { const float *m = (const float *)(g_est.vcb[0]->d + g_est.vs->mvp); static float t[16]; if (!g_est.vs->gir) return m; for (int i = 0; i < 16; i++) t[i] = m[i % 4 * 4 + i / 4]; return t; }
#define S g_est
#define matriz matriz_r
#include <psp2/display.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <vitaGL.h>
void nota(const char *f, ...); void vuelca(void); void mando(void); void fin(int c); extern int g_huellas;
#include <math.h>
static inline uint32_t U32F(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
typedef struct { GLuint tex, fbo; int w, h, filtro, rep, visto, sala; uint32_t bytes; uint8_t *mapa; /* de las paginas: por cuadro de 16x16, 0 vacio, 1 mezcla, 2 opaco */ } gt; /* lo que cuelga de com.gpu */
uint32_t g_ndib; static uint32_t npag, nsub; static uint64_t t_pag;
static uint32_t f_pinta, f_copia, f_subidas, f_mez0, a_pinta, a_espera; static int n_lentos; /* reparto del frame, para apuntar los lentos */

/* Cajones de 16 MiB para las paginas: 4 en la memoria grafica y 4 en la normal (la grafica tambien la lee). Las paginas miden potencias de 2 y se ponen
 * en multiplos de su tamanio, asi que la memoria nunca se trocea. */
enum { NCAJ = 8, CAJVRAM = 4 }; static uint8_t *cajon[NCAJ]; static com *ocupa[NCAJ][16]; static int usado[NCAJ][16]; /* por MiB: quien esta y ultimo frame en que se uso */
#define VRAMGL (40 << 20) /* lo que gestiona vitaGL: lienzos, pantalla y profundidad */
#define RAMGL (24 << 20)
static com *pags[64]; static uint32_t bpag;

void memoria(const char *t) { SceKernelFreeMemorySizeInfo f = {sizeof f}; sceKernelGetFreeMemorySize(&f); struct mallinfo m = mallinfo(); nota("MEMORIA %s: libre de usuario %d KiB, grafica %d KiB, contigua %d KiB; monton pedido %u KiB, usado %u KiB", t, f.size_user >> 10, f.size_cdram >> 10, f.size_phycont >> 10, (unsigned)m.arena >> 10, (unsigned)m.uordblks >> 10); }

/* ---- sombreadores */
static const char VS[] = "attribute vec3 in_Position; attribute vec4 in_Colour; attribute vec2 in_TextureCoord; uniform mat4 m; uniform vec4 niebla; varying vec2 v_vTexcoord; varying vec4 v_vColour; varying float v_niebla;\n"
    "void main() { vec4 p = m * vec4(in_Position, 1.0); gl_Position = vec4(p.x, -p.y, 0.0, p.w); v_vTexcoord = in_TextureCoord; v_vColour = in_Colour; v_niebla = clamp(niebla.x + niebla.y * in_Position.z, 0.0, 1.0); }\n";
/* el sombreador base se monta segun lo que pida cada dibujo: en esta grafica, solo llevar "discard" ya impide ahorrarse los pixeles tapados */
static void fuente(char *f, int con_tex, int prueba, int niebla) { snprintf(f, 700, "precision mediump float; varying vec4 v_vColour; %s%s%svoid main() { vec4 c = v_vColour%s; %sgl_FragColor = %s; }\n",
    con_tex ? "varying vec2 v_vTexcoord; uniform sampler2D gm_BaseTexture; " : "", niebla ? "varying float v_niebla; uniform vec4 nieblacol; " : "", prueba ? "uniform vec4 prueba; " : "",
    con_tex ? " * texture2D(gm_BaseTexture, v_vTexcoord)" : "", prueba ? "if (c.a < prueba.x) discard; " : "", niebla ? "vec4(mix(c.rgb, nieblacol.rgb, v_niebla * nieblacol.a), c.a)" : "c"); }
static const char VSP[] = "attribute vec3 in_Position; attribute vec2 in_TextureCoord; varying vec2 v_vTexcoord; void main() { gl_Position = vec4(in_Position, 1.0); v_vTexcoord = in_TextureCoord; }\n";
static const char PSP_[] = "precision mediump float; varying vec2 v_vTexcoord; uniform sampler2D gm_BaseTexture; void main() { gl_FragColor = vec4(texture2D(gm_BaseTexture, v_vTexcoord).rgb, 1.0); }\n";
static GLuint act_p = ~0u;
typedef struct { uint32_t hash; GLuint p; GLint m, niebla, nieblacol, prueba; int propio, nu; struct { GLint l; int off, tam, ent; } u[12]; } prog; static prog pr[24]; static int npr;
static GLuint hazp(const char *v, const char *f, const char *n) { GLuint p = glCreateProgram(), qs[2]; const char *s[2] = {v, f}; for (int i = 0; i < 2; i++) { GLuint q = glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER); glShaderSource(q, 1, &s[i], 0); glCompileShader(q); GLint ok = 0; glGetShaderiv(q, GL_COMPILE_STATUS, &ok); if (!ok) { char t[600] = ""; glGetShaderInfoLog(q, 600, 0, t); nota("sombreador %s %d: %s", n, i, t); } glAttachShader(p, q); qs[i] = q; }
    glBindAttribLocation(p, 0, "in_Position"); glBindAttribLocation(p, 1, "in_Colour"); glBindAttribLocation(p, 2, "in_TextureCoord"); glLinkProgram(p); GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { char t[600] = ""; glGetProgramInfoLog(p, 600, 0, t); nota("union %s: %s", n, t); } for (int i = 0; i < 2; i++) glDeleteShader(qs[i]); return p; }
/* variables sueltas de un sombreador del juego, segun su tabla RDEF: nombre, posicion y tamano dentro de las constantes */
static void variables(prog *q, const uint8_t *b) { const uint32_t *h = (void *)b; for (uint32_t i = 0; i < h[7]; i++) { const uint8_t *c = b + h[8 + i]; if (M32(c) != 0x46454452) continue; const uint8_t *r = c + 8; for (uint32_t k = 0; k < M32(r); k++) { const uint8_t *x = r + M32(r + 4) + 24 * k; int paso = M8(r + 17) >= 5 ? 40 : 24;
        for (uint32_t j = 0; j < M32(x + 4) && q->nu < 12; j++) { const uint8_t *w = r + M32(x + 8) + paso * j; if (!(M32(w + 12) & 2)) continue; const char *n = (char *)r + M32(w); if (*n == '_') n++; GLint l = glGetUniformLocation(q->p, n); if (l == -1) { nota("  sin variable %s", n); continue; } q->u[q->nu].l = l; q->u[q->nu].off = M32(w + 4); q->u[q->nu].tam = M32(w + 8); q->u[q->nu++].ent = M16(r + M32(w + 16) + 2) == 1; } } } }
static prog *programa(com *s) { if (s->uso) return &pr[s->uso - 1]; for (int i = 0; i < npr; i++) if (pr[i].hash == s->hash) { s->uso = i + 1; return &pr[i]; } if (npr == 24) return &pr[0]; prog *q = &pr[npr++]; s->uso = npr; q->hash = s->hash;
    static const struct { uint32_t h; int n; } J[] = {{0x4a517b86, 0}, {0xe0ad1e50, 1}, {0x286308b9, 2}, {0x31af56cd, 3}, {0x641f6710, 4}, {0x6fe2456a, 5}}; int n = -1; for (int i = 0; i < 6; i++) if (J[i].h == s->hash) n = J[i].n;
    if (n < 0) return q;
    if (n >= 0) { char r[300]; snprintf(r, 300, "%s/sombras/%d.frag", g_dir_juego, n); FILE *f = fopen(r, "rb"); char *t = calloc(1, 32768); strcpy(t, "#define v_texcoord v_vTexcoord\n"); if (f) { fread(t + strlen(t), 1, 32000, f); fclose(f); } else nota("FALTA %s", r); q->propio = 1; q->p = hazp(VS, t, r); free(t); variables(q, s->cod); }
    q->m = glGetUniformLocation(q->p, "m"); q->niebla = glGetUniformLocation(q->p, "niebla"); glUseProgram(q->p); act_p = q->p; GLint l = glGetUniformLocation(q->p, "gm_BaseTexture"); if (l != -1) glUniform1i(l, 0); l = glGetUniformLocation(q->p, n == 1 ? "u_sLight" : "u_palTexture"); if (n >= 1 && n <= 4 && l != -1) glUniform1i(l, 1); nota("sombreador %08x listo (%d), frame %d", s->hash, n, g_frame); return q; }

static prog *sombra_base(uint32_t hash, int prueba, int niebla) { static prog v[2][2][2]; int con_tex = hash != 0x98929d06; prog *q = &v[con_tex][prueba][niebla]; if (q->p) return q;
    char f[700]; fuente(f, con_tex, prueba, niebla); q->p = hazp(VS, f, "base"); q->m = glGetUniformLocation(q->p, "m"); q->niebla = glGetUniformLocation(q->p, "niebla"); q->nieblacol = glGetUniformLocation(q->p, "nieblacol"); q->prueba = glGetUniformLocation(q->p, "prueba"); glUseProgram(q->p); act_p = q->p; if (con_tex) { GLint l = glGetUniformLocation(q->p, "gm_BaseTexture"); if (l != -1) glUniform1i(l, 0); } nota("base textura %d descarte %d niebla %d, frame %d", con_tex, prueba, niebla, g_frame); return q; }

/* ---- transparencia de las paginas (DXT5), por cuadros de 16x16 puntos */
static void mapa_pagina(const uint8_t *b, int w, int h, uint8_t *m) {
    for (int y = 0; y < h / 16; y++) for (int x = 0; x < w / 16; x++) { int vacio = 1, opaco = 1;
        for (int by = 0; by < 4 && (vacio || opaco); by++) for (int bx = 0; bx < 4 && (vacio || opaco); bx++) { const uint8_t *p = b + ((y * 4 + by) * (size_t)(w / 4) + x * 4 + bx) * 16;
            int a0 = p[0], a1 = p[1], v[8] = {a0, a1}; for (int i = 2; i < 8; i++) v[i] = a0 > a1 ? ((8 - i) * a0 + (i - 1) * a1) / 7 : i < 6 ? ((6 - i) * a0 + (i - 1) * a1) / 5 : i == 6 ? 0 : 255;
            uint64_t q = 0; memcpy(&q, p + 2, 6); if (!q) { if (a0) vacio = 0; if (a0 != 255) opaco = 0; continue; }
            for (int i = 0; i < 16; i++, q >>= 3) { int a = v[q & 7]; if (a) vacio = 0; if (a != 255) opaco = 0; } }
        *m++ = vacio ? 0 : opaco ? 2 : 1; } }

/* ---- texturas */
static GLuint blanca, tvacia, cop; static GLuint act_t[2], act_f = ~0u; static int uni = -1;
static void pon_tex(int k, GLuint t) { if (act_t[k] == t) return; if (uni != k) glActiveTexture(GL_TEXTURE0 + k), uni = k; glBindTexture(GL_TEXTURE_2D, t); act_t[k] = t; }
static void pon_fbo(GLuint f) { if (act_f != f) glBindFramebuffer(GL_FRAMEBUFFER, f), act_f = f; }
static gt *G(com *c) { if (!c->gpu) { gt *g = calloc(1, sizeof *g); g->filtro = g->rep = -1; c->gpu = g; } return c->gpu; }
static void quita_pag(int i) { com *c = pags[i]; gt *g = c->gpu; for (int k = 0; k < NCAJ * 16; k++) if (ocupa[0][k] == c) ocupa[0][k] = 0, usado[0][k] = g->visto; if (act_t[0] == g->tex) act_t[0] = 0; if (act_t[1] == g->tex) act_t[1] = 0; glDeleteTextures(1, &g->tex); free(g->mapa); g->mapa = 0; bpag -= g->bytes; g->tex = 0; g->bytes = 0; g->filtro = g->rep = -1; pags[i] = 0; }
static struct { GLuint tex, fbo; int w, h; } libres[32]; static int nlib; /* destinos de dibujo sin uso, para no crear mas */
static com *lien[128]; extern int sala(void);
void gpu_libera(com *c) { if (c->tipo == T_BUF) return; gpu_espera(); gt *g = c->gpu; if (!g) return; for (int i = 0; i < 128; i++) if (lien[i] == c) lien[i] = 0; for (int i = 0; i < 64; i++) if (pags[i] == c) quita_pag(i); if (g->fbo && nlib < 32) { libres[nlib].tex = g->tex; libres[nlib].fbo = g->fbo; libres[nlib].w = g->w; libres[nlib++].h = g->h; } else if (g->tex) { if (act_t[0] == g->tex) act_t[0] = 0; if (act_t[1] == g->tex) act_t[1] = 0; glDeleteTextures(1, &g->tex); } free(g); c->gpu = 0; }
extern int g_letra, g_letra_an, g_letra_al; enum { PAG_LETRA = 13 }; /* la pagina de letras japonesas presta su sitio a la letra elegida (letra.c) */
/* Una pagina se lee por tiras de 1 MiB y se coloca directamente en su sitio de la memoria grafica: nunca hace falta un hueco del tamanio de la pagina
 * (tras muchas salas no lo habia y se pintaba con lo que quedara de otra). Si aun asi no cabe, no se pinta y se reintenta en el frame siguiente. */
enum { TIRA = 1 << 20 }; static uint8_t tira[TIRA] __attribute__((aligned(64))); static uint32_t nfallo;
extern void SwizzleTexData128Bpp(uint8_t *dst, uint8_t *src, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t paso, uint32_t lado); /* de vitaGL: orden interno de la grafica */
static uint8_t *sitio(com *c, uint32_t n) { int u = n >> 20 ? n >> 20 : 1, mj = -1; long mc = 0; for (int k = 0; k < NCAJ; k++) if (cajon[k]) { int vacio = 1; for (int q = 0; q < 16; q++) if (ocupa[k][q]) vacio = 0;
        for (int q = 0; q < 16; q += u) { long v = 0; for (int e = q; e < q + u; e++) { com *o = ocupa[k][e]; long f = o ? G(o)->visto : usado[k][e]; if (f + 3 >= g_frame && (o || f > 0)) { v = -1; break; } if (o && f + 1 > v) v = f + 1; } /* en uso, o la grafica aun puede estar leyendolo */
            if (v < 0) continue; v = v * 4 + (vacio ? 2 : 0) + (k >= CAJVRAM); if (mj < 0 || v < mc) mj = k * 16 + q, mc = v; } }
    if (mj < 0) return 0; for (int e = mj; e < mj + u; e++) if (ocupa[0][e]) { com *o = ocupa[0][e]; for (int i = 0; i < 64; i++) if (pags[i] == o) quita_pag(i); }
    for (int e = mj; e < mj + u; e++) ocupa[0][e] = c; return cajon[mj / 16] + (mj % 16 << 20); }
static void pagina(com *c, gt *g) { uint64_t t0 = sceKernelGetProcessTimeWide(); int le = c->pag - 1 == PAG_LETRA && g_letra, an = le ? g_letra_an : c->w, al = le ? g_letra_al : c->h; uint32_t n = an * al, k = 0;
    uint8_t *d = sitio(c, n); if (!d) { if (nfallo++ % 60 == 0) nota("pagina %d: sin sitio para %u MiB, frame %d, en uso %u MiB; se reintenta [VMEM-bound]", c->pag - 1, n >> 20, g_frame, bpag >> 20); return; }
    static const uint32_t cero[4]; glGenTextures(1, &g->tex); pon_tex(0, g->tex); if (uni != 0) glActiveTexture(GL_TEXTURE0), uni = 0; glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, cero); /* vitaGL cree que es de 2x2; por debajo apunta al cajon */
    int e = sceGxmTextureInitSwizzled(vglGetGxmTexture(GL_TEXTURE_2D), d, SCE_GXM_TEXTURE_FORMAT_UBC3_ABGR, an, al, 0);
    char r[300]; snprintf(r, 300, le ? "%s/letras/%d.dxt" : "%s/tex/%d.dxt", g_dir_juego, le ? g_letra : c->pag - 1); SceUID f = sceIoOpen(r, SCE_O_RDONLY, 0); if (!le) g->mapa = malloc((an / 16) * (al / 16));
    uint32_t fila = an * 4, filas = TIRA / fila & ~3u, tot = al / 4; /* filas de cuadros de 4x4 puntos */
    for (uint32_t y = 0; y < tot && f >= 0; y += filas) { uint32_t h = filas < tot - y ? filas : tot - y, q = 0; while (q < h * fila) { int l = sceIoRead(f, tira + q, h * fila - q); if (l <= 0) break; q += l; } k += q; if (q < h * fila) break;
        SwizzleTexData128Bpp(d, tira, 0, y, an / 4, h, an / 4, (an < al ? an : al) / 4); if (g->mapa) mapa_pagina(tira, an, h * 4, g->mapa + y / 4 * (an / 16)); }
    if (f >= 0) sceIoClose(f); if (k < n) { nota("pagina %d: leidos %u de %u", c->pag - 1, k, n); free(g->mapa); g->mapa = 0; }
    g->bytes = n; bpag += n; for (int i = 0; i < 64; i++) if (!pags[i]) { pags[i] = c; break; } npag++; t_pag += sceKernelGetProcessTimeWide() - t0;
    if (g_verboso || e) nota("pagina %d %dx%d en %.1f ms, frame %d, en uso %u MiB, error %x", c->pag - 1, c->w, c->h, (sceKernelGetProcessTimeWide() - t0) / 1000.0, g_frame, bpag >> 20, e); }
/* El juego pierde lienzos al cambiar de algunas salas (los de las luces). Los de una sala anterior que llevan 5 s sin usarse se reciclan;
 * si alguno volviera a usarse, destino() le da otro. La consola solo admite unos 48 a la vez. */
static void recicla(void) { if (g_frame % 60) return; int s = sala(); for (int i = 0; i < 128; i++) { com *c = lien[i]; gt *g = c ? c->gpu : 0; if (!g || !g->fbo || c == g_back || g->sala == s || g->visto + 300 > g_frame) continue; lien[i] = 0;
        if (nlib < 32) { libres[nlib].tex = g->tex; libres[nlib].fbo = g->fbo; libres[nlib].w = g->w; libres[nlib++].h = g->h; } else { if (act_t[0] == g->tex) act_t[0] = 0; if (act_t[1] == g->tex) act_t[1] = 0; if (act_f == g->fbo) act_f = ~0u; glDeleteFramebuffers(1, &g->fbo); glDeleteTextures(1, &g->tex); }
        g->tex = g->fbo = 0; g->filtro = g->rep = -1; } }
static void destino(com *c) { gt *g = G(c); if (!g->fbo) { for (int i = 0; i < nlib; i++) if (libres[i].w == c->w && libres[i].h == c->h) { g->tex = libres[i].tex; g->fbo = libres[i].fbo; libres[i] = libres[--nlib]; g->filtro = g->rep = -1; break; }
        if (!g->fbo) { glGenTextures(1, &g->tex); pon_tex(0, g->tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, c->w, c->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0); glGenFramebuffers(1, &g->fbo); pon_fbo(g->fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g->tex, 0); nota("superficie %dx%d, estado %x, frame %d", c->w, c->h, glCheckFramebufferStatus(GL_FRAMEBUFFER), g_frame); } g->w = c->w; g->h = c->h; c->sucia = 0; for (int i = 0; i < 128; i++) if (!lien[i]) { lien[i] = c; break; } } g->visto = g_frame; g->sala = sala(); }
static void usa(int k, com *c, com *mu) { if (!c) { pon_tex(k, blanca); return; } gt *g = G(c); if (c->pag) { if (!g->tex) pagina(c, g); g->visto = g_frame; } else if (c->uso & 0x20) destino(c); else if (!g->tex || c->sucia) { if (!g->tex) glGenTextures(1, &g->tex); pon_tex(k, g->tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, c->w, c->h, 0, c->fmt == 87 ? GL_BGRA : GL_RGBA, GL_UNSIGNED_BYTE, c->px); c->sucia = 0; nsub++; f_subidas++; }
    if (!g->tex) { pon_tex(k, tvacia); return; } pon_tex(k, g->tex); int fi = mu && (mu->desc[0] & 0x14) ? 1 : 0, /* bit 0: solo niveles; 2: ampliar; 4: reducir */ re = mu && mu->desc[1] == 1; if (g->filtro != fi || g->rep != re) { if (uni != k) glActiveTexture(GL_TEXTURE0 + k), uni = k; g->filtro = fi; g->rep = re; glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, fi ? GL_LINEAR : GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, fi ? GL_LINEAR : GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, re ? GL_REPEAT : GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, re ? GL_REPEAT : GL_CLAMP_TO_EDGE); } }

static int g_dibf = -1; /* con el archivo "dibujos": anota cada dibujo de ese frame */
static int g_pasos; /* con el archivo "pasos": espera a la GPU y apunta tras cada orden */
#define PASO(...) do { if (g_pasos && g_frame < 40) { glFinish(); nota(__VA_ARGS__); } } while (0)
/* ---- dibujo */
static GLenum fac(int m) { static const GLenum F[] = {GL_ONE, GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR, GL_SRC_ALPHA_SATURATE}; return m >= 0 && m < 12 ? F[m] : GL_ONE; }
static GLenum ope(int o) { return o == 2 ? GL_FUNC_SUBTRACT : o == 3 ? GL_FUNC_REVERSE_SUBTRACT : o == 4 ? GL_MIN : o == 5 ? GL_MAX : GL_FUNC_ADD; }
static int mez_ = -1, masc_ = -1, rec_ = -1; static uint32_t me_[6];
static void mascara(int m) { if (m != masc_) glColorMask(m & 1, m >> 1 & 1, m >> 2 & 1, m >> 3 & 1), masc_ = m; } static void recorte(int r) { if (r != rec_) { if (r) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST); rec_ = r; } }
/* 30 o 45 imagenes con la logica a 60: en los frames omitidos no se pinta ni la pantalla ni el lienzo del juego; el resto de destinos si, porque pueden durar varios frames */
int g_omite; int omitido(com *t) { return g_omite && t && (t == g_back || (t->w == g_back->w && t->h == g_back->h)); }
void gpu_letra(void) { gpu_espera(); for (int i = 0; i < 64; i++) if (pags[i] && pags[i]->pag - 1 == PAG_LETRA) quita_pag(i); }
void gl_limpia(com *t, const float *c) { destino(t); pon_fbo(G(t)->fbo); recorte(0); mascara(15); glClearColor(c[0], c[1], c[2], c[3]); glClear(GL_COLOR_BUFFER_BIT); PASO("  limpia %dx%d", t->w, t->h); }
static com *pend; static void suelta(void);
void gl_copia(com *d, int dx, int dy, com *s, int x, int y, int w, int h) { if (pend && (s == g_back || d == pend)) suelta(); uint64_t tc = sceKernelGetProcessTimeWide(); destino(s); pon_fbo(G(s)->fbo); usa(0, d, 0); if (uni != 0) glActiveTexture(GL_TEXTURE0), uni = 0; glCopyTexSubImage2D(GL_TEXTURE_2D, 0, dx, dy, x, y, w, h); f_copia += sceKernelGetProcessTimeWide() - tc; }
static void punteros(const uint8_t *vb, int op_, int oc, int ot) { glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, S.vstride, vb + op_); if (oc >= 0) glEnableVertexAttribArray(1), glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, S.vstride, vb + oc); else { glDisableVertexAttribArray(1); glVertexAttrib4f(1, 1, 1, 1, 1); }
    if (ot >= 0) glEnableVertexAttribArray(2), glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, S.vstride, vb + ot); else { glDisableVertexAttribArray(2); glVertexAttrib2f(2, 0, 0); } }
static void mezcla_si(int m) { if (m != mez_) { if (m) glEnable(GL_BLEND); else glDisable(GL_BLEND); mez_ = m; } }
/* Recorte de pixeles repetidos, para dibujos con la mezcla normal (se ve igual):
 * - un rectangulo del todo transparente no se pinta;
 * - de los rectangulos grandes, los trozos vacios de la imagen se saltan y los opacos se pintan sin mezcla,
 *   y asi la grafica no pinta lo que queda tapado debajo. */
#define MAXV 12288
static uint8_t *sal; static int nsal, msal; static int g_sinrecorte; static uint32_t g_saltados, g_partidos, g_directos, g_fuera, g_cajas; static uint64_t t_rec;
static void vacia(int op_, int oc, int ot) { if (!nsal) return; mezcla_si(msal); punteros(sal, op_, oc, ot); glDrawArrays(GL_TRIANGLES, 0, nsal); nsal = 0; }
static uint8_t *hueco(int mezclado, int cuantos, int op_, int oc, int ot) { if (nsal && (mezclado != msal || nsal + cuantos > MAXV)) vacia(op_, oc, ot); msal = mezclado; uint8_t *r = sal + nsal * S.vstride; nsal += cuantos; return r; }
typedef struct { int c, a, b, fila; } tramo;
static void trozos(const uint8_t *q, const uint8_t *mapa, int W, int H, float xa, float xb, float ya, float yb, float ua, float ub, float va, float vb_, float U0, float U1, float V0, float V1, int solido, int op_, int oc, int ot) {
    int tx0 = (int)(U0 / 16), tx1 = (int)ceilf(U1 / 16), ty0 = (int)(V0 / 16), ty1 = (int)ceilf(V1 / 16); if (tx0 < 0) tx0 = 0; if (ty0 < 0) ty0 = 0; if (tx1 > W / 16) tx1 = W / 16; if (ty1 > H / 16) ty1 = H / 16;
    static tramo act[2][260]; int nact = 0, cual = 0; /* tramos que vienen de filas anteriores */
    static struct { float u0, v0, u1, v1; } caja[2][1024]; int nc[2] = {0, 0};
    for (int ty = ty0; ty <= ty1; ty++) { tramo *an = act[cual], *ac = act[!cual]; int nac = 0, j = 0;
        if (ty < ty1) for (int tx = tx0; tx < tx1;) { int c = mapa[ty * (W / 16) + tx], f = tx + 1; if (c == 2 && !solido) c = 1; while (f < tx1) { int d = mapa[ty * (W / 16) + f]; if (d == 2 && !solido) d = 1; if (d != c) break; f++; } if (c && nac < 260) ac[nac].c = c, ac[nac].a = tx, ac[nac].b = f, ac[nac++].fila = ty; tx = f; }
        /* los dos van en orden: un tramo igual que en la fila anterior se alarga; el que no sigue, se cierra */
        for (int i = 0; i < nact; i++) { while (j < nac && ac[j].a < an[i].a) j++; if (j < nac && ac[j].a == an[i].a && ac[j].b == an[i].b && ac[j].c == an[i].c) { ac[j].fila = an[i].fila; continue; }
            int k = an[i].c != 2; if (nc[k] == 1024) goto entero; float a = an[i].a * 16.f, b = an[i].b * 16.f, c = an[i].fila * 16.f, d = ty * 16.f; caja[k][nc[k]].u0 = a > U0 ? a : U0; caja[k][nc[k]].u1 = b < U1 ? b : U1; caja[k][nc[k]].v0 = c > V0 ? c : V0; caja[k][nc[k]++].v1 = d < V1 ? d : V1; }
        nact = nac; cual = !cual; }
    for (int k = 0; k < 2; k++) for (int i = 0; i < nc[k]; i++) { uint8_t *o = hueco(k, 6, op_, oc, ot); float u0 = caja[k][i].u0 / W, u1 = caja[k][i].u1 / W, v0 = caja[k][i].v0 / H, v1 = caja[k][i].v1 / H;
        float x0 = xa + (xb - xa) * (u0 - ua) / (ub - ua), x1 = xa + (xb - xa) * (u1 - ua) / (ub - ua), y0 = ya + (yb - ya) * (v0 - va) / (vb_ - va), y1 = ya + (yb - ya) * (v1 - va) / (vb_ - va);
        const float pu[6] = {u0, u1, u1, u1, u0, u0}, pv[6] = {v0, v0, v1, v1, v1, v0}, px[6] = {x0, x1, x1, x1, x0, x0}, py[6] = {y0, y0, y1, y1, y1, y0}; g_cajas++;
        for (int j = 0; j < 6; j++) { uint8_t *v = o + j * S.vstride; memcpy(v, q, S.vstride); memcpy(v + op_, &px[j], 4); memcpy(v + op_ + 4, &py[j], 4); memcpy(v + ot, &pu[j], 4); memcpy(v + ot + 4, &pv[j], 4); } }
    return;
entero: memcpy(hueco(1, 6, op_, oc, ot), q, 6 * S.vstride); }
static void pinta_recortado(const uint8_t *vb, uint32_t n, const gt *g, int W, int H, const float *m, int solido_vale, int op_, int oc, int ot) {
    static uint32_t paso; if (paso < S.vstride) { paso = S.vstride; sal = realloc(sal, (size_t)MAXV * paso); }
    int recta = m[1] == 0 && m[4] == 0 && m[3] == 0 && m[7] == 0 && m[15] > 0 && m[0] != 0 && m[5] != 0; /* camara sin giro ni perspectiva */
    for (uint32_t i = 0; i + 5 < n; i += 6) { const uint8_t *q = vb + i * S.vstride; int invisible = 1; for (int j = 0; j < 6; j++) if (q[j * S.vstride + oc + 3]) invisible = 0; if (invisible) { g_saltados++; continue; }
        float xa = 1e9, xb = -1e9, ya = 1e9, yb = -1e9; for (int j = 0; j < 6; j++) { const float *p = (const float *)(q + j * S.vstride + op_); if (p[0] < xa) xa = p[0]; if (p[0] > xb) xb = p[0]; if (p[1] < ya) ya = p[1]; if (p[1] > yb) yb = p[1]; }
        float vx0 = 0, vx1 = 0, vy0 = 0, vy1 = 0; /* lo que se ve, en las coordenadas del juego */
        if (recta) { vx0 = (-m[15] - m[12]) / m[0]; vx1 = (m[15] - m[12]) / m[0]; if (vx0 > vx1) { float t = vx0; vx0 = vx1; vx1 = t; } vy0 = (-m[15] - m[13]) / m[5]; vy1 = (m[15] - m[13]) / m[5]; if (vy0 > vy1) { float t = vy0; vy0 = vy1; vy1 = t; }
            if (xb <= vx0 || xa >= vx1 || yb <= vy0 || ya >= vy1) { g_fuera++; continue; } }
        if (recta && g && g->mapa) { float z = 0, ua = 0, ub = 0, va = 0, vc_ = 0; uint32_t col = M32(q + oc); int ok = 1, hay = 0;
            for (int j = 0; j < 6 && ok; j++) { const float *p = (const float *)(q + j * S.vstride + op_), *t = (const float *)(q + j * S.vstride + ot); int izq = p[0] == xa, arr = p[1] == ya; if (!j) z = p[2]; if (p[2] != z || M32(q + j * S.vstride + oc) != col || (!izq && p[0] != xb) || (!arr && p[1] != yb)) { ok = 0; break; }
                float *u = izq ? &ua : &ub, *v = arr ? &va : &vc_; int bu = izq ? 1 : 2, bv = arr ? 4 : 8; if ((hay & bu) && *u != t[0]) ok = 0; if ((hay & bv) && *v != t[1]) ok = 0; *u = t[0]; *v = t[1]; hay |= bu | bv; }
            /* solo se trocean los rectangulos grandes (mas de un 4 % de la pantalla), y solo su parte visible */
            if (ok && hay == 15 && ua != ub && va != vc_) { float cx0 = xa > vx0 ? xa : vx0, cx1 = xb < vx1 ? xb : vx1, cy0 = ya > vy0 ? ya : vy0, cy1 = yb < vy1 ? yb : vy1;
                if ((cx1 - cx0) * (cy1 - cy0) > 0.04f * (vx1 - vx0) * (vy1 - vy0)) { float u0 = ua + (ub - ua) * (cx0 - xa) / (xb - xa), u1 = ua + (ub - ua) * (cx1 - xa) / (xb - xa), v0 = va + (vc_ - va) * (cy0 - ya) / (yb - ya), v1 = va + (vc_ - va) * (cy1 - ya) / (yb - ya);
                    g_partidos++; trozos(q, g->mapa, W, H, xa, xb, ya, yb, ua, ub, va, vc_, (u0 < u1 ? u0 : u1) * W, (u0 < u1 ? u1 : u0) * W, (v0 < v1 ? v0 : v1) * H, (v0 < v1 ? v1 : v0) * H, solido_vale && (col >> 24) == 255, op_, oc, ot); continue; } } }
        memcpy(hueco(1, 6, op_, oc, ot), q, 6 * S.vstride); }
    vacia(op_, oc, ot); }

/* ---- copia final: lo ultimo que el juego hace es pasar su imagen entera a la pantalla; se salta ese paso intermedio */
static void copia_entera(GLuint tex, float ya) { const float v[20] = {-1, ya, 0, 0, 0, 1, ya, 0, 1, 0, -1, -ya, 0, 0, 1, 1, -ya, 0, 1, 1}; mascara(15); recorte(0); mezcla_si(0); glUseProgram(cop); act_p = cop; pon_tex(0, tex);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, v); glDisableVertexAttribArray(1); glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 20, v + 3); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
static void suelta(void) { if (!pend) return; com *c = pend; pend = 0; destino(g_back); pon_fbo(G(g_back)->fbo); glViewport(0, 0, g_back->w, g_back->h); copia_entera(G(c)->tex, -1); }
static int es_copia_entera(const uint8_t *vb, uint32_t n, const float *m, int op_, int oc, int ot) { if (n < 4 || n > 6 || ot < 0) return 0; int esq = 0;
    for (uint32_t i = 0; i < n; i++) { const float *v = (const float *)(vb + i * S.vstride + op_), *t = (const float *)(vb + i * S.vstride + ot); if (oc >= 0 && M32(vb + i * S.vstride + oc) != ~0u) return 0;
        float w = m[3] * v[0] + m[7] * v[1] + m[11] * v[2] + m[15], x = (m[0] * v[0] + m[4] * v[1] + m[8] * v[2] + m[12]) / w, y = (m[1] * v[0] + m[5] * v[1] + m[9] * v[2] + m[13]) / w;
        if (fabsf(fabsf(x) - 1) > .001f || fabsf(fabsf(y) - 1) > .001f || fabsf(t[0] - (x + 1) / 2) > .001f || fabsf(t[1] - (1 - y) / 2) > .001f) return 0; esq |= 1 << ((x > 0) + 2 * (y > 0)); }
    return esq == 15; }

void gl_pinta(uint32_t n) { uint64_t t_ = sceKernelGetProcessTimeWide();
    int op_ = 0, oc = -1, ot = -1; for (int i = 0; i < S.layout->ne; i++) { char s = S.layout->e[i].sem[0]; if (s == 'P') op_ = S.layout->e[i].off; else if (s == 'C' && oc < 0) oc = S.layout->e[i].off; else if (s == 'T' && ot < 0) ot = S.layout->e[i].off; }
    prog *q = programa(S.ps); const float *vc = (float *)S.vcb[0]->d; float ni[4] = {0}, nc[4] = {0}, pa[4] = {-1};
    if (!q->propio) { const float *vm = S.vcb[1] ? (float *)S.vcb[1]->d : 0, *pm = S.pcb[0] ? (float *)S.pcb[0]->d : 0; if (vm && U32F(vm[1])) { ni[0] = (vc[16 + 14] - vm[2]) * vm[3]; ni[1] = vc[16 + 10] * vm[3]; if (!(fabsf(ni[0]) < 1e9f)) ni[0] = 1; if (!(fabsf(ni[1]) < 1e9f)) ni[1] = 0; } if (pm && U32F(pm[0])) nc[0] = pm[1], nc[1] = pm[2], nc[2] = pm[3], nc[3] = 1; if (pm && U32F(pm[4])) pa[0] = pm[5] + 0.5f / 255; q = sombra_base(S.ps->hash, pa[0] >= 0, nc[3] > 0); }
    if (pend && S.rt == pend) suelta();
    destino(S.rt); usa(0, S.tex[0], S.samp[0]); if (q->propio) usa(1, S.tex[1], S.samp[1]); pon_fbo(G(S.rt)->fbo); if (act_p != q->p) glUseProgram(q->p), act_p = q->p;
    glViewport(S.vp[0], S.vp[1], S.vp[2], S.vp[3]); if (S.raster && S.raster->desc[7]) { recorte(1); int w = S.sc[2] - S.sc[0], h = S.sc[3] - S.sc[1]; glScissor(S.sc[0], S.sc[1], w > 0 ? w : 0, h > 0 ? h : 0); } else recorte(0);
    const uint32_t *b = S.blend ? S.blend->desc + 2 : 0; int mz = b && b[0]; if (mz != mez_) { if (mz) glEnable(GL_BLEND); else glDisable(GL_BLEND); mez_ = mz; } if (mz && memcmp(me_, b + 1, 24)) { glBlendFuncSeparate(fac(b[1]), fac(b[2]), fac(b[4]), fac(b[5])); glBlendEquationSeparate(ope(b[3]), ope(b[6])); memcpy(me_, b + 1, 24); } mascara(b ? b[7] & 15 : 15);
    if (q->m != -1) glUniformMatrix4fv(q->m, 1, GL_FALSE, matriz());
    if (!q->propio) { if (q->niebla != -1) glUniform4fv(q->niebla, 1, ni); if (q->nieblacol != -1) glUniform4fv(q->nieblacol, 1, nc); if (q->prueba != -1) glUniform4fv(q->prueba, 1, pa); }
    else if (S.pcb[0]) for (int i = 0; i < q->nu; i++) { const float *v = (float *)(S.pcb[0]->d + q->u[i].off); if (q->u[i].ent) glUniform1i(q->u[i].l, U32F(*v) != 0); else if (q->u[i].tam == 4) glUniform1fv(q->u[i].l, 1, v); else if (q->u[i].tam == 8) glUniform2fv(q->u[i].l, 1, v); else if (q->u[i].tam == 12) glUniform3fv(q->u[i].l, 1, v); else glUniform4fv(q->u[i].l, 1, v); }
    const uint8_t *vb = S.vb->d;
    const float *mm = matriz();
    if (S.rt == g_back) { if (!g_sinrecorte && !mz && !q->propio && pa[0] < 0 && nc[3] == 0 && S.tex[0] && !S.tex[0]->pag && (S.tex[0]->uso & 0x20) && S.tex[0]->w == g_back->w && S.tex[0]->h == g_back->h && S.topo >= 4 && es_copia_entera(vb, n, mm, op_, oc, ot)) { pend = S.tex[0]; g_directos++; f_pinta += sceKernelGetProcessTimeWide() - t_; return; } if (pend) { suelta(); destino(S.rt); usa(0, S.tex[0], S.samp[0]); pon_fbo(G(S.rt)->fbo); glViewport(S.vp[0], S.vp[1], S.vp[2], S.vp[3]); mascara(b ? b[7] & 15 : 15); mezcla_si(mz); glUseProgram(q->p); act_p = q->p; } }
    if (g_frame == g_dibf) { const float *m = matriz(); double area = 0; int k = S.topo == 5 ? (int)n : 6, amin = 255, q4 = 0; for (uint32_t i = 0; i + (k - 1) < n; i += k) { float x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9; for (int j = 0; j < k; j++) { const float *v = (const float *)(vb + (i + j) * S.vstride + op_); float w = m[3] * v[0] + m[7] * v[1] + m[11] * v[2] + m[15], x = (m[0] * v[0] + m[4] * v[1] + m[8] * v[2] + m[12]) / w, y = (m[1] * v[0] + m[5] * v[1] + m[9] * v[2] + m[13]) / w; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; if (oc >= 0) { int a = vb[(i + j) * S.vstride + oc + 3]; if (a < amin) amin = a; } }
                if (ot >= 0 && S.tex[0] && S.tex[0]->pag) { float u0 = 1e9, u1 = -1e9, v0 = 1e9, v1 = -1e9; int c0 = -1, igual = 1; for (int j = 0; j < k; j++) { const float *t = (const float *)(vb + (i + j) * S.vstride + ot); if (t[0] < u0) u0 = t[0]; if (t[0] > u1) u1 = t[0]; if (t[1] < v0) v0 = t[1]; if (t[1] > v1) v1 = t[1]; if (oc >= 0) { int cc = M32(vb + (i + j) * S.vstride + oc); if (c0 == -1) c0 = cc; else if (cc != c0) igual = 0; } } nota("q %d %.4f %.4f %.4f %.4f %.6f %.6f %.6f %.6f %d %08x", S.tex[0]->pag - 1, x0, y0, x1, y1, u0, v0, u1, v1, igual, (unsigned)c0); }
                if (x0 < -1) x0 = -1; if (x1 > 1) x1 = 1; if (y0 < -1) y0 = -1; if (y1 > 1) y1 = 1; if (x1 > x0 && y1 > y0) area += (x1 - x0) * (y1 - y0) / 4.0; q4++; }
        nota("dibujo n %u quads %d area %.0f%% de %dx%d(id %d%s) tex %d pag %d (%dx%d) ps %08x mezcla %d %u/%u alfa_min %d descarte %d niebla %.0f", n, q4, area * 100.0 * S.vp[2] * S.vp[3] / (S.rt->w * S.rt->h), S.rt->w, S.rt->h, S.rt->id, S.rt == g_back ? " pantalla" : "", S.tex[0] ? S.tex[0]->id : 0, S.tex[0] ? S.tex[0]->pag - 1 : -1, S.tex[0] ? S.tex[0]->w : 0, S.tex[0] ? S.tex[0]->h : 0, S.ps->hash, mz, mz ? b[1] : 0, mz ? b[2] : 0, amin, pa[0] >= 0, nc[3]); }
    /* mezcla normal (color y alfa que no cambia el destino con un punto transparente), sin "descartar" */
    int normal = !g_sinrecorte && !q->propio && pa[0] < 0 && mz && b[1] == 5 && b[2] == 6 && b[3] == 1 && (b[5] == 6 || b[5] == 2) && b[6] == 1 && oc >= 0;
    if (normal && S.topo == 4 && !(n % 6)) { gt *g = S.tex[0] && S.tex[0]->pag && ot >= 0 && !(S.samp[0] && (S.samp[0]->desc[0] & 0x14)) ? G(S.tex[0]) : 0; uint64_t tr = sceKernelGetProcessTimeWide(); pinta_recortado(vb, n, g, g ? S.tex[0]->w : 0, g ? S.tex[0]->h : 0, mm, b[4] == 2 || b[4] == 5, op_, oc, ot); t_rec += sceKernelGetProcessTimeWide() - tr; }
    else { punteros(vb, op_, oc, ot); glDrawArrays(S.topo == 5 ? GL_TRIANGLE_STRIP : S.topo == 1 ? GL_POINTS : S.topo == 2 ? GL_LINES : S.topo == 3 ? GL_LINE_STRIP : GL_TRIANGLES, 0, n); } PASO("  pinta %u ps %08x en %d (%dx%d) tex %d paso %d", n, S.ps->hash, S.rt->id, S.rt->w, S.rt->h, S.tex[0] ? S.tex[0]->id : 0, S.vstride); f_pinta += sceKernelGetProcessTimeWide() - t_; }

/* ---- pantalla: 960x540 centrado en 960x544 */
int g_foto, g_foto_va; uint64_t reloj_us(void) { return sceKernelGetProcessTimeWide(); }
static void foto(void) { static uint8_t b[960 * 544 * 4]; glReadPixels(0, 0, 960, 544, GL_RGBA, GL_UNSIGNED_BYTE, b); char r[300]; snprintf(r, 300, "%s/fotos", g_dir_juego); sceIoMkdir(r, 0777); snprintf(r, 300, g_foto ? "%s/fotos/s%03d.ppm" : "%s/fotos/f%05d.ppm", g_dir_juego, g_foto ? g_foto - 1 : g_frame); g_foto = 0; static uint8_t l[16 + 480 * 272 * 3]; int k = sprintf((char *)l, "P6 480 272 255\n"); /* a media resolucion y de un golpe */
    for (int y = 542; y >= 0; y -= 2) for (int x = 0; x < 960; x += 2, k += 3) memcpy(l + k, b + (y * 960 + x) * 4, 3); SceUID f = sceIoOpen(r, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666); if (f >= 0) sceIoWrite(f, l, k), sceIoClose(f); }
/* carga de cada nucleo desde la llamada anterior (de toda la consola): 100 menos el tiempo parado */
static void nucleos(void) { static uint64_t q0[4], t0; SceKernelSystemInfo i = {sizeof i}; if (sceKernelGetSystemInfo(&i) < 0) return; uint64_t t = sceKernelGetProcessTimeWide(), q[4]; int c[4] = {0};
    for (int k = 0; k < 4; k++) { memcpy(&q[k], &i.cpuInfo[k].idleClock, 8); if (t0 && t > t0) { int v = 100 - (int)((q[k] - q0[k]) * 100 / (t - t0)); c[k] = v < 0 ? 0 : v > 100 ? 100 : v; } q0[k] = q[k]; } if (t0) nota("  nucleos 0/1/2/3: %d/%d/%d/%d %% (mascara %x)", c[0], c[1], c[2], c[3], (unsigned)i.activeCpuMask); t0 = t; }
/* lo que de verdad se ve: cada vez que la pantalla cambia de imagen se cuentan los refrescos que aguanto la anterior */
static volatile uint32_t rep_n; static void en_pantalla(void *f) { static uint32_t ant; uint32_t v = sceDisplayGetVcount(); if (ant && v - ant > 1) rep_n += v - ant - 1; ant = v; }
static int cada_foto, lentos; static double sp; static uint64_t t_ant, t_fin; static float vt[100]; static double su, sc; static int nvt; static int cmpf(const void *a, const void *b) { return *(float *)a < *(float *)b ? -1 : 1; }
/* ---- imagenes por segundo: 60, 45 o 30 con la logica siempre a 60. En automatico baja sola en las salas que no llegan y vuelve al salir */
#include "mods.h"
int g_ips = 60; static uint8_t niv[512]; /* por sala: 0 a 60, 1 a 45, 2 a 30 */ static uint8_t esp_[512], bien; static int sube_f = -9999; /* tramos seguidos con tiempo de sobra que se piden para volver a subir: 2, y el doble cada vez que subir sale mal */
static void ritmo(int om) { static uint32_t debe; uint32_t v = sceDisplayGetVcount(); if (g_ips == 60) { debe = v; return; } debe++; if ((int)(v - debe) > 3) debe = v; if (!om) while ((int)(sceDisplayGetVcount() - debe) < -1) sceDisplayWaitVblankStart(); }
static void nivel_fps(float juego) { extern int sala(void); static int s0 = -1, n, quieto; static float su_, sj; static uint64_t ta; uint64_t t = sceKernelGetProcessTimeWide(); float ms = (t - ta) / 1000.f; ta = t; int s = g_mods_on ? sala() : -1; if (s < 0 || s > 511) s = 0; if (s != s0) { s0 = s; n = 0; su_ = sj = 0; quieto = 45; bien = 0; }
    int L = !g_mods_on || g_mods.fps == 1 ? 0 : g_mods.fps == 2 ? 1 : g_mods.fps == 3 ? 2 : niv[s]; if (quieto > 0) quieto--; else if (g_mods_on && !g_mods.fps) { su_ += ms > 40 ? 40 : ms; sj += juego > 40 ? 40 : juego; if (++n == 90) { float m = su_ / 90, j = sj / 90; if (m > 18.2f && L < 2) { niv[s] = ++L; nota("ritmo: sala %d a %d imagenes (media %.1f ms, juego %.1f) %s", s, L == 1 ? 45 : 30, m, j, j > 15.5f ? "[CPU-bound]" : "[GPU-bound]"); quieto = 20; bien = 0; if (g_frame - sube_f < 600 && esp_[s] < 32) esp_[s] = esp_[s] ? esp_[s] * 2 : 4; }
        else if (L && m < 17.2f && j < (L == 2 ? 10.5f : 12.5f)) { if (++bien >= (esp_[s] ? esp_[s] : 2)) { niv[s] = --L; bien = 0; sube_f = g_frame; quieto = 20; nota("ritmo: sala %d vuelve a %d imagenes (media %.1f ms, juego %.1f)", s, L ? 45 : 60, m, j); } } else bien = 0; n = 0; su_ = sj = 0; } }
    g_ips = L == 0 ? 60 : L == 1 ? 45 : 30; int f = g_frame + 1; g_omite = L == 0 ? 0 : L == 1 ? f % 4 == 3 : f & 1; if (g_foto || (cada_foto && f % cada_foto == 0)) g_omite = 0; }
void al_presentar(const uint32_t *px, int w, int h) { static FILE *hf; if (g_huellas) { if (!hf) { char r[300]; snprintf(r, 300, "%s/huella.txt", g_dir_juego); hf = fopen(r, "w"); } if (hf) { fprintf(hf, "%d %016llx\n", g_frame, (unsigned long long)g_huella); if (g_frame % 50 == 0) fflush(hf); } g_huella = 0; }
    extern void extras(void); gpu_espera(); PASO("presenta %d", g_frame); uint64_t t0 = sceKernelGetProcessTimeWide(); int om = g_omite; ritmo(om); recicla(); if (!om) { com *de = pend ? pend : g_back; pend = 0; destino(de); pon_fbo(0); recorte(0); mascara(15); mezcla_si(0); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glViewport(0, 0, 960, 544); copia_entera(G(de)->tex, 540 / 544.f); if ((cada_foto && g_frame % cada_foto == 0) || g_foto) foto(); PASO("  volcado"); vglSwapBuffers(GL_FALSE); PASO("  cambiado"); act_f = ~0u; } nivel_fps((t0 - t_fin) / 1000.f);
    uint64_t t1 = sceKernelGetProcessTimeWide(); if (t_ant) { vt[nvt++] = (t1 - t_ant) / 1000.f; su += vt[nvt - 1]; sc += (t0 - t_fin) / 1000.0; sp += (t1 - t0) / 1000.0; if (vt[nvt - 1] > 18) lentos++;
        extern uint32_t g_mezcla_us, g_es_n, g_es_us, g_otras_n, g_otras_us; static uint64_t cpu0; SceKernelThreadInfo ti = {sizeof ti}; uint64_t cpu = sceKernelGetThreadInfo(sceKernelGetThreadId(), &ti) >= 0 ? ti.runClocks : 0; if (vt[nvt - 1] > 25 && g_frame % 3 == 0) nota("  lento %d: el hilo principal trabajo %.1f ms; archivos %u (%.1f ms), otras tareas %u (%.1f ms)", g_frame, (cpu - cpu0) / 1000.0, g_es_n, g_es_us / 1000.0, g_otras_n, g_otras_us / 1000.0); cpu0 = cpu; g_es_n = g_es_us = g_otras_n = g_otras_us = 0; { void hilos_cpu(char *t, int n, int escribir); char t[300] = ""; int esc_ = vt[nvt - 1] > 25 && g_frame % 3 == 0; hilos_cpu(t, sizeof t, esc_); if (esc_) nota("  tareas:%s", t); } if (vt[nvt - 1] > 25 && n_lentos < 150 && g_frame > 2200) { n_lentos++; nota("lento %d: %.1f ms = juego %.1f (espera a pintar %.1f, dibujar %.1f, copiar %.1f, mezclar %.1f, subidas %u) + entregar %.1f", g_frame, vt[nvt - 1], (t0 - t_fin) / 1000.0, f_espera / 1000.0, f_pinta / 1000.0, f_copia / 1000.0, (g_mezcla_us - f_mez0) / 1000.0, f_subidas, (t1 - t0) / 1000.0); } a_pinta += f_pinta; a_espera += f_espera; f_pinta = f_copia = f_subidas = f_espera = 0; if (g_frame % 100 == 0) { nota("  pintar %.2f ms por frame, el juego espera %.2f", a_pinta / 1e5, a_espera / 1e5); a_pinta = a_espera = 0; } f_mez0 = g_mezcla_us; } t_ant = t1; if (g_frame == 1 || g_frame == 8) { void reparto(void); memoria("frame"); reparto(); } if (nvt == 100) { qsort(vt, 100, 4, cmpf); struct mallinfo mi = mallinfo(); nota("TIEMPO hasta %d: media %.2f mediana %.2f p95 %.2f max %.2f ms; juego %.2f ms; %u dibujos por frame; paginas leidas %u (%.0f ms), %u MiB en uso; montones %u MiB; VRAM libre %u MiB, RAM GL libre %u MiB", g_frame, su / 100, vt[50], vt[95], vt[99], sc / 100, g_ndib / 100, npag, t_pag / 1000.0, bpag >> 20, (unsigned)mi.uordblks >> 20, (unsigned)vglMemFree(VGL_MEM_VRAM) >> 20, (unsigned)vglMemFree(VGL_MEM_RAM) >> 20); { extern uint32_t g_mus_us, g_mus_espera, g_mezcla_us, g_son_us, g_son_vacios, g_mez2_us, g_mez_llena; int g_mez_modo_visto(void); extern uint32_t g_cor_si, g_cor_no, cortos_kib(void); nota("  sonido por frame: mezcla %.2f ms y copia %.2f (nucleo del juego), mezclador %.2f ms (nucleo 1), musica %.2f ms (otro nucleo); esperas a la musica %u, huecos %u, lleno %u; efectos guardados %u KiB, abiertos %u hechos y %u nuevos", g_mezcla_us / 1e5, g_mez_modo_visto() ? 0 : g_son_us / 1e5, g_mez2_us / 1e5, g_mus_us / 1e5, g_mus_espera, g_son_vacios, g_mez_llena, cortos_kib(), g_cor_si, g_cor_no); g_cor_si = g_cor_no = g_mez2_us = g_mez_llena = 0; g_mezcla_us = g_son_us = g_mus_us = g_mus_espera = g_son_vacios = 0; f_mez0 = 0; } nota("  recorte por 100 frames: %u invisibles, %u fuera, %u grandes partidos en %u trozos, %u copias ahorradas; %.2f ms por frame en esos dibujos", g_saltados, g_fuera, g_partidos, g_cajas, g_directos, t_rec / 1e5); g_saltados = g_partidos = g_directos = g_fuera = g_cajas = 0; t_rec = 0; nota("  pantalla: %u refrescos con la imagen repetida por cada 100 imagenes", rep_n); rep_n = 0; nota("  frames tarde %d de 100; entrega a la grafica %.2f ms", lentos, sp / 100); lentos = 0; sp = 0; nucleos(); if (g_frame % 500 < 100) memoria("jugando"); nvt = 0; su = sc = 0; g_ndib = 0; npag = 0; t_pag = 0; }
    static int tope = -1; if (tope < 0) { char r[300]; snprintf(r, 300, "%s/tope.txt", g_dir_juego); FILE *f = fopen(r, "r"); tope = 0; if (f) { fscanf(f, "%d %d", &tope, &cada_foto); fclose(f); } } if (tope && g_frame >= tope) { if (hf) fclose(hf); fin(0); } mando(); extras(); t_fin = sceKernelGetProcessTimeWide(); }
void gpu_ini(void) { { char r[300]; snprintf(r, 300, "%s/sinrecorte", g_dir_juego); FILE *f = fopen(r, "rb"); if (f) fclose(f), g_sinrecorte = 1, nota("sin recorte de pixeles"); } { char r[300]; snprintf(r, 300, "%s/dibujos", g_dir_juego); FILE *f = fopen(r, "r"); if (f) { if (fscanf(f, "%d", &g_dibf) != 1) g_dibf = -1; fclose(f); } } { char r[300]; snprintf(r, 300, "%s/pasos", g_dir_juego); FILE *f = fopen(r, "rb"); if (f) fclose(f), g_pasos = 1; } vglSetParamBufferSize(4 << 20); { char r[300]; snprintf(r, 300, "%s/doble", g_dir_juego); FILE *f = fopen(r, "rb"); vglUseTripleBuffering(f ? GL_FALSE : GL_TRUE); if (f) fclose(f), nota("doble bufer"); } vglSetDisplayCallback(en_pantalla); vglSetSemanticBindingMode(VGL_MODE_POSTPONED); memoria("antes de vitaGL"); static SceUID bl[NCAJ]; for (int k = 0; k < NCAJ; k++) bl[k] = sceKernelAllocMemBlock("cajon", k < CAJVRAM ? SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW : SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE, 16 << 20, 0);
    GLboolean r = vglInitWithCustomSizes(0, 960, 544, RAMGL, VRAMGL, 0, 0, SCE_GXM_MULTISAMPLE_NONE); for (int k = 0; k < NCAJ; k++) { void *b = 0; if (bl[k] < 0 || sceKernelGetMemBlockBase(bl[k], &b) < 0 || sceGxmMapMemory(b, 16 << 20, SCE_GXM_MEMORY_ATTRIB_READ) < 0) nota("cajon %d: no hay memoria (%x) [VMEM-bound]", k, bl[k]); else cajon[k] = b; } memoria("tras vitaGL"); { char r[300]; snprintf(r, 300, "%s/sinespera", g_dir_juego); FILE *f = fopen(r, "rb"); if (f) fclose(f), vglWaitVblankStart(GL_FALSE), nota("sin esperar al refresco"); }
    nota("vitaGL %d, VRAM libre %u MiB, RAM %u MiB", r, (unsigned)vglMemFree(VGL_MEM_VRAM) >> 20, (unsigned)vglMemFree(VGL_MEM_RAM) >> 20);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); static const uint32_t B[64] = {[0 ... 63] = ~0u}; glGenTextures(1, &blanca); pon_tex(0, blanca); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, B); static const uint32_t Z[64]; glGenTextures(1, &tvacia); pon_tex(0, tvacia); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, Z); cop = hazp(VSP, PSP_, "copia"); glUseProgram(cop); GLint l = glGetUniformLocation(cop, "gm_BaseTexture"); if (l != -1) glUniform1i(l, 0); }
/* preparar un sombreador cuesta ~0,37 s en la consola: se hacen todos al arrancar y no a media partida (la primera niebla) */
void gpu_prepara(void) { for (int i = 0; i < 8; i++) sombra_base(i & 4 ? 0x98929d06 : 0, i >> 1 & 1, i & 1); nota("sombreadores base preparados"); cola_ini(); }

/* Sustituto de Direct3D 11 y DXGI: objetos con la misma forma, que solo guardan lo necesario para dibujar. Codigo propio. */
#include "d3d.h"
estado S; static uint32_t vt[20][128]; static uint32_t nid; static com *dev, *ctx, *fact, *adap, *swap, *out, *dxgi;
com *g_back; uint32_t g_ficha[4]; /* pagina de textura que se esta creando: marca, numero, ancho, alto */
int g_es_letra;
#define back g_back
static void lienzo(com *c) { if (c->px || c->pag) return;
#ifdef __vita__
    if (c->uso & 0x60) return;
#endif
    c->px = calloc(c->w * c->h, c->bpp); if (!c->px) linea("SIN MEMORIA para una textura de %dx%d", c->w, c->h); }
static com *nuevo(int t) { com *c = calloc(1, sizeof *c); c->vt = U(vt[t]); c->ref = 1; c->tipo = t; c->id = ++nid; return c; }
#define C(x) ((com *)P(x))
#define M(name) static uint64_t m_##name(uint32_t *a)
#define NOINT 0x80004002u
M(QI) { uint32_t *g = P(a[1]); if (g[0] == 0x54ec77fa) { dxgi->ref++; M32(a[2]) = U(dxgi); return 0; } if (g_verboso) linea("QueryInterface tipo %d %08x-%08x", C(a[0])->tipo, g[0], g[1]); M32(a[2]) = 0; return NOINT; }
M(AddRef) { return ++C(a[0])->ref; }
M(Release) { com *c = C(a[0]); int r = --c->ref; if (r > 0) return r; if (c->tipo == T_VIEW && c->res && --c->res->ref <= 0) { gpu_libera(c->res); free(c->res->px); free(c->res->d); c->res->px = c->res->d = 0; } if (c->tipo == T_TEX || c->tipo == T_BUF) { gpu_libera(c); free(c->px); free(c->d); c->px = c->d = 0; } /* se libera mas tarde: S puede seguir apuntando a el */ static com *cola[8192]; static int ic; if (c->id > 200) { free(cola[ic]); cola[ic] = c; ic = (ic + 1) & 8191; } return 0; }
M(ok) { return 0; }
M(sin) { return NOINT; }
static uint32_t fnv(const uint8_t *p, uint32_t n) { uint32_t h = 2166136261u; while (n--) h = (h ^ *p++) * 16777619; return h; }
static int bpp(int f) { return f == 2 ? 16 : f == 61 || f == 65 ? 1 : f == 85 || f == 86 ? 2 : 4; }

/* ---- dispositivo */
M(CreateBuffer) { uint32_t *d = P(a[1]); if (g_verboso && d[0] > 65536) linea("bufer %u KiB uso %x enlace %x", d[0] >> 10, d[1], d[2]); com *c = nuevo(T_BUF); c->n = d[0]; c->d = calloc(1, d[0] + 16); if (a[2]) memcpy(c->d, P(M32(a[2])), d[0]); M32(a[3]) = U(c); return 0; }
M(CreateTexture2D) { uint32_t *d = P(a[1]); if (!a[3]) return 1; com *c = nuevo(T_TEX); c->w = d[0]; c->h = d[1]; c->fmt = d[4]; c->bpp = bpp(d[4]); c->uso = d[8]; if (a[2] && M32(a[2]) == U(g_ficha)) c->pag = g_ficha[1] + 1; if (g_es_letra && c->w == 4096 && c->h == 4096) c->letra = 1, g_es_letra = 0;
#ifdef __vita__
    else if (c->uso & 0x60) ; /* destino de dibujo o profundidad: solo en la GPU */
#else
    else if (c->uso & 0x20) lienzo(c);
#endif
    else if (a[2]) lienzo(c); /* si no trae imagen, se reserva cuando alguien escriba en ella */
    c->sucia = 1; if (g_verboso) linea("textura %d %dx%d formato %d enlace %x", c->id, c->w, c->h, c->fmt, c->uso);
    if (a[2] && c->px) { uint32_t *s = P(a[2]); for (int y = 0; y < c->h; y++) memcpy(c->px + y * c->w * c->bpp, P(s[0] + y * s[1]), c->w * c->bpp); } M32(a[3]) = U(c); return 0; }
M(CreateView) { if (!a[3]) return 1; com *c = nuevo(T_VIEW); c->res = C(a[1]); c->res->ref++; M32(a[3]) = U(c); return 0; }
M(CreateInputLayout) { com *c = nuevo(T_LAYOUT); uint32_t *d = P(a[1]); int off = 0; for (uint32_t i = 0; i < a[2] && i < 8; i++, d += 7) { strncpy(c->e[i].sem, P(d[0]), 11); c->e[i].idx = d[1]; c->e[i].fmt = d[2]; c->e[i].off = d[4] == ~0u ? off : (int)d[4]; off = c->e[i].off + (d[2] == 2 ? 16 : d[2] == 6 ? 12 : d[2] == 16 ? 8 : 4); c->ne = i + 1; if (g_verboso) linea("  entrada %s%d formato %d pos %d", c->e[i].sem, c->e[i].idx, c->e[i].fmt, c->e[i].off); } M32(a[5]) = U(c); return 0; }
/* posicion de una variable segun la tabla RDEF del sombreador; -1 si no esta */
int rdef(const uint8_t *b, const char *var) { const uint32_t *h = (void *)b; for (uint32_t i = 0; i < h[7]; i++) { const uint8_t *c = b + h[8 + i]; if (M32(c) != 0x46454452) continue; const uint8_t *r = c + 8; uint32_t ncb = M32(r), cb = M32(r + 4);
        for (uint32_t k = 0; k < ncb; k++) { const uint8_t *q = r + cb + 24 * k; uint32_t nv = M32(q + 4), vo = M32(q + 8), paso = M8(r + 17) >= 5 ? 40 : 24; for (uint32_t j = 0; j < nv; j++) { const uint8_t *w = r + vo + paso * j; if (!strcmp((char *)r + M32(w), var)) return M32(w + 4); } } } return -1; }
static uint32_t sombra(uint32_t *a, int ps) { com *c = nuevo(T_SHADER); c->hash = fnv(P(a[1]), a[2]); c->ps = ps; c->ncod = a[2]; c->cod = malloc(a[2]); memcpy(c->cod, P(a[1]), a[2]); if (!ps) { c->mvp = rdef(c->cod, "worldviewprojmat"); if (c->mvp < 0) c->mvp = rdef(c->cod, "_gm_Matrices") + 256, c->gir = 1; }
    linea("sombreador %s %08x (%u bytes) matriz %d", ps ? "pixel" : "vertice", c->hash, a[2], c->mvp);
    if (getenv("SOMBRAS")) { char n[64]; sprintf(n, "%s_%08x.dxbc", ps ? "ps" : "vs", c->hash); FILE *f = fopen(n, "wb"); fwrite(P(a[1]), 1, a[2], f); fclose(f); } if (a[4]) M32(a[4]) = U(c); return 0; }
M(CreateVertexShader) { return sombra(a, 0); } M(CreatePixelShader) { return sombra(a, 1); }
static uint32_t est(uint32_t *a, int t, int n) { com *c = nuevo(t); memcpy(c->desc, P(a[1]), n); M32(a[2]) = U(c); return 0; }
M(CreateBlendState) { return est(a, T_BLEND, 264); } M(CreateDepthStencilState) { return est(a, T_DEPTH, 52); } M(CreateRasterizerState) { return est(a, T_RASTER, 40); } M(CreateSamplerState) { return est(a, T_SAMP, 52); } M(CreateQuery) { return est(a, T_QUERY, 8); }
M(CheckFormatSupport) { M32(a[2]) = ~0u; return 0; }
M(CheckMultisampleQualityLevels) { M32(a[3]) = a[2] == 1; return 0; }
M(CheckFeatureSupport) { memset(P(a[2]), 0, a[3]); return 0; }
M(GetFeatureLevel) { return 0xb000; }
M(GetImmediateContext) { ctx->ref++; M32(a[1]) = U(ctx); return 0; }

/* ---- contexto */
static com *vista(uint32_t v) { return v ? C(v)->res : 0; }
#define PON(name, arr, max, tr) M(name) { for (uint32_t i = 0; i < a[2] && a[1] + i < max; i++) S.arr[a[1] + i] = tr(M32(a[3] + 4 * i)); return 0; }
PON(PSSetShaderResources, tex, 4, vista) PON(PSSetSamplers, samp, 4, C) PON(VSSetConstantBuffers, vcb, 8, C) PON(PSSetConstantBuffers, pcb, 8, C)
M(PSSetShader) { S.ps = C(a[1]); return 0; } M(VSSetShader) { S.vs = C(a[1]); return 0; }
M(IASetInputLayout) { S.layout = C(a[1]); return 0; } M(IASetPrimitiveTopology) { S.topo = a[1]; return 0; }
M(IASetVertexBuffers) { if (a[1] == 0 && a[2]) { S.vb = C(M32(a[3])); S.vstride = M32(a[4]); S.voff = M32(a[5]); } return 0; }
M(IASetIndexBuffer) { S.ib = C(a[1]); S.ifmt = a[2]; S.ioff = a[3]; return 0; }
M(Draw) { pinta(a[1], a[2], 0, 0); return 0; } M(DrawIndexed) { pinta(a[1], a[2], 1, a[3]); return 0; }
M(Map) { com *c = C(a[1]); uint32_t *m = P(a[5]); if (c->tipo == T_BUF) { m[0] = U(c->d); m[1] = m[2] = c->n; } else { gpu_espera(); lienzo(c); m[0] = U(c->px); m[1] = c->w * c->bpp; m[2] = m[1] * c->h; c->sucia = 1; } return 0; }
M(OMSetRenderTargets) { S.rt = a[1] ? vista(M32(a[2])) : 0; return 0; }
M(OMSetBlendState) { S.blend = C(a[1]); if (a[2]) memcpy(S.bf, P(a[2]), 16); return 0; } M(OMSetDepthStencilState) { S.depth = C(a[1]); return 0; }
M(RSSetState) { S.raster = C(a[1]); return 0; } M(RSSetViewports) { if (a[1]) memcpy(S.vp, P(a[2]), 24); return 0; } M(RSSetScissorRects) { if (a[1]) memcpy(S.sc, P(a[2]), 16); return 0; }
static void copia(com *d, int dx, int dy, const uint8_t *s, int paso, int w, int h) { gpu_espera(); lienzo(d); if (dx < 0 || dy < 0 || !d->px) return; if (dx + w > d->w) w = d->w - dx; if (dy + h > d->h) h = d->h - dy; for (int y = 0; y < h; y++) memmove(d->px + ((dy + y) * d->w + dx) * d->bpp, s + y * paso, w * d->bpp); d->sucia = 1; }
M(UpdateSubresource) { com *c = C(a[1]); uint32_t *b = P(a[3]); if (c->tipo == T_TEX && a[4] == U(g_ficha)) { gpu_libera(c); free(c->px); c->px = 0; c->pag = g_ficha[1] + 1; return 0; } if (c->tipo == T_BUF) { uint32_t x = b ? b[0] : 0, n = b ? b[3] - x : c->n; if (x + n <= c->n) memcpy(c->d + x, P(a[4]), n); } else copia(c, b ? b[0] : 0, b ? b[1] : 0, P(a[4]), a[5], b ? (int)(b[3] - b[0]) : c->w, b ? (int)(b[4] - b[1]) : c->h); return 0; }
M(CopySubresourceRegion) { com *d = C(a[1]), *s = C(a[6]); uint32_t *b = P(a[8]); int x = b ? b[0] : 0, y = b ? b[1] : 0, w = b ? (int)b[3] - x : s->w, h = b ? (int)b[4] - y : s->h; if (d->tipo == T_TEX && gpu_copia(d, a[3], a[4], s, x, y, w, h)) return 0; if (d->tipo == T_TEX && s->px) copia(d, a[3], a[4], s->px + (y * s->w + x) * s->bpp, s->w * s->bpp, w, h); return 0; }
M(CopyResource) { com *d = C(a[1]), *s = C(a[2]); if (d->tipo == T_TEX && gpu_copia(d, 0, 0, s, 0, 0, s->w, s->h)) return 0; if (d->tipo == T_TEX) copia(d, 0, 0, s->px, s->w * s->bpp, s->w, s->h); else memcpy(d->d, s->d, d->n < s->n ? d->n : s->n); return 0; }
M(ClearRenderTargetView) { com *t = vista(a[1]); if (t) limpia(t, P(a[2])); return 0; }
M(GetData) { if (a[2]) memset(P(a[2]), 0, a[3]); if (a[2] && a[3] >= 4) M32(a[2]) = 1; return 0; }
M(ClearState) { memset(&S, 0, sizeof S); return 0; }
M(OMGetRenderTargets) { if (a[2]) for (uint32_t i = 0; i < a[1]; i++) M32(a[2] + 4 * i) = 0; if (a[3]) M32(a[3]) = 0; return 0; }

/* ---- pantalla */
M(GetAdapter) { adap->ref++; M32(a[1]) = U(adap); return 0; }
M(GetParent) { com *c = C(a[0])->tipo == T_ADAP ? fact : adap; c->ref++; M32(a[2]) = U(c); return 0; }
M(EnumAdapters) { if (a[1]) return 0x887a0002u; adap->ref++; M32(a[2]) = U(adap); return 0; }
M(AdapDesc) { memset(P(a[1]), 0, 0x128); static const char n[] = "Flynn Vita"; for (int i = 0; n[i]; i++) M16(a[1] + 2 * i) = n[i]; M32(a[1] + 256) = 0x10de; M32(a[1] + 272) = 256u << 20; return 0; }
M(EnumOutputs) { if (a[1]) return 0x887a0002u; out->ref++; M32(a[2]) = U(out); return 0; }
M(OutDesc) { memset(P(a[1]), 0, 96); M32(a[1] + 72) = 960; M32(a[1] + 76) = 540; M32(a[1] + 80) = 1; return 0; }
static void pantalla(void) { gpu_libera(back); free(back->px); back->px = 0; back->uso = 0x20;
#ifndef __vita__
    back->px = calloc(back->w * back->h, 4);
#endif
}
M(CreateSwapChain) { uint32_t *d = P(a[2]); linea("pantalla %dx%d formato %d", d[0], d[1], d[4]); back->w = d[0] ? d[0] : 960; back->h = d[1] ? d[1] : 540; pantalla(); memcpy(swap->desc, d, 60); M32(a[3]) = U(swap); return 0; }
M(Present) { g_reloj_ns += 1000000; al_presentar((void *)back->px, back->w, back->h); g_frame++; hilo_frame(); return 0; }
M(GetBuffer) { back->ref++; M32(a[3]) = U(back); return 0; }
M(ResizeBuffers) { if (a[2] && a[3] && ((int)a[2] != back->w || (int)a[3] != back->h)) { linea("pantalla pasa a %dx%d", a[2], a[3]); back->w = a[2]; back->h = a[3]; pantalla(); } return 0; }
M(GetFullscreenState) { if (a[1]) M32(a[1]) = 0; if (a[2]) M32(a[2]) = 0; return 0; }
M(ContOutput) { out->ref++; M32(a[1]) = U(out); return 0; }
M(VBlank) { uint64_t q = 16666667; g_reloj_ns = (g_reloj_ns / q + 1) * q; return 0; }
M(SwapDesc) { memcpy(P(a[1]), swap->desc, 60); return 0; }
M(TexDesc) { com *c = C(a[0]); uint32_t *d = P(a[1]); memset(d, 0, 44); d[0] = c->w; d[1] = c->h; d[2] = d[3] = 1; d[4] = c->fmt; d[5] = 1; d[8] = c->uso; return 0; }
M(D3D11CreateDevice) { if (a[7]) M32(a[7]) = U(dev); if (a[8]) M32(a[8]) = 0xb000; if (a[9]) M32(a[9]) = U(ctx); return 0; }
M(CreateDXGIFactory1) { fact->ref++; M32(a[1]) = U(fact); return 0; }

M(DirectInput8Create) { M32(a[3]) = U(nuevo(T_DINPUT)); return 0; } /* sin mandos antiguos: el nuestro entra por XInput */
static char nomb[3000][36]; static int nn; static uint64_t sinhacer(uint32_t *a) { return 0; }
static void pon(int t, int i, const char *n, int na, sysfn f) { vt[t][i] = sys_reg(n, na + 1, f); }
void d3d_ini(void) {
    static const char *NT[] = {"", "Device", "Context", "Factory", "Adapter", "Output", "SwapChain", "Textura", "Bufer", "Vista", "Layout", "Shader", "Blend", "Depth", "Raster", "Sampler", "Query", "DxgiDevice", "DirectInput"};
    for (int t = 1; t <= T_DINPUT; t++) { pon(t, 0, "QI", 2, m_QI); pon(t, 1, "AddRef", 0, m_AddRef); pon(t, 2, "Release", 0, m_Release); int n = t == T_CTX ? 115 : t == T_DEV ? 43 : 20; for (int i = 3; i < n; i++) { sprintf(nomb[nn], "%s::%d", NT[t], i); pon(t, i, nomb[nn++], -3, sinhacer); } }
#define X(t, i, n, name) pon(t, i, #name, n, m_##name)
#define OK(t, i, n) pon(t, i, "ok", n, m_ok)
    X(T_DEV, 3, 3, CreateBuffer); X(T_DEV, 5, 3, CreateTexture2D); X(T_DEV, 7, 3, CreateView); X(T_DEV, 9, 3, CreateView); X(T_DEV, 10, 3, CreateView); X(T_DEV, 11, 5, CreateInputLayout); X(T_DEV, 12, 4, CreateVertexShader); X(T_DEV, 15, 4, CreatePixelShader);
    X(T_DEV, 20, 2, CreateBlendState); X(T_DEV, 21, 2, CreateDepthStencilState); X(T_DEV, 22, 2, CreateRasterizerState); X(T_DEV, 23, 2, CreateSamplerState); X(T_DEV, 24, 2, CreateQuery); X(T_DEV, 29, 2, CheckFormatSupport); X(T_DEV, 30, 3, CheckMultisampleQualityLevels); X(T_DEV, 33, 3, CheckFeatureSupport); X(T_DEV, 37, 0, GetFeatureLevel); OK(T_DEV, 39, 0); X(T_DEV, 40, 1, GetImmediateContext);
    X(T_CTX, 7, 3, VSSetConstantBuffers); X(T_CTX, 8, 3, PSSetShaderResources); X(T_CTX, 9, 3, PSSetShader); X(T_CTX, 10, 3, PSSetSamplers); X(T_CTX, 11, 3, VSSetShader); X(T_CTX, 12, 3, DrawIndexed); X(T_CTX, 13, 2, Draw); X(T_CTX, 14, 5, Map); OK(T_CTX, 15, 2); X(T_CTX, 16, 3, PSSetConstantBuffers); X(T_CTX, 17, 1, IASetInputLayout); X(T_CTX, 18, 5, IASetVertexBuffers); X(T_CTX, 19, 3, IASetIndexBuffer); X(T_CTX, 24, 1, IASetPrimitiveTopology);
    OK(T_CTX, 23, 3); OK(T_CTX, 25, 3); OK(T_CTX, 26, 3); OK(T_CTX, 27, 1); OK(T_CTX, 28, 1); X(T_CTX, 29, 4, GetData); X(T_CTX, 33, 3, OMSetRenderTargets); X(T_CTX, 35, 3, OMSetBlendState); X(T_CTX, 36, 2, OMSetDepthStencilState); X(T_CTX, 43, 1, RSSetState); X(T_CTX, 44, 2, RSSetViewports); X(T_CTX, 45, 2, RSSetScissorRects); X(T_CTX, 46, 8, CopySubresourceRegion); X(T_CTX, 47, 2, CopyResource); X(T_CTX, 48, 6, UpdateSubresource); X(T_CTX, 50, 2, ClearRenderTargetView); OK(T_CTX, 53, 4); OK(T_CTX, 54, 1); X(T_CTX, 89, 3, OMGetRenderTargets); X(T_CTX, 110, 0, ClearState); OK(T_CTX, 111, 0);
    OK(T_DINPUT, 4, 4); OK(T_DINPUT, 7, 2); sys_reg("DirectInput8Create", 5, m_DirectInput8Create);
    X(T_DXGI, 6, 2, GetParent); X(T_DXGI, 7, 1, GetAdapter); OK(T_DXGI, 10, 1); X(T_ADAP, 6, 2, GetParent); X(T_SWAP, 6, 2, GetParent);
    X(T_FACT, 7, 2, EnumAdapters); OK(T_FACT, 8, 2); X(T_FACT, 10, 3, CreateSwapChain); X(T_FACT, 12, 2, EnumAdapters); X(T_ADAP, 7, 2, EnumOutputs); X(T_ADAP, 8, 1, AdapDesc); X(T_ADAP, 10, 1, AdapDesc); X(T_OUT, 7, 1, OutDesc); X(T_OUT, 10, 0, VBlank); X(T_SWAP, 15, 1, ContOutput);
    X(T_SWAP, 8, 2, Present); X(T_SWAP, 9, 3, GetBuffer); OK(T_SWAP, 10, 2); X(T_SWAP, 11, 2, GetFullscreenState); X(T_SWAP, 12, 1, SwapDesc); X(T_SWAP, 13, 5, ResizeBuffers); OK(T_SWAP, 14, 1); X(T_TEX, 10, 1, TexDesc);
    sys_reg("D3D11CreateDevice", 10, m_D3D11CreateDevice); sys_reg("CreateDXGIFactory1", 2, m_CreateDXGIFactory1);
    dev = nuevo(T_DEV); ctx = nuevo(T_CTX); fact = nuevo(T_FACT); adap = nuevo(T_ADAP); swap = nuevo(T_SWAP); out = nuevo(T_OUT); dxgi = nuevo(T_DXGI); dxgi->ref = 1000; back = nuevo(T_TEX); back->w = 960; back->h = 540; back->bpp = 4; back->fmt = 28; pantalla();
    dev->ref = ctx->ref = fact->ref = adap->ref = swap->ref = out->ref = back->ref = 1000; }

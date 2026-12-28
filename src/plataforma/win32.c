/* Sustituto minimo de las funciones de Windows que usa el juego. Codigo propio. */
#include "plataforma.h"
#include <ctype.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <unistd.h>
sysent g_sys[SYSMAX]; int g_nsys, g_verboso; uint64_t g_reloj_ns = 1000000000ull; char g_dir_juego[256], g_dir_guardar[256]; const char *g_dir_app = "recursos"; /* lo que va dentro del VPK */
#ifdef __vita__
int reg_v(const char *f, va_list v); void linea(const char *f, ...) { va_list v; va_start(v, f); reg_v(f, v); reg_v("\n", v); va_end(v); if (g_verboso) vuelca(); }
#else
void linea(const char *f, ...) { va_list v; va_start(v, f); vprintf(f, v); va_end(v); putchar('\n'); }
#endif
static void escribe(const char *s, uint32_t n) {
#ifdef __vita__
    char t[513]; while (n) { uint32_t k = n > 512 ? 512 : n; memcpy(t, s, k); t[k] = 0; for (uint32_t i = 0; i < k; i++) if (t[i] == '%') t[i] = '/'; va_list v; memset(&v, 0, sizeof v); reg_v(t, v); s += k; n -= k; }
#else
    fwrite(s, 1, n, stdout);
#endif
}
uint32_t sys_reg(const char *name, int n, sysfn f) { if (g_nsys >= SYSMAX) abort(); g_sys[g_nsys] = (sysent){name, n, f}; return SYS0 + 16 * g_nsys++; }
uint32_t sys_find(const char *name) { for (int i = 0; i < g_nsys; i++) if (!strcmp(g_sys[i].name, name)) return SYS0 + 16 * i; return 0; }
#define ult_error (*hilo_error())
#define ERR(e) (ult_error = (e), 0)

/* ---- texto: UTF-16 <-> UTF-8 */
static int w8(const uint16_t *w, int n, char *o, int max) { int k = 0; for (int i = 0; n < 0 ? 1 : i < n; i++) { uint32_t c = w[i]; if (c >= 0xd800 && c < 0xdc00) c = 0x10000 + ((c - 0xd800) << 10) + (w[++i] - 0xdc00);
        char b[4]; int m; if (c < 0x80) b[0] = c, m = 1; else if (c < 0x800) b[0] = 0xc0 | c >> 6, b[1] = 0x80 | c & 63, m = 2; else if (c < 0x10000) b[0] = 0xe0 | c >> 12, b[1] = 0x80 | c >> 6 & 63, b[2] = 0x80 | c & 63, m = 3; else b[0] = 0xf0 | c >> 18, b[1] = 0x80 | c >> 12 & 63, b[2] = 0x80 | c >> 6 & 63, b[3] = 0x80 | c & 63, m = 4;
        if (o && k + m <= max) memcpy(o + k, b, m); k += m; if (n < 0 && !c) break; } return k; }
static int a16(const uint8_t *s, int n, uint16_t *o, int max) { int k = 0; for (int i = 0; n < 0 ? 1 : i < n;) { uint32_t c = s[i++]; if (c >= 0xf0) c = (c & 7) << 18 | (s[i] & 63) << 12 | (s[i + 1] & 63) << 6 | s[i + 2] & 63, i += 3; else if (c >= 0xe0) c = (c & 15) << 12 | (s[i] & 63) << 6 | s[i + 1] & 63, i += 2; else if (c >= 0xc0) c = (c & 31) << 6 | s[i] & 63, i++;
        if (c >= 0x10000) { if (o && k + 1 < max) { o[k] = 0xd800 + ((c - 0x10000) >> 10); o[k + 1] = 0xdc00 + (c & 0x3ff); } k += 2; } else { if (o && k < max) o[k] = c; k++; } if (n < 0 && !c) break; } return k; }
static uint16_t *lit(const char *s) { static uint16_t b[8][520]; static int i; i = (i + 1) & 7; a16((void *)s, -1, b[i], 520); return b[i]; }
static char *str8(uint32_t w) { static char b[8][1024]; static int i; i = (i + 1) & 7; b[i][0] = 0; if (w) w8(P(w), -1, b[i], 1023); return b[i]; }
#define W(n, name) static uint64_t w_##name(uint32_t *a)

/* ---- memoria */
void (*g_vigila)(int, void *, uint32_t);   /* solo en el PC: avisa de las reservas grandes y de las lecturas de archivo */
static uint32_t cuenta_[33], suma_[33]; void reparto(void) { for (int i = 0; i < 33; i++) if (suma_[i] > 1u << 20) linea("  reservas de hasta 2^%d: %u, %u KiB", i, cuenta_[i], suma_[i] >> 10); } /* memoria viva, por tamanos */
static void anota(uint32_t n, int s) { int k = 32 - __builtin_clz(n | 1); cuenta_[k] += s; suma_[k] += s * (int)n; }
uint32_t g_mem_juego, g_mem_pico; /* bytes que el juego tiene pedidos ahora, y el maximo */
#define MEM(x) do { g_mem_juego += (x); if (g_mem_juego > g_mem_pico) g_mem_pico = g_mem_juego; } while (0)
W(3, HeapAlloc) { if (g_verboso) anota(a[2], 1); if (g_vigila && a[2] >= 4000000) { void *v = 0; g_vigila(0, &v, a[2]); if (v) return U(v); } uint32_t *p = malloc(a[2] + 16); if (!p) { linea("SIN MEMORIA para %u", a[2]); return 0; } if (a[1] & 8) memset(p, 0, a[2] + 16); p[0] = a[2]; MEM(a[2]); return U(p + 4); }
W(3, HeapFree) { if (a[2] && !(g_vigila && !(a[2] & 4095))) { uint32_t *q = (uint32_t *)P(a[2]) - 4; if (g_verboso) anota(q[0], -1); g_mem_juego -= q[0]; free(q); } return 1; }
W(4, HeapReAlloc) { uint32_t *q = (uint32_t *)P(a[2]) - 4, o = q[0], *p; if (a[1] & 16) { if (a[3] > o) return 0; q[0] = a[3]; return a[2]; } p = realloc(q, a[3] + 16); if (!p) return 0; MEM(a[3] - o); if (g_verboso) anota(o, -1), anota(a[3], 1); if ((a[1] & 8) && a[3] > o) memset((char *)(p + 4) + o, 0, a[3] - o); p[0] = a[3]; return U(p + 4); }
W(3, HeapSize) { return ((uint32_t *)P(a[2]))[-4]; }
W(0, GetProcessHeap) { return 0x10000; }
W(2, GlobalAlloc) { return U(calloc(1, a[1] + 16)); }
W(1, ident) { return a[0]; }

/* ---- nada que hacer: valores fijos */
W(0, cero) { return 0; } W(0, uno) { return 1; } W(0, menos1) { return 0xffffffffu; }
W(0, GetLastError) { return ult_error; } W(1, SetLastError) { ult_error = a[0]; return 0; }
W(0, GetCurrentProcessId) { return 8; }
W(1, IsProcessorFeaturePresent) { return a[0] == 10 || a[0] == 6; }
W(1, InitializeSListHead) { memset(P(a[0]), 0, 8); return 0; }
W(1, GetStartupInfoW) { memset(P(a[0]), 0, 68); M32(a[0]) = 68; return 0; }

/* ---- tiempo: reloj propio y repetible; avanza al consultarlo, al esperar y al presentar */
W(1, QueryPerformanceCounter) { g_reloj_ns += 100000; M64(a[0]) = g_reloj_ns / 100; return 1; }
W(1, QueryPerformanceFrequency) { M64(a[0]) = 10000000; return 1; }
W(0, GetTickCount) { return (uint32_t)(g_reloj_ns / 1000000); }
W(1, GetSystemTimeAsFileTime) { M64(a[0]) = 133790000000000000ull + g_reloj_ns / 100; return 0; }
W(1, GetTimeZoneInformation) { memset(P(a[0]), 0, 172); return 0; }
W(2, FileTimeToSystemTime) { uint16_t *t = P(a[1]); static const uint16_t v[8] = {2024, 12, 2, 24, 12, 0, 0, 0}; memcpy(t, v, 16); return 1; }
W(3, SystemTimeToTzSpecificLocalTime) { memcpy(P(a[2]), P(a[1]), 16); return 1; }
W(2, timeGetDevCaps) { M32(a[0]) = 1; M32(a[0] + 4) = 16; return 0; }

#define tls hilo_tls()
static int ntls = 1;
W(0, TlsAlloc) { return ntls++; } W(1, TlsGetValue) { ult_error = 0; return a[0] < 256 ? tls[a[0]] : 0; } W(2, TlsSetValue) { if (a[0] < 256) tls[a[0]] = a[1]; return 1; }

/* ---- idioma y texto */
W(2, GetCPInfo) { memset(P(a[1]), 0, 20); M32(a[1]) = 1; M8(a[1] + 4) = '?'; return 1; }
W(0, GetACP) { return 1252; }
W(4, GetStringTypeW) { const uint16_t *s = P(a[1]); int n = a[2]; if (n < 0) { for (n = 0; s[n]; n++); n++; } uint16_t *o = P(a[3]); for (int i = 0; i < n; i++) { int c = s[i], r = 0; if (c < 128) { if (isupper(c)) r |= 1; if (islower(c)) r |= 2; if (isdigit(c)) r |= 4; if (isspace(c)) r |= 8; if (ispunct(c)) r |= 16; if (iscntrl(c)) r |= 32; if (c == ' ' || c == 9) r |= 64; if (isxdigit(c)) r |= 128; if (isalpha(c)) r |= 256; r |= 512; } o[i] = r; } return 1; }
W(6, LCMapStringW) { const uint16_t *s = P(a[2]); int n = a[3]; if (n < 0) { for (n = 0; s[n]; n++); n++; } if (!a[5]) return n; uint16_t *o = P(a[4]); for (int i = 0; i < n && i < (int)a[5]; i++) { int c = s[i]; o[i] = a[1] & 0x100 && c < 128 ? tolower(c) : a[1] & 0x200 && c < 128 ? toupper(c) : c; } return n; }
W(8, WideCharToMultiByte) { int r = w8(P(a[2]), a[3], a[5] ? P(a[4]) : 0, a[5]); return a[5] && r > (int)a[5] ? ERR(122) : r; }
W(6, MultiByteToWideChar) { int r = a16(P(a[2]), a[3], a[5] ? P(a[4]) : 0, a[5]); return a[5] && r > (int)a[5] ? ERR(122) : r; }
W(4, GetLocaleInfoW) { uint16_t *s = lit(a[1] == 0x59 ? "es" : a[1] == 0x5a ? "ES" : "0"); int n = 0; while (s[n++]); if (a[3]) memcpy(P(a[2]), s, 2 * n); return n; }
W(1, lstrlenA) { return strlen(P(a[0])); }
W(0, GetUserDefaultLCID) { return 0x409; }

/* ---- entorno, modulos */
static const char EXE[] = "C:\\juego\\Flynn Son of Crimson.exe";
W(0, GetCommandLineA) { static char b[80]; sprintf(b, "\"%s\"", EXE); return U(b); }
W(0, GetCommandLineW) { static uint16_t b[80]; memcpy(b, lit(P(w_GetCommandLineA(0))), 160); return U(b); }
W(0, GetEnvironmentStringsW) { static uint16_t b[8] = {'A', '=', 'B', 0, 0}; return U(b); }
W(3, GetEnvironmentVariableW) { return ERR(203); }
W(3, GetModuleFileNameW) { uint16_t *s = lit(EXE); int n = strlen(EXE); memcpy(P(a[1]), s, 2 * n + 2); return n; }
W(1, GetModuleHandleW) { if (!a[0]) return D(0x400000u); char *s = str8(a[0]); return strcasestr(s, "kernel32") ? 0x70000040 : ERR(126); }
W(3, GetModuleHandleExW) { if (a[2]) M32(a[2]) = 0; return 0; }
static char dlls[32][64]; static int ndll;
W(1, LoadLibraryW) { char *s = str8(a[0]); if (g_verboso) linea("LoadLibrary %s", s); if (strcasestr(s, "steam") || strcasestr(s, "mouse_lock") || strcasestr(s, "api-ms") || strcasestr(s, "ext-ms") || strcasestr(s, "xaudio") || strcasestr(s, "dsound")) return ERR(126); strncpy(dlls[ndll & 31], s, 63); return 0x70000000u + (ndll++ & 31); }
W(3, LoadLibraryExW) { return w_LoadLibraryW(a); }
W(2, GetProcAddress) { const char *s = a[1] < 65536 ? "(ordinal)" : P(a[1]); uint32_t r = a[1] < 65536 ? a[1] == 100 ? sys_find("XInputGetState") : 0 : sys_find(s); if (g_verboso) linea("GetProcAddress %x %s %d -> %x", a[0], s, a[1] < 65536 ? a[1] : 0, r); return r ? r : ERR(127); }
W(1, ExitProcess) { linea("ExitProcess %d", a[0]); fflush(0); exit(a[0]); }
W(4, RaiseException) { linea("EXCEPCION %x n %d", a[0], a[2]); fflush(0); exit(9); }
W(1, OutputDebugStringA) { linea("[juego] %s", (char *)P(a[0])); return 0; }
W(4, MessageBoxW) { linea("MENSAJE [%s] %s", str8(a[2]), str8(a[1])); return 1; }
W(4, MessageBoxA) { linea("MENSAJE [%s] %s", (char *)P(a[2]), (char *)P(a[1])); return 1; }
W(5, SHGetFolderPathW) { uint16_t *s = lit("C:\\guardar"); memcpy(P(a[4]), s, 24); return 0; }
W(2, GetCurrentDirectoryW) { if (a[0] < 9 || !a[1]) return 9; memcpy(P(a[1]), lit("C:\\juego"), 20); return 8; }
W(2, GetCurrentDirectoryA) { if (a[0] < 9 || !a[1]) return 9; strcpy(P(a[1]), "C:\\juego"); return 8; }
W(4, GetFullPathNameW) { char *s = str8(a[0]), b[600]; if (s[1] == ':') strcpy(b, s); else sprintf(b, "C:\\juego\\%s", s);
    /* como Windows: barras invertidas, sin repetir, y resuelve . y .. */
    char t[600]; int n = 2; memcpy(t, b, 2); for (char *q = b + 2; *q;) { while (*q == '/' || *q == '\\') q++; int m = strcspn(q, "/\\"); if (!m) break; if (m == 1 && *q == '.') ; else if (m == 2 && q[0] == '.' && q[1] == '.') { while (n > 2 && t[--n] != '\\'); } else { t[n++] = '\\'; memcpy(t + n, q, m); n += m; } q += m; } { int l = strlen(b); if (n == 2 || b[l - 1] == '/' || b[l - 1] == '\\') t[n++] = '\\'; } t[n] = 0; strcpy(b, t); if ((int)a[1] <= n) return n + 1; uint16_t *o = P(a[2]); a16((void *)b, -1, o, a[1]); if (a[3]) { int k = n; while (k && b[k - 1] != '\\') k--; M32(a[3]) = U(o + k); } return n; }
W(3, ExpandEnvironmentStringsW) { uint16_t *s = P(a[0]); int n = 0; while (s[n++]); if ((int)a[2] >= n) memcpy(P(a[1]), s, 2 * n); return n; }

/* en la consola se apunta cuanto tarda cada frame lento en archivos */
#ifdef __vita__
#include <psp2/kernel/processmgr.h>
uint32_t g_es_n, g_es_us;
#define ES(x) do { uint64_t t_ = sceKernelGetProcessTimeWide(); x; g_es_us += sceKernelGetProcessTimeWide() - t_; g_es_n++; } while (0)
#else
#define ES(x) do { x; } while (0)
#endif
/* ---- archivos: C:\juego -> carpeta del juego (solo lectura); C:\guardar -> partidas */
static char *ruta(const char *s) { static char b[4][800]; static int i; i = (i + 1) & 3; char t[600]; int k = 0; if (!strncmp(s, "\\\\?\\", 4)) s += 4; for (; *s && k < 590; s++) { char c = *s == '\\' ? '/' : *s; if (c == '/' && k && t[k - 1] == '/') continue; t[k++] = c; } t[k] = 0;
    { const char *m = strstr(t, "port_mando"); if (m) { snprintf(b[i], 800, "%s/%s", g_dir_app, m + 5); return b[i]; } }
    if (!strncasecmp(t, "C:/juego", 8)) snprintf(b[i], 800, "%s%s", g_dir_juego, t + 8); else if (!strncasecmp(t, "C:/guardar", 10)) snprintf(b[i], 800, "%s%s", g_dir_guardar, t + 10); else if (t[1] == ':' || t[0] == '/') snprintf(b[i], 800, "/no/existe%s", t + 2); else snprintf(b[i], 800, "%s/%s", g_dir_juego, t); return b[i]; }
static FILE *fh[64]; static char fn[64][200]; static uint8_t *cache_[64];
#define FHB 0x300
#include "guarda.h"
static gfile *gh[64]; static uint32_t gp[64]; static int gw[64]; /* abiertos en memoria: cual, por donde va y si escribe */
#define GI (a[0] - FHB)
#define G_ (GI < 64 ? gh[GI] : 0)
static FILE *H(uint32_t h) { return h >= FHB && h < FHB + 64 ? fh[h - FHB] : 0; }
W(7, CreateFileW) { char *r = ruta(str8(a[0])); int esc = a[1] & 0x40000000, disp = a[4]; if (esc && strncmp(r, g_dir_guardar, strlen(g_dir_guardar))) { linea("ESCRITURA fuera de guardar, negada: %s", r); ult_error = 5; return ~0u; }
    if (es_guardado(r)) { struct stat s; if (!stat(r, &s) && S_ISDIR(s.st_mode)) { ult_error = 5; return ~0u; } gfile *g; ES(g = g_trae(r, 0)); int hay = !!g; if (!hay && (disp == 3 || disp == 5)) { ult_error = 2; return ~0u; } if (hay && disp == 1) { ult_error = 80; return ~0u; } if (!g) ES(g = g_trae(r, 1));
        for (int i = 0; g && i < 64; i++) if (!fh[i] && !gh[i]) { gh[i] = g; gp[i] = 0; gw[i] = !!esc; g->abiertos++; if (esc) { g->escribe++; if (!hay || disp == 2 || disp == 5) g->n = 0, g->sucio = 1; } if (g_verboso) linea("abre %s%s", r, esc ? " (escribir)" : ""); ult_error = hay && (disp == 2 || disp == 4) ? 183 : 0; return FHB + i; } linea("SIN SITIO para la partida %s", r); ult_error = 8; return ~0u; }
    struct stat st; int hay; ES(hay = !stat(r, &st) && S_ISREG(st.st_mode)); if (!hay && (disp == 3 || disp == 5)) { if (g_verboso) linea("no existe %s", r); ult_error = 2; return ~0u; } if (hay && disp == 1) { ult_error = 80; return ~0u; }
    FILE *f; ES(f = fopen(r, !esc ? "rb" : disp == 2 || disp == 5 || disp == 1 || !hay ? "w+b" : "r+b")); if (!f) { linea("NO SE PUEDE ABRIR %s", r); ult_error = 3; return ~0u; } setvbuf(f, 0, _IOFBF, 32768); for (int i = 0; i < 64; i++) if (!fh[i] && !gh[i]) { fh[i] = f; snprintf(fn[i], 200, "%s", r); if (g_verboso) linea("abre %s%s", r, esc ? " (escribir)" : ""); ult_error = hay && (disp == 2 || disp == 4) ? 183 : 0; return FHB + i; } fclose(f); return ~0u; }
W(5, ReadFile) { gfile *g = G_; if (g) { uint32_t p = gp[GI], n = p < g->n ? g->n - p : 0; if (n > a[2]) n = a[2]; memcpy(P(a[1]), g->d + p, n); gp[GI] += n; if (a[3]) M32(a[3]) = n; return 1; } FILE *f = H(a[0]); if (!f) { if (a[3]) M32(a[3]) = 0; return ERR(6); } if (g_vigila) g_vigila(1, 0, 0); if (g_verboso && a[2] > 100000) linea("lee %u en %x", a[2], a[1]); uint32_t n; ES(n = fread(P(a[1]), 1, a[2], f)); if (g_vigila) g_vigila(2, 0, 0); if (a[3]) M32(a[3]) = n; return 1; }
W(5, WriteFile) { if (a[0] >= 0x10 && a[0] <= 0x12) { escribe(P(a[1]), a[2]); if (a[3]) M32(a[3]) = a[2]; return 1; } gfile *g = G_; if (g) { uint32_t p = gp[GI], e = p + a[2]; if (!gw[GI]) return ERR(5); if (e < p || !g_cabe(g, e)) return ERR(112); G_COGE(); if (p > g->n) memset(g->d + g->n, 0, p - g->n); memcpy(g->d + p, P(a[1]), a[2]); if (e > g->n) g->n = e; g->sucio = 1; G_DEJA(); gp[GI] = e; if (a[3]) M32(a[3]) = a[2]; return 1; } FILE *f = H(a[0]); if (!f) return ERR(6); uint32_t n; ES(n = fwrite(P(a[1]), 1, a[2], f)); if (a[3]) M32(a[3]) = n; return 1; }
W(5, SetFilePointerEx) { gfile *g = G_; if (g) { int64_t p = (int64_t)((uint64_t)a[2] << 32 | a[1]) + (a[4] == 1 ? gp[GI] : a[4] == 2 ? g->n : 0); if (p < 0 || p > GMAX) return ERR(131); gp[GI] = p; if (a[3]) M64(a[3]) = p; return 1; } FILE *f = H(a[0]); if (!f) return ERR(6); fseeko(f, (off_t)(int64_t)((uint64_t)a[2] << 32 | a[1]), a[4]); if (a[3]) M64(a[3]) = ftello(f); return 1; }
W(2, GetFileSizeEx) { if (G_) { M64(a[1]) = G_->n; return 1; } FILE *f = H(a[0]); if (!f) return ERR(6); long p = ftell(f); fseek(f, 0, 2); M64(a[1]) = ftell(f); fseek(f, p, 0); return 1; }
W(1, CloseHandle) { gfile *g = G_; if (g) { gh[GI] = 0; g->abiertos--; if (gw[GI]) { g->escribe--; if (g->sucio) g_avisa(); } return 1; } FILE *f = H(a[0]); if (f) { ES(fclose(f)); fh[a[0] - FHB] = 0; } else hilo_cierra(a[0]); return 1; }
W(1, GetFileType) { return a[0] >= 0x10 && a[0] <= 0x12 ? 2 : H(a[0]) || G_ ? 1 : 0; }
W(1, GetStdHandle) { return a[0] == (uint32_t)-10 ? 0x10 : a[0] == (uint32_t)-11 ? 0x11 : 0x12; }
W(1, FlushFileBuffers) { FILE *f = H(a[0]); if (f) fflush(f); return 1; }
W(1, SetEndOfFile) { gfile *g = G_; if (g) { if (!g_cabe(g, gp[GI])) return ERR(112); G_COGE(); if (gp[GI] > g->n) memset(g->d + g->n, 0, gp[GI] - g->n); g->n = gp[GI]; g->sucio = 1; G_DEJA(); return 1; } FILE *f = H(a[0]); if (f) { fflush(f); ftruncate(fileno(f), ftell(f)); } return 1; }
W(1, GetFileAttributesW) { char *q = ruta(str8(a[0])); if (es_guardado(q)) { if (g_busca(q)) return 0x80; g_recupera(q); } struct stat st; int e_; ES(e_ = stat(ruta(str8(a[0])), &st)); if (e_) { ult_error = 2; return ~0u; } return S_ISDIR(st.st_mode) ? 0x10 : 0x80; }
W(3, GetFileAttributesExW) { char *q = ruta(str8(a[0])); if (es_guardado(q)) { gfile *g = g_busca(q); if (g) { memset(P(a[2]), 0, 36); M32(a[2]) = 0x80; M32(a[2] + 32) = g->n; return 1; } g_recupera(q); } struct stat st; int e_; ES(e_ = stat(ruta(str8(a[0])), &st)); if (e_) return ERR(2); memset(P(a[2]), 0, 36); M32(a[2]) = S_ISDIR(st.st_mode) ? 0x10 : 0x80; M32(a[2] + 32) = st.st_size; return 1; }
W(2, GetFileInformationByHandle) { if (G_) { memset(P(a[1]), 0, 52); M32(a[1]) = 0x80; M32(a[1] + 36) = G_->n; M32(a[1] + 40) = 1; return 1; } FILE *f = H(a[0]); if (!f) return ERR(6); struct stat st; fstat(fileno(f), &st); memset(P(a[1]), 0, 52); M32(a[1]) = 0x80; M32(a[1] + 36) = st.st_size; M32(a[1] + 40) = 1; return 1; }
W(2, CreateDirectoryW) { char *r = ruta(str8(a[0])); if (strncmp(r, g_dir_guardar, strlen(g_dir_guardar))) return ERR(5); int e = mkdir(r, 0777); if (g_verboso) linea("carpeta %s -> %d", r, e); return e ? ERR(183) : 1; }
W(1, DeleteFileW) { char *r = ruta(str8(a[0])); if (strncmp(r, g_dir_guardar, strlen(g_dir_guardar))) return ERR(5); return g_borra(r) ? 1 : ERR(2); }
W(2, FindFirstFileW) { ult_error = 2; return ~0u; }
W(6, FindFirstFileExW) { ult_error = 2; return ~0u; }
W(1, GetDriveTypeW) { return 3; }

/* ---- ventana y raton: una ventana fija de 960x540 */
#define VW 960
#define VH 540
static uint32_t wndproc;
W(1, RegisterClassExW) { if (!wndproc) wndproc = M32(a[0] + 8); return 0xc001; }
W(12, CreateWindowExW) { linea("ventana [%s] %dx%d", str8(a[2]), a[6], a[7]); return 0x100; }
static uint32_t rect(uint32_t p, int x, int y, int w, int h) { M32(p) = x; M32(p + 4) = y; M32(p + 8) = x + w; M32(p + 12) = y + h; return 1; }
W(2, GetClientRect) { return rect(a[1], 0, 0, VW, VH); } W(2, GetWindowRect) { return rect(a[1], 0, 0, VW, VH); }
W(4, AdjustWindowRectEx) { return 1; }
W(1, GetSystemMetrics) { return a[0] == 0 || a[0] == 16 || a[0] == 78 ? VW : a[0] == 1 || a[0] == 17 || a[0] == 79 ? VH : 0; }
W(2, GetMonitorInfoW) { rect(a[1] + 4, 0, 0, VW, VH); rect(a[1] + 20, 0, 0, VW, VH); M32(a[1] + 36) = 1; return 1; }
W(3, EnumDisplaySettingsW) { if ((int)a[1] > 0) return 0; uint32_t d = a[2]; memset(P(d), 0, 220); M16(d + 68) = 220; M32(d + 72) = 0x5c0000; M32(d + 168) = 32; M32(d + 172) = VW; M32(d + 176) = VH; M32(d + 184) = 60; return 1; }
W(2, GetDeviceCaps) { return a[1] == 88 || a[1] == 90 ? 96 : a[1] == 116 ? 60 : a[1] == 8 ? VW : a[1] == 10 ? VH : 32; }
W(1, GetCursorPos) { M64(a[0]) = 0; return 1; }
W(0, hwnd) { return 0x100; }
W(4, DefWindowProcW) { return 0; }
W(2, DwmGetCompositionTimingInfo) { return 0x80004005u; }
W(2, CoCreateFreeThreadedMarshaler) { M32(a[1]) = 0; return 0; }
W(4, joyGetDevCaps) { return 165; }

/* ---- mando: la plataforma lo rellena (g_mando); el juego lo ve como un mando de Xbox */
struct mando g_mando; static uint32_t npaq;
W(2, XInputGetState) { if (a[0]) return 1167; memset(P(a[1]), 0, 16); static struct mando ant; if (memcmp(&ant, &g_mando, sizeof ant)) npaq++, ant = g_mando; M32(a[1]) = npaq; M16(a[1] + 4) = g_mando.botones; M8(a[1] + 6) = g_mando.lt; M8(a[1] + 7) = g_mando.rt; memcpy(P(a[1] + 8), g_mando.eje, 8); return 0; }
W(3, XInputGetCapabilities) { if (a[0]) return 1167; memset(P(a[2]), 0, 20); M8(a[2]) = 1; M8(a[2] + 1) = 1; M16(a[2] + 4) = 0xf3ff; M8(a[2] + 6) = M8(a[2] + 7) = 255; for (int i = 0; i < 4; i++) M16(a[2] + 8 + 2 * i) = 0x7fff; return 0; }
W(2, XInputSetState) { return a[0] ? 1167 : 0; }
static const sysent T[] = {
#define E(n, name) {#name, n, w_##name}
#define Z(n, name) {#name, n, w_cero}
#define O(n, name) {#name, n, w_uno}
    E(2, XInputGetState), E(3, XInputGetCapabilities), E(2, XInputSetState), Z(1, XInputEnable),
    E(3, HeapAlloc), E(3, HeapFree), E(4, HeapReAlloc), E(3, HeapSize), E(0, GetProcessHeap), O(3, HeapValidate), Z(2, HeapWalk), E(2, GlobalAlloc), {"GlobalLock", 1, w_ident}, O(1, GlobalUnlock), Z(1, LocalFree),
    E(0, GetLastError), E(1, SetLastError), E(0, GetCurrentProcessId), {"GetCurrentProcess", 0, w_menos1}, E(1, IsProcessorFeaturePresent), E(1, InitializeSListHead), Z(1, SetUnhandledExceptionFilter), Z(1, UnhandledExceptionFilter), Z(0, IsDebuggerPresent), E(1, GetStartupInfoW), Z(1, SetErrorMode),
    E(1, QueryPerformanceCounter), E(1, QueryPerformanceFrequency), E(0, GetTickCount), {"timeGetTime", 0, w_GetTickCount}, E(1, GetSystemTimeAsFileTime), E(1, GetTimeZoneInformation), E(2, FileTimeToSystemTime), E(3, SystemTimeToTzSpecificLocalTime), E(2, timeGetDevCaps), Z(1, timeBeginPeriod), Z(1, timeEndPeriod),

    O(2, SetThreadPriority), E(0, TlsAlloc), E(1, TlsGetValue), E(2, TlsSetValue), O(1, TlsFree), {"EncodePointer", 1, w_ident}, {"DecodePointer", 1, w_ident},
    E(2, GetCPInfo), E(0, GetACP), {"GetOEMCP", 0, w_GetACP}, O(1, IsValidCodePage), E(4, GetStringTypeW), E(6, LCMapStringW), E(8, WideCharToMultiByte), E(6, MultiByteToWideChar), E(4, GetLocaleInfoW), E(0, GetUserDefaultLCID), O(2, IsValidLocale), O(2, EnumSystemLocalesW), E(1, lstrlenA),
    E(0, GetCommandLineA), E(0, GetCommandLineW), E(0, GetEnvironmentStringsW), O(1, FreeEnvironmentStringsW), E(3, GetEnvironmentVariableW), O(2, SetEnvironmentVariableW), E(3, GetModuleFileNameW), E(1, GetModuleHandleW), E(3, GetModuleHandleExW), E(1, LoadLibraryW), E(3, LoadLibraryExW), O(1, FreeLibrary), E(2, GetProcAddress), E(1, ExitProcess), {"TerminateProcess", 2, w_ExitProcess}, E(4, RaiseException), E(1, OutputDebugStringA), E(4, MessageBoxW), E(4, MessageBoxA), Z(7, FormatMessageW), Z(1, GetVersionExW), Z(0, GetConsoleWindow),
    E(5, SHGetFolderPathW), E(2, GetCurrentDirectoryW), E(2, GetCurrentDirectoryA), O(1, SetCurrentDirectoryA), E(4, GetFullPathNameW), E(3, ExpandEnvironmentStringsW), E(7, CreateFileW), E(5, ReadFile), E(5, WriteFile), E(5, SetFilePointerEx), E(2, GetFileSizeEx), E(1, CloseHandle), E(1, GetFileType), E(1, GetStdHandle), O(2, SetStdHandle), E(1, FlushFileBuffers), E(1, SetEndOfFile), E(1, GetFileAttributesW), E(3, GetFileAttributesExW), E(2, GetFileInformationByHandle), E(2, CreateDirectoryW), E(1, DeleteFileW), E(2, FindFirstFileW), E(6, FindFirstFileExW), Z(2, FindNextFileW), O(1, FindClose), E(1, GetDriveTypeW), Z(2, GetConsoleMode), Z(0, GetConsoleCP), O(2, SetFileAttributesW),
    Z(1, DwmEnableMMCSS), Z(0, DwmFlush), {"DwmIsCompositionEnabled", 1, w_uno},
    
    E(1, RegisterClassExW), E(12, CreateWindowExW), O(1, DestroyWindow), O(2, ShowWindow), O(7, SetWindowPos), O(1, BringWindowToTop), Z(1, GetKeyState), Z(1, GetAsyncKeyState), Z(1, SetCapture), O(0, ReleaseCapture), E(1, GetSystemMetrics), O(1, SetForegroundWindow), E(2, GetClientRect), E(2, GetWindowRect), E(4, AdjustWindowRectEx), Z(1, SetCursor), O(2, LoadCursorW), O(6, LoadImageW), {"GetFocus", 0, w_hwnd}, {"GetActiveWindow", 0, w_hwnd}, {"SetFocus", 1, w_hwnd}, O(1, UpdateWindow), O(2, SetCursorPos), E(4, DefWindowProcW), O(3, SetWindowLongW), Z(2, ChangeDisplaySettingsW), E(3, EnumDisplaySettingsW), O(2, MonitorFromWindow), E(2, GetMonitorInfoW), O(1, GetDC), O(2, ReleaseDC), O(6, MoveWindow), O(2, SetWindowTextW), O(2, ClientToScreen), O(2, ScreenToClient), O(4, MapWindowPoints), O(0, SetProcessDPIAware), E(1, GetCursorPos), Z(5, PeekMessageW), O(1, TranslateMessage), Z(1, DispatchMessageW), Z(2, IsDialogMessageW), Z(4, SendMessageW), O(4, PostMessageW), Z(3, GetRawInputDeviceList), Z(4, GetRawInputDeviceInfoA), E(2, GetDeviceCaps), O(1, GetStockObject), O(2, SelectObject), Z(4, keybd_event),
    O(1, InitCommonControlsEx), {"RegOpenKeyExW", 5, w_uno}, {"RegQueryValueExW", 6, w_uno}, Z(1, RegCloseKey), E(2, DwmGetCompositionTimingInfo), {"joyGetPosEx", 2, w_uno}, {"joyGetPos", 2, w_uno}, Z(4, mciSendStringA), Z(3, GdiplusStartup), Z(1, GdiplusShutdown), Z(1, CoInitialize), {"CoCreateInstance", 5, w_DwmGetCompositionTimingInfo}, Z(1, CoTaskMemFree), E(2, CoCreateFreeThreadedMarshaler), Z(2, InternetGetConnectedState), Z(2, GetFileVersionInfoSizeW), Z(5, InternetOpenA), Z(1, InternetCloseHandle), {"#115", 2, w_cero}, {"#111", 0, w_cero},
};
static uint64_t falta(uint32_t *a) { return 0; }
void win32_ini(void) { hilos_ini(); for (unsigned i = 0; i < sizeof T / sizeof *T; i++) sys_reg(T[i].name, T[i].n, T[i].f); }

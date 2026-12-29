"""Traductor estatico x86 de 32 bits (YYC de GameMaker, clang/MSVC) -> C.

Uso: x86c.py CARPETA SALIDA patron [patron...]     (patrones: expresiones sobre nombres gml_*)
CARPETA contiene juego.exe y dis*.txt (tools/desensamblar.sh). Lo generado deriva del juego: nunca al repositorio.

Modelo
- Un puntero del juego es un puntero de 32 bits real. Las constantes con relocalizacion que apuntan a datos pasan por D().
- Las direcciones de codigo se conservan; las llamadas indirectas pasan por x_dispatch().
- Cada funcion: uint64_t F_<va>(esp, ecx, edx) -> edx:eax. El esp final queda en g_esp.
- ebx/esi/edi/ebp son locales (los conserva quien es llamado). Un double devuelto va en g_st0.
- Los flags se calculan solo donde algun camino los lee.
- Los funclets de excepciones C++ no se alcanzan y no se traducen.
"""
import array, bisect, collections, glob, mmap, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pe32 import PE32

R32 = ['eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi']
REG = {r: (r, 32, 0) for r in R32}
REG.update({r[1:]: (r, 16, 0) for r in R32})
for q in 'acdb':
    REG[q + 'l'] = ('e%sx' % q, 8, 0); REG[q + 'h'] = ('e%sx' % q, 8, 8)
SZ = {'BYTE': 8, 'WORD': 16, 'DWORD': 32, 'QWORD': 64, 'XMMWORD': 128, 'TBYTE': 80}
CC = {'e': 'zf', 'ne': '!zf', 'b': 'cf', 'ae': '!cf', 'be': '(cf|zf)', 'a': '!(cf|zf)', 'l': 'lf', 'ge': '!lf',
      'le': '(zf|lf)', 'g': '(!zf&!lf)', 's': 'sf', 'ns': '!sf', 'p': 'pf', 'np': '!pf', 'o': 'of', 'no': '!of'}
ALLF = frozenset(('zf', 'sf', 'cf', 'of', 'pf', 'lf'))      # lf: sf!=of, o sea «menor con signo»
NOF = frozenset()


def ccuse(c): return frozenset(re.findall(r'zf|sf|cf|of|pf|lf', CC[c]))


class Unimpl(Exception): pass


class Dis:
    """acceso por direccion al texto de objdump, sin cargarlo entero en objetos"""
    def __init__(self, folder):
        self.exe = folder + '/juego.exe'; self.parts = []; self.extra = {}
        for f in sorted(glob.glob(folder + '/dis*.txt')):
            fh = open(f, 'rb'); m = mmap.mmap(fh.fileno(), 0, access=mmap.ACCESS_READ)
            idx = f[:-4] + '.idx'
            A = array.array('I'); O = array.array('I')
            if os.path.exists(idx) and os.path.getmtime(idx) >= os.path.getmtime(f):
                n = os.path.getsize(idx) // 8
                with open(idx, 'rb') as h: A.fromfile(h, n); O.fromfile(h, n)
            else:
                o = 0
                for l in fh:
                    A.append(int(l[:l.index(b':')], 16)); O.append(o); o += len(l)
                with open(idx, 'wb') as h: A.tofile(h); O.tofile(h)
            self.parts.append((A, O, m))

    def _line(self, va):
        for A, O, m in self.parts:
            if A[0] + 96 * (A[0] > self.parts[0][0][0]) <= va <= A[-1] - 32:       # en los cortes entre tramos el texto puede estar desfasado: se desensambla aparte
                i = bisect.bisect_left(A, va)
                if A[i] == va and i + 1 < len(A):
                    return m[O[i]:O[i + 1]].decode(), A[i + 1]
        return None

    def get(self, va):
        r = self._line(va)
        if r is None:
            if va not in self.extra: self._local(va)
            r = self.extra.get(va)
            if r is None: raise Unimpl('sin codigo en %x' % va)
        t = r[0].split(':', 1)[1].strip()
        return re.sub(r'\s+<.*?>$', '', t.split('#')[0].strip()), r[1]

    def _local(self, va):
        t = subprocess.run(['objdump', '-d', '-M', 'intel', '--no-show-raw-insn', '--start-address=%d' % va,
                            '--stop-address=%d' % (va + 600), self.exe], capture_output=True, text=True).stdout
        L = [l for l in t.split('\n') if re.match(r' +[0-9a-f]+:', l)]
        a = [int(l[:l.index(':')], 16) for l in L]
        for i in range(len(L) - 1): self.extra.setdefault(a[i], (L[i], a[i + 1]))


CRT0 = 0x1d77000          # desde aqui, biblioteca de C de Microsoft: no se traduce; xmm0 se pasa y se recoge siempre
# ayudas de la biblioteca de Microsoft con convenio propio: se escriben en linea. va: (C, lee, cambia)
RTL = {0x1d7871d: ('', (), ()),                                  # guarda de pila: conserva todo
       0x1d784a0: ('esp-=eax;', ('eax',), ('eax',)),              # reserva de pila grande
       0x1d78b30: ('esp=(esp-eax)&~15u;', ('eax',), ('eax',)), 0x1d78b46: ('esp=(esp-eax)&~7u;', ('eax',), ('eax',)),
       0x1d78b60: ('{uint32_t n_=ecx&255;uint64_t v_=RET(eax,edx);v_=n_<64?v_<<n_:0;eax=(uint32_t)v_;edx=(uint32_t)(v_>>32);}', ('eax', 'ecx', 'edx'), ('eax', 'edx')),
       0x1d78b80: ('{uint32_t n_=ecx&255;int64_t v_=(int64_t)RET(eax,edx);v_>>=n_<64?n_:63;eax=(uint32_t)v_;edx=(uint32_t)((uint64_t)v_>>32);}', ('eax', 'ecx', 'edx'), ('eax', 'edx')),
       0x1d79430: ('{uint32_t n_=ecx&255;uint64_t v_=RET(eax,edx);v_=n_<64?v_>>n_:0;eax=(uint32_t)v_;edx=(uint32_t)(v_>>32);}', ('eax', 'ecx', 'edx'), ('eax', 'edx')),
       0x1d78a20: ('x0.d[0]=(double)ecx+(double)edx*4294967296.0;x0.q[1]=0;', ('ecx', 'edx'), ('xmm0', 'ecx', 'edx')),
       0x1d78a80: ('x0.d[0]=(double)ecx+(double)(int32_t)edx*4294967296.0;x0.q[1]=0;', ('ecx', 'edx'), ('xmm0', 'ecx', 'edx'))}
# las que toman sus datos de la pila x87 y dejan un valor menos: _ftol2_sse, _CIfmod, _CIatan2
RTLF = {0x1d78f00: ('eax=x_t32({0});', ('edx',), ('eax',)), 0x1d89dd0: ('{1}=x_fmod({1},{0});', (), ('eax', 'ecx', 'edx')), 0x1d8b420: ('{1}=x_atan2({1},{0});', (), ('eax', 'ecx', 'edx'))}
RTLF[0x1d9e9d0] = ('{0}=__builtin_log10({0});', (), ('eax', 'ecx', 'edx'))       # solo estima cuantas cifras tiene un numero; quien llama corrige
RTLF[0x1d79030] = ('{{int64_t v_=x_d2i_trunc({0});eax=(uint32_t)v_;edx=(uint32_t)((uint64_t)v_>>32);}}', (), ('eax', 'ecx', 'edx'))       # _ftol2: a entero de 64 bits
RTL.update(RTLF)
RTL[0x1d796e0] = ('{uint32_t b=esp+4u,s=M32(b),k=M32(D(0x2141f44u));M32(b)=ebp;ebp=b;M32(b-0xcu)=0x1d7c470u;M32(b-0x10u)=M32(FS(0));esp=b-0x10u-s;esp-=4;M32(esp)=ebx;esp-=4;M32(esp)=esi;esp-=4;M32(esp)=edi;'
                  'eax=k^b;esp-=4;M32(esp)=eax;M32(b-0x18u)=esp;M32(b-8u)=M32(b-4u)^k;M32(b-4u)=0xfffffffeu;M32(FS(0))=b-0x10u;}', ('ebx', 'esi', 'edi', 'ebp'), ('eax', 'ebp'))
RTL[0x1d78ba1] = ('M32(D(0x23a4ba4u))=1;M32(D(0x23a4ba8u))=0;M32(D(0x2141f50u))=3;eax=0;', (), ('eax', 'ecx', 'edx'))
SETJMP = 0x1d7cc20
# funciones de la biblioteca escritas a mano: longjmp, fmod
PROPIA = {0x1d7b140: '{uint32_t d=M32(esp+4u);memmove((void*)(uintptr_t)d,(void*)(uintptr_t)M32(esp+8u),M32(esp+12u));g_esp=esp+4u;return RET(d,edx);}', 0x1d7be50: '{uint32_t d=M32(esp+4u);memmove((void*)(uintptr_t)d,(void*)(uintptr_t)M32(esp+8u),M32(esp+12u));g_esp=esp+4u;return RET(d,edx);}',
          0x1d7bc20: '{uint32_t d=M32(esp+4u);memset((void*)(uintptr_t)d,(uint8_t)M32(esp+8u),M32(esp+12u));g_esp=esp+4u;return RET(d,edx);}',
          0x1d7e0ce: 'return x_longjmp(esp);', 0x1d7e720: 'g_st0=x_fmod(MD(esp+4u),MD(esp+12u));g_esp=esp+4u;return 0;'}
_I64 = '{int64_t v_=x_d2i_trunc(%s);eax=(uint32_t)v_;edx=(uint32_t)((uint64_t)v_>>32);}'
_E = lambda e, n=0: '{%sg_re[1]=ecx;g_esp=esp+%du;return %s;}' % (e, 4 + n, 'v')
PROPIA.update({0x1d7896b: _E('uint64_t v=(uint64_t)x_d2i_trunc(g_x[0].d[0]);'), 0x1d787e8: _E('uint64_t v=(uint64_t)x_d2i_trunc(g_x[0].f[0]);'),      # a entero de 64 bits
               0x1d78330: _E('int64_t a=(int64_t)M64(esp+4u),b=(int64_t)M64(esp+12u);uint64_t v=(uint64_t)(a==(int32_t)a&&b==(int32_t)b&&b!=-1?(int64_t)((int32_t)a/(int32_t)b):a/b);', 16),
               0x1d78af0: _E('uint64_t v=M64(esp+4u)*M64(esp+12u);', 16),
               0x1d8b38d: _E('float f=AF(esp+4u);uint64_t v=f>=-2147483648.0f&&f<=2147483648.0f?x_r32f(f):0;')})      # lrintf; fuera de rango, 0
PROPIA_VIV = {0x1d7896b: ['eax', 'xmm0'], 0x1d787e8: ['xmm0']} # lo que reciben fuera de lo normal: al no analizarse, hay que decirlo o quien las llama no se lo pasa
# las mismas, escritas en el sitio de la llamada
INL = {0x1d7896b: _I64 % 'x0.d[0]', 0x1d787e8: _I64 % 'x0.f[0]', 0x1d8b38d: '{float f_=AF(esp);eax=f_>=-2147483648.0f&&f_<=2147483648.0f?x_r32f(f_):0;}'}
# las que la plataforma sustituye (src/plataforma/gancho.c): la traducida queda como O_...
GANCHO = {0x1cafa50, 0x1caff30, 0x1ba3c90, 0x1b96840, 0x1d357a0, 0x1c5f020, 0x1c5f160, 0x1cb02f0,
          0x1d341b0, 0x1d351c0, 0x1d34d10, 0x1d341f0, 0x1d35340, 0x1d34120, 0x1d34c90, 0x1d34c70, 0x1d34010}  # musica: src/vita/musica.c
# atajos nativos OPCIONALES (local/nativas.c, no va en el repositorio): sustituyen tambien, pero con la misma retirada de pila que la original: quien las llama no cambia
# trozos sueltos escritos a mano: se ponen delante de la etiqueta (el resto de la funcion sigue traducido)
TROZO = {0x1cb06c0: '{extern void x_a16(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);x_a16(ebx,esi,edx,x2.u[0],x3.u[0],x4.u[0]);goto L_1cb06e4;}'}
_N = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'local', 'nativas.c')
NATIVA = {int(a, 16) for a in re.findall(r'^N\(([0-9a-f]+)\)', open(_N, encoding='utf-8').read(), re.M)} if os.path.exists(_N) else set()
RTL[SETJMP] = ('{x_jb*j=x_jbuf(M32(esp));j->r[0]=ebx;j->r[1]=esi;j->r[2]=edi;j->r[3]=ebp;j->r[4]=esp;j->st=x_marca();}eax=(uint32_t)setjmp(x_jbuf(M32(esp))->b);if(eax){x_jb*j=x_jult;ebx=j->r[0];esi=j->r[1];edi=j->r[2];ebp=j->r[3];esp=j->r[4];x_vuelve(j->st);}', ('ebx', 'esi', 'edi', 'ebp'), ('eax', 'ecx', 'edx'))
XRET = {0x1d78a80}        # devuelven en xmm0 sin leerlo


def num(s): return int(s, 16) if s.startswith('0x') else int(s)


class Tr:
    def __init__(self, folder):
        self.pe = PE32(folder + '/juego.exe'); self.dis = Dis(folder)
        self.gml = self.pe.gmltable(); self.name = {v: k for k, v in self.gml.items()}
        self.rel = array.array('I', sorted(self.pe.relocs())); self.imp = self.pe.imports(); self.relv = set(self.pe.u32(r) for r in self.rel)
        self.entries = set(self.gml.values())
        self.viv = self.dev = None

    def isreloc(self, a, b, v):
        """hay en la instruccion [a,b) una relocalizacion cuyo valor es v"""
        i = bisect.bisect_left(self.rel, a)
        while i < len(self.rel) and self.rel[i] < b:
            if self.pe.u32(self.rel[i]) == v: return True
            i += 1
        return False

    def konst(self, v, a, b):
        v &= 0xffffffff
        if v >= self.pe.base and self.isreloc(a, b, v):
            return '0x%xu' % v if self.pe.intext(v) else 'D(0x%xu)' % v
        return '0x%xu' % v


class Fn:
    xi = xo = xl = {}; a = 0
    def __init__(self, tr, va):
        self.t, self.va = tr, va
        self.ins = {}; self.succ = {}; self.sw = {}; self.calls = set(); self.labels = set(); self.pops = set()
        self.explore()

    # ---- recorrido
    def explore(self):
        work = [self.va]; prev = {}
        while work:
            a = work.pop()
            while a not in self.ins:
                txt, nx = self.t.dis.get(a)
                while re.match(r'(data16|cs|ds|bnd)\s', txt): txt = txt.split(None, 1)[1]
                mn, _, ops = txt.partition(' '); ops = ops.strip()
                if mn == '(bad)': raise Unimpl('instruccion ilegible en %x' % a)
                self.ins[a] = (mn, ops, nx); s = [nx]
                if mn == 'jmp':
                    if ops.startswith('0x'):
                        t = num(ops)
                        if t in self.t.entries and t != self.va: s = []; self.calls.add(t)
                        else: s = [t]
                    else:
                        m = re.fullmatch(r'DWORD PTR \[(\w+)\*4\+(0x[0-9a-f]+)\]', ops)
                        if m: self.sw[a] = self.table(a, m.group(1), num(m.group(2)), prev); s = sorted(set(self.sw[a]))
                        else: s = []
                elif mn in ('ret', 'int3', 'ud2', 'hlt'):
                    s = []
                    if mn == 'ret': self.pops.add(num(ops) if ops else 0)
                elif mn[0] == 'j': s = [nx, num(ops)]
                elif mn == 'call' and ops.startswith('0x'): self.calls.add(num(ops))
                self.succ[a] = s
                if not s: break
                if mn[0] == 'j': self.labels.update(s if mn == 'jmp' else s[1:])
                for t in s[1:] if mn != 'jmp' else s: prev.setdefault(t, a); work.append(t)
                if mn == 'jmp': break
                prev.setdefault(nx, a); a = nx
        self.order = sorted(self.ins)

    def table(self, a, reg, T, prev):
        """numero de casos: del cmp previo al salto"""
        p = a; n = None; bytetab = None
        for _ in range(14):
            p = prev.get(p)
            if p is None: break
            mn, ops, _nx = self.ins[p]
            m = re.search(r'BYTE PTR \[\w+\+(0x[0-9a-f]+)\]', ops) if mn == 'movzx' and ops.startswith(reg + ',') else None
            if m: bytetab = num(m.group(1))
            m = re.fullmatch(r'(.+),(0x[0-9a-f]+|\d+)', ops) if mn == 'cmp' else None
            if m: n = num(m.group(2)) + 1; break
        if n is None or n > 4096:       # sin tope a la vista: las casillas seguidas que apuntan dentro de esta funcion
            n = 0
            while self.t.isreloc(T + 4 * n, T + 4 * n + 1, self.t.pe.u32(T + 4 * n)) and self.va <= self.t.pe.u32(T + 4 * n) < T: n += 1
            if not n: raise Unimpl('switch sin limite en %x' % a)
            bytetab = None
        if bytetab: n = max(self.t.pe.u8(bytetab + i) for i in range(n)) + 1
        out = [self.t.pe.u32(T + 4 * i) for i in range(n)]
        # el caso del limite (ja / jae) puede dejar una casilla de mas
        while out and not self.t.pe.intext(out[-1]): out.pop()
        return out

    # ---- operandos
    def split(self, ops):
        out = []; d = 0; c = ''
        for ch in ops:
            if ch in '[(': d += 1
            if ch in '])': d -= 1
            if ch == ',' and d == 0: out.append(c.strip()); c = ''
            else: c += ch
        if c.strip(): out.append(c.strip())
        return out

    def addr(self, s):
        m = re.fullmatch(r'(?:(\w\w):)?(?:\[(.+)\]|(0x[0-9a-f]+))', s)
        if not m: raise Unimpl('operando ' + s)
        seg, br, ab = m.groups(); parts = []
        if ab: parts.append(self.t.konst(num(ab), self.a, self.nx))
        else:
            for sg, tk in re.findall(r'([+-]?)([^+-]+)', br):
                if tk in REG: parts.append(sg + tk)
                elif '*' in tk:
                    r, k = tk.split('*')
                    if r == 'eiz': continue
                    parts.append('%s%s*%su' % (sg or '+', r, k))
                else:
                    v = num(tk)
                    if sg == '-': parts.append('-0x%xu' % v)
                    elif v: parts.append('+' + self.t.konst(v, self.a, self.nx))
        e = ''.join(p if p[0] in '+-' or not i else '+' + p for i, p in enumerate(parts)).lstrip('+') or '0u'
        if seg == 'fs': return 'FS(%s)' % e
        return e

    def op(self, s, size=None):
        """(clase, tamano, dato)"""
        if s in REG: return ('r', REG[s][1], s)
        if re.fullmatch(r'xmm\d', s): return ('x', 128, self.xi.get(self.a, {}).get(int(s[3:]), 'x' + s[3:]))
        if re.fullmatch(r'-?(0x[0-9a-f]+|\d+)', s): return ('i', size, num(s))
        m = re.match(r'(\w+) PTR (.+)', s)
        if m: return ('m', SZ[m.group(1)], self.addr(m.group(2)))
        return ('m', size, self.addr(s))

    def rd(self, o, size=None):
        k, n, v = o; n = n or size
        if k == 'r':
            r, n, h = REG[v]
            return r if n == 32 else '(uint%d_t)%s' % (n, '(%s>>8)' % r if h else r)
        if k == 'i':
            v &= (1 << size) - 1
            return self.t.konst(v, self.a, self.nx) if size == 32 else '%s0x%x%s' % ('(uint%d_t)' % size if size < 32 else '', v, 'ull' if size == 64 else 'u')
        if k == 'm': return self.mm(n, v)
        raise Unimpl('lectura de ' + str(o))

    def wr(self, o, e, size=None):
        k, n, v = o; n = n or size
        if k == 'r':
            r, n, h = REG[v]
            if n == 32: return '%s=%s;' % (r, e)
            if n == 16: return '%s=(%s&0xffff0000u)|(uint16_t)(%s);' % (r, r, e)
            if h: return '%s=(%s&0xffff00ffu)|((uint32_t)(uint8_t)(%s)<<8);' % (r, r, e)
            return '%s=(%s&0xffffff00u)|(uint8_t)(%s);' % (r, r, e)
        if k == 'm':
            q = self.mm(n, v)
            if n == 32 and q[0] == 'M' and re.fullmatch(r'(0x[0-9a-f]+u|D\(0x[0-9a-f]+u\))', e): return 'K32(%s,%s);' % (v, e)
            return '%s=%s;' % (q, e)
        raise Unimpl('escritura en ' + str(o))

    def mm(self, n, v):
        """M.. o A.. segun se sepa que la direccion es multiplo de 4"""
        if n in (32, 64, 'F', 'D') and self.t.viv is not None:
            m = re.fullmatch(r'D\(0x([0-9a-f]+)u\)', v); k = re.fullmatch(r'e[sb]p[+-]0x([0-9a-f]+)u', v)
            if k and int(k.group(1), 16) % 4: return 'M%s(%s)' % (n, v)
            if self.va < 0x1b0b7f0 or re.fullmatch(r'esp([+-]0x[0-9a-f]+u)?', v) or (self.marco and re.fullmatch(r'ebp([+-]0x[0-9a-f]+u)?', v)) or (m and int(m.group(1), 16) % 4 == 0): return 'A%s(%s)' % (n, v)
        return 'M%s(%s)' % (n, v)

    # ---- flags: que define y que usa cada instruccion
    def fl(self, mn, ops):
        if mn in ('add', 'sub', 'cmp', 'test', 'and', 'or', 'xor', 'neg', 'imul', 'mul', 'comisd', 'comiss', 'ucomisd', 'ucomiss', 'xadd', 'cmpxchg', 'sahf'): return ALLF, NOF
        if mn in ('adc', 'sbb'): return ALLF, frozenset(('cf',))
        if mn in ('inc', 'dec'): return ALLF - {'cf'}, NOF
        if mn in ('bt', 'bts', 'btr'): return frozenset(('cf',)), NOF
        if mn in ('bsr', 'bsf'): return frozenset(('zf',)), NOF
        if mn in ('shl', 'shr', 'sar', 'shld', 'shrd'):
            c = self.split(ops)[-1]
            return (ALLF, NOF) if c not in ('cl',) else (NOF, NOF) if False else (ALLF, ALLF)
        if mn in ('rol', 'ror'): return frozenset(('cf', 'of')), NOF
        if mn in ('rcr', 'rcl'): return frozenset(('of',)), frozenset(('cf',))
        if mn in ('repz', 'repnz', 'repe', 'repne'): return ALLF, NOF
        if mn == 'lahf': return NOF, frozenset(('zf', 'sf', 'cf', 'pf'))
        if mn[0] == 'j' and mn not in ('jmp', 'jecxz'): return NOF, ccuse(mn[1:])
        if mn.startswith('set'): return NOF, ccuse(mn[3:])
        if mn.startswith('cmov'): return NOF, ccuse(mn[4:])
        if mn == 'lock': return self.fl(*(ops.split(None, 1) + [''])[:2])
        if mn in ('call', 'ret'): return ALLF, NOF
        return NOF, NOF

    def liveness(self):
        D = {}; U = {}
        for a, (mn, ops, nx) in self.ins.items(): D[a], U[a] = self.fl(mn, ops)
        pred = collections.defaultdict(list)
        for a, s in self.succ.items():
            for t in s: pred[t].append(a)
        self.lah = {nx for a, (mn, ops, nx) in self.ins.items() if mn == 'lahf' and len(pred[nx]) == 1 and self.ins.get(nx, ('',) * 2)[0] == 'test' and self.ins[nx][1].replace(' ', '') == 'ah,0x44'}
        out = {a: NOF for a in self.ins}; inn = {a: NOF for a in self.ins}
        work = collections.deque(a for a in reversed(self.order) if U[a])
        for a in self.ins: inn[a] = U[a]
        for a in list(work): work.extend(pred[a])
        while work:
            a = work.popleft(); o = NOF
            for t in self.succ[a]: o = o | inn[t]
            out[a] = o; n = U[a] | (o - D[a])
            if n != inn[a]: inn[a] = n; work.extend(pred[a])
        self.live = {a: out[a] & D[a] for a in self.ins}
        self.lah = {a for a in self.lah if self.live[a] == {'pf'}}      # comparacion de decimales «iguales»: sobran lahf y la paridad
        for a in self.ins:
            if self.ins[a][0] == 'lahf' and self.ins[a][2] in self.lah: self.lah.add(a)
        self.lah2 = {self.ins[self.ins[a][2]][2] for a in self.ins if self.ins[a][0] in ('comisd', 'ucomisd', 'comiss', 'ucomiss') and self.ins[a][2] in self.lah and len(pred[self.ins[a][2]]) == 1}

    def depth(self):
        """profundidad estatica de la pila x87 a la entrada de cada instruccion"""
        self.fp = {self.va: 0}; work = [self.va]; FP = getattr(self.t, 'fpret', None); self.falta = 0; self.dev80 = False; self.malfp = 0
        while work:
            a = work.pop(); d = self.fp[a]; mn, ops, nx = self.ins[a]
            if FP is not None:
                if mn == 'call':
                    if ops.startswith('0x') and num(ops) in RTLF:
                        if d < 1: self.falta = self.falta or a
                        d -= num(ops) != 0x1d9e9d0
                    else: d += (num(ops) in FP) if ops.startswith('0x') else self.usa_st(a)
                elif mn == 'jmp' and not self.succ[a] and ops.startswith('0x') and num(ops) in FP: self.dev80 = True
                elif mn == 'ret' and d > 0: self.dev80 = True
                elif d < 1 and mn[0] == 'f' and mn not in ('fld', 'fild', 'fldz', 'fld1', 'fldpi', 'fnstcw', 'fstcw', 'fldcw', 'fwait', 'fnstsw', 'fnstenv', 'fldenv', 'fstsw', 'fnclex', 'fninit', 'finit', 'fldl2e', 'fldln2', 'fldl2t', 'fldlg2'): self.falta = self.falta or a
            if mn in ('fld', 'fild', 'fldz', 'fld1', 'fldpi', 'fldl2e', 'fldln2', 'fldl2t', 'fldlg2'): d += 1
            elif mn in ('fstp', 'fistp', 'fisttp', 'faddp', 'fmulp', 'fsubp', 'fsubrp', 'fdivp', 'fdivrp', 'fucomip', 'fcomip', 'fcomp', 'fucomp'):
                d = max(d, 1) - 1
            elif mn in ('fcompp', 'fucompp'): d = max(d, 2) - 2
            for t in self.succ[a]:
                if t not in self.fp: self.fp[t] = d; work.append(t)
                elif self.fp[t] != d:
                    if FP is None or self.va < CRT0: raise Unimpl('pila x87 desigual en %x' % t)
                    self.malfp = t

    def usa_st(self, a):
        """tras una llamada indirecta: lo siguiente que toca la pila x87 usa un valor que solo puede venir de ella"""
        a = self.ins[a][2]
        for _ in range(40):
            if a not in self.ins: return 0
            mn, ops, nx = self.ins[a]
            if mn[0] == 'f' and mn not in ('fwait', 'fnstcw', 'fldcw', 'fstcw'): return int(mn not in ('fld', 'fild', 'fldz', 'fld1') or ops.startswith('st'))
            if mn in ('call', 'ret') or mn[0] == 'j' and mn != 'jmp': return 0
            a = num(ops) if mn == 'jmp' and ops.startswith('0x') else nx
        return 0

    # ---- emision
    def flags(self, a, kind, n, r='r', x='a', y='b'):
        L = self.live[a]; o = []; U = 'uint%d_t' % n
        if 'zf' in L: o.append('zf=(%s)%s==0;' % (U, r))
        if 'sf' in L: o.append('sf=((%s)%s>>%d)&1;' % (U, r, n - 1))
        if 'pf' in L: o.append('pf=PAR(%s);' % r)
        if 'lf' in L:
            I = 'int%d_t' % n
            o.append({'sub': 'lf=(%s)%s<(%s)%s;' % (I, x, I, y), 'log': 'lf=(%s)%s<0;' % (I, r), 'add': 'lf=(int64_t)(%s)%s+(int64_t)(%s)%s<0;' % (I, x, I, y)}[kind])
        if kind == 'add':
            if 'cf' in L: o.append('cf=(%s)%s<(%s)%s;' % (U, r, U, x))
            if 'of' in L: o.append('of=(((%s^%s)&(%s^%s))>>%d)&1;' % (x, r, y, r, n - 1))
        elif kind == 'sub':
            if 'cf' in L: o.append('cf=(%s)%s<(%s)%s;' % (U, x, U, y))
            if 'of' in L: o.append('of=(((%s^%s)&(%s^%s))>>%d)&1;' % (x, y, x, r, n - 1))
        elif kind == 'log':
            if 'cf' in L: o.append('cf=0;')
            if 'of' in L: o.append('of=0;')
        return ''.join(o)

    def xs(self, s, n):
        """fuente SSE escalar o completa como expresion C"""
        o = self.op(s); q = {'f': ('.f[0]', 'MF'), 'd': ('.d[0]', 'MD'), 'q': ('.q[0]', 'M64'), 'u': ('.u[0]', 'M32')}[n]
        if o[0] == 'x': return o[2] + q[0]
        if o[0] == 'r': return o[2]
        return self.mm({'f': 'F', 'd': 'D', 'q': 64, 'u': 32}[n], o[2])

    def xv(self, s):
        o = self.op(s)
        return o[2] if o[0] == 'x' else 'MX(%s)' % o[2]

    def st(self, i=0):
        d = self.d - 1 - i
        return 'st%d' % d if d >= 0 else 'g_st0'

    def callx(self, target, direct):
        if direct is not None:
            t = self.t
            if direct in t.chkstk: return 'esp-=eax;'
            if t.viv is not None: pre, post = self.pasa(direct), ''.join(self.recoge(direct))
            else: pre = post = ''
            if t.viv is None and (direct in t.xabi or direct >= CRT0): pre = 'g_x0=x0;'; post = 'x0=g_x0;'
            f = 'F_%x' % direct if direct in t.done else 'X_%x' % direct; pu = getattr(t, 'pur', {}).get(direct)
            return 'esp-=4;%srr=%s(esp,ecx,edx);eax=(uint32_t)rr;edx=(uint32_t)(rr>>32);%s%s' % (pre, f, 'esp=g_esp;' if pu is None else 'ESPC(%du);' % (4 + pu), post)
        return '{uint32_t f_=%s;esp-=4;rr=x_dispatch(f_,esp,ecx,edx);eax=(uint32_t)rr;edx=(uint32_t)(rr>>32);esp=g_esp;}' % target

    def pasa(self, v):
        return ''.join('g_x[%s]=%s;' % (r[3:], self.xn(r, self.xi)) if r[0] == 'x' else 'g_re[%d]=%s;' % (R32.index(r), r) for r in self.t.viv.get(v, ()))
    def xn(self, r, d): return d.get(self.a, {}).get(int(r[3:]), 'x' + r[3:])
    def recoge(self, v):
        for r in self.t.dev.get(v, ()): yield '%s=g_x[%s];' % (self.xn(r, self.xo), r[3:]) if r[0] == 'x' else '%s=g_re[%d];' % (r, R32.index(r))
    def ret(self, n):
        s = 'g_st0=st%d;' % (self.d - 1) if self.d >= 1 else ''
        if self.t.viv is not None: s += ''.join('g_x[%s]=%s;' % (r[3:], self.xn(r, self.xi)) if r[0] == 'x' else 'g_re[%d]=%s;' % (R32.index(r), r) for r in self.t.dev.get(self.va, ()))
        return ('%sg_esp=esp+%du;return RET(eax,edx);' if getattr(self.t, 'pur', {}).get(self.va) is None else '%sSP(%du);return RET(eax,edx);') % (s, 4 + n)

    def emit(self, a):
        mn, ops, nx = self.ins[a]; self.a, self.nx = a, nx; self.d = self.fp.get(a, 0)
        if mn == 'lock' or mn == 'notrack': mn, _, ops = ops.partition(' '); ops = ops.strip()
        o = self.split(ops) if mn not in ('rep', 'repz', 'repnz') else [ops]
        L = self.live[a]
        if mn in ('nop', 'pause', 'lfence', 'mfence', 'sfence', 'fwait', 'prefetchw', 'cld', 'emms') or mn.startswith('prefetch'): return ''
        if mn in ('int3', 'ud2', 'hlt', 'int'): return 'x_trap(0x%xu);' % a
        if mn == 'mov':
            d, s = self.op(o[0]), self.op(o[1]); n = d[1] or s[1]
            if o[0] in ('fs', 'gs', 'ds', 'es'): raise Unimpl('mov de segmento')
            return self.wr(d, self.rd(s, n), n)
        if mn in ('movzx', 'movsx'):
            d, s = self.op(o[0]), self.op(o[1]); e = self.rd(s)
            if mn == 'movsx': e = '(uint32_t)(int32_t)(int%d_t)%s' % (s[1], e)
            return self.wr(d, e)
        if mn == 'lea': return self.wr(self.op(o[0]), self.addr(o[1]))
        if mn == 'push': return '{uint32_t v_=%s;esp-=4;M32(esp)=v_;}'.replace('M32', 'A32' if self.t.viv is not None else 'M32') % self.rd(self.op(o[0], 32), 32) if a not in self.muerto else 'esp-=4;'
        if mn == 'pop':
            d = self.op(o[0], 32)
            return '{uint32_t v_=%s;esp+=4;%%s}' % self.mm(32, 'esp') % self.wr(d, 'v_', 32)
        if mn == 'leave': return 'esp=ebp;ebp=%s;esp+=4;' % self.mm(32, 'esp')
        if mn == 'xchg':
            x, y = self.op(o[0]), self.op(o[1])
            if o[0] == o[1]: return ''
            n = x[1] or y[1]
            return '{uint%d_t a=%s,b=%s;%s%s}' % (n, self.rd(x, n), self.rd(y, n), self.wr(x, 'b', n), self.wr(y, 'a', n))
        if mn in ('add', 'sub', 'cmp', 'and', 'or', 'xor', 'test', 'adc', 'sbb'):
            d = self.op(o[0]); s = self.op(o[1], d[1]); n = d[1] or s[1]; U = 'uint%d_t' % n
            if mn in ('xor', 'sub') and o[0] == o[1] and d[0] == 'r': return self.wr(d, '0u') + '{%s r=0,a=0,b=0;(void)r;(void)a;(void)b;%s}' % (U, self.flags(a, 'log', n))
            x = '%s a=%s,b=%s' % (U, self.rd(d, n), self.rd(s, n))
            if mn in ('adc', 'sbb'):
                sg = '+' if mn == 'adc' else '-'; lf = 'lf' in L; self.live[a] = L = L - {'lf'}; f = self.flags(a, None, n)
                e = '{%s;uint32_t c_=cf;%s r=a%sb%sc_;' % (x, U, sg, sg)
                if lf: e += 'lf=(int64_t)(int%d_t)a%s(int64_t)(int%d_t)b%s(int64_t)c_<0;' % (n, sg, n, sg)
                if 'cf' in L: e += 'cf=((uint64_t)a%s;' % ('+b+c_)>>%d&1' % n if mn == 'adc' else '<(uint64_t)b+c_)')
                if 'of' in L: e += 'of=(((%s)&(a^r))>>%d)&1;' % ('~(a^b)' if mn == 'adc' else 'a^b', n - 1)
                return e + f + self.wr(d, 'r', n) + '}'
            c = {'add': '+', 'sub': '-', 'cmp': '-', 'and': '&', 'test': '&', 'or': '|', 'xor': '^'}[mn]
            f = self.flags(a, 'add' if c == '+' else 'sub' if c == '-' else 'log', n)
            if mn == 'test' and s[0] == 'i' and 'pf' in L and 0 < bin(s[2] & 255).count('1') < 4:
                k = [i for i in range(8) if s[2] >> i & 1]
                f = f.replace('pf=PAR(r);', ('pf=!qf;' if a in self.lah2 else '(void)b;pf=(!zf)|pf;') if a in self.lah else 'pf=1^((%s)&1);' % '^'.join('((uint32_t)a>>%d)' % i for i in k))
            if mn in ('cmp', 'test'): return '{%s;%s r=a%sb;(void)r;%s}' % (x, U, c, f) if f else ''
            return '{%s;%s r=a%sb;%s%s}' % (x, U, c, f, self.wr(d, 'r', n))
        if mn in ('inc', 'dec'):
            d = self.op(o[0]); n = d[1]; U = 'uint%d_t' % n
            return '{%s a=%s,b=1,r=a%sb;(void)b;%s%s}' % (U, self.rd(d), '+' if mn == 'inc' else '-', self.flags(a, 'add' if mn == 'inc' else 'sub', n), self.wr(d, 'r'))
        if mn == 'neg':
            d = self.op(o[0]); n = d[1]
            return '{uint%d_t a=0,b=%s,r=a-b;%s%s}' % (n, self.rd(d), self.flags(a, 'sub', n), self.wr(d, 'r'))
        if mn == 'not': d = self.op(o[0]); return self.wr(d, '~' + self.rd(d))
        if mn in ('shl', 'shr', 'sar'):
            d = self.op(o[0]); n = d[1]; c = self.rd(self.op(o[1], 8), 8) if len(o) > 1 else '1u'
            U = 'uint%d_t' % n; ty = 'int%d_t' % n if mn == 'sar' else U
            e = '(%s)((uint32_t)a<<c)' % U if mn == 'shl' else '(%s)((%s)a>>%s)' % (U, ty, 'c' if n == 32 or mn == 'shr' else '(c>%d?%d:c)' % (n - 1, n - 1))
            lf = 'lf' in L
            if lf: self.live[a] = L = (L - {'lf'}) | {'sf', 'of'}
            f = self.flags(a, None, n)
            if 'cf' in L: f += 'cf=(%s)&1;' % ('(uint32_t)(((uint64_t)a<<c)>>%d)' % n if mn == 'shl' else '(uint32_t)(((%sint64_t)(%s)a)>>(c-1))' % ('' if mn == 'sar' else 'u', ty))
            if 'of' in L: f += 'of=%s;' % ('((r>>%d)&1)^cf' % (n - 1) if mn == 'shl' and 'cf' in L else '((a^r)>>%d)&1' % (n - 1) if mn == 'shl' else '(a>>%d)&1' % (n - 1) if mn == 'shr' else '0')
            if lf: f += 'lf=sf!=of;'
            return '{%s a=%s;uint32_t c=%s&31;if(c){%s r=%s;%s%s}}' % (U, self.rd(d), c, U, e, f, self.wr(d, 'r'))
        if mn in ('rcr', 'rcl'):
            d = self.op(o[0])
            if len(o) > 1 and o[1] not in ('1', '0x1') or d[1] != 32: raise Unimpl(mn)
            return '{uint32_t a=%s;%s;cf=a%s;}' % (self.rd(d), self.wr(d, '(a>>1)|(cf<<31)' if mn == 'rcr' else '(a<<1)|cf').rstrip(';'), '&1' if mn == 'rcr' else '>>31')
        if mn == 'stmxcsr': return self.wr(self.op(o[0]), '0x1f80u', 32)
        if mn == 'ldmxcsr': return ''
        if mn in ('rol', 'ror'):
            d = self.op(o[0]); n = d[1]; c = self.rd(self.op(o[1], 8), 8) if len(o) > 1 else '1u'
            if L: raise Unimpl('flags de ' + mn)
            q = ('<<', '>>') if mn == 'rol' else ('>>', '<<')
            return '{uint%d_t a=%s;uint32_t c=%s&%d;if(c)%s}' % (n, self.rd(d), c, n - 1, self.wr(d, '(uint%d_t)((a%sc)|(a%s(%d-c)))' % (n, q[0], q[1], n)))
        if mn in ('shld', 'shrd'):
            d = self.op(o[0]); s = self.op(o[1]); c = self.rd(self.op(o[2], 8), 8)
            if L or d[1] != 32: raise Unimpl('flags de ' + mn)
            e = '(a<<c)|(b>>(32-c))' if mn == 'shld' else '(a>>c)|(b<<(32-c))'
            return '{uint32_t a=%s,b=%s,c=%s&31;if(c)%s}' % (self.rd(d), self.rd(s), c, self.wr(d, e))
        if mn in ('bt', 'bts', 'btr'):
            d = self.op(o[0]); s = self.op(o[1], 8)
            if d[0] == 'm' and s[0] == 'r':
                i = self.rd(self.op(o[1]), 32); q = 'M32(%s+(uint32_t)((int32_t)%s>>5)*4u)' % (d[2], i); e = '{uint32_t a=%s,b=%s&31;' % (q, i)
                if 'cf' in L: e += 'cf=(a>>b)&1;'
                return e + ('' if mn == 'bt' else q + ('=a|(1u<<b);' if mn == 'bts' else '=a&~(1u<<b);')) + '}'
            n = d[1]; e = '{uint32_t a=%s,b=%s&%d;' % (self.rd(d), self.rd(s, 8), n - 1)
            if 'cf' in L: e += 'cf=(a>>b)&1;'
            if mn != 'bt': e += self.wr(d, 'a|(1u<<b)' if mn == 'bts' else 'a&~(1u<<b)')
            return e + '}'
        if mn in ('bsr', 'bsf'):
            d, s = self.op(o[0]), self.op(o[1])
            return '{uint32_t a=%s;%sif(a)%s}' % (self.rd(s), 'zf=a==0;' if 'zf' in L else '', self.wr(d, '31u-__builtin_clz(a)' if mn == 'bsr' else '(uint32_t)__builtin_ctz(a)'))
        if mn in ('imul', 'mul'):
            sz = 'sf=((uint32_t)r>>31)&1;zf=0;pf=0;' if L & {'zf', 'sf', 'pf', 'lf'} else ''
            if 'lf' in L: sz += 'lf=sf!=of;'     # sin definir en el manual; asi lo hacen los procesadores
            c = 'cf=of=%s;' if L else ''
            if len(o) == 1:
                s = self.op(o[0])
                if s[1] != 32: raise Unimpl('mul corto')
                if mn == 'mul': return '{uint64_t r=(uint64_t)eax*%s;%seax=(uint32_t)r;edx=(uint32_t)(r>>32);}' % (self.rd(s), c and c % '(r>>32)!=0')
                return '{int64_t r=(int64_t)(int32_t)eax*(int32_t)%s;%seax=(uint32_t)r;edx=(uint32_t)((uint64_t)r>>32);}' % (self.rd(s), c and c % 'r!=(int32_t)r')
            d = self.op(o[0]); x = self.op(o[-2] if len(o) == 3 else o[0]); y = self.op(o[-1], 32)
            if d[1] != 32: raise Unimpl('imul corto')
            return '{int64_t r=(int64_t)(int32_t)%s*(int32_t)%s;%s%s}' % (self.rd(x), self.rd(y, 32), (c and c % 'r!=(int32_t)r') + sz, self.wr(d, '(uint32_t)r'))
        if mn in ('div', 'idiv'):
            s = self.op(o[0])
            if s[1] != 32: raise Unimpl('div corto')
            if mn == 'div': return 'X_DIV(%s)' % self.rd(s)
            return 'X_IDIV(%s)' % self.rd(s)
        if mn == 'cdq': return 'edx=(uint32_t)((int32_t)eax>>31);'
        if mn == 'movs':
            n = 8 if 'BYTE' in ops else 32 if 'DWORD' in ops else 16; return 'M%d(edi)=M%d(esi);edi+=%d;esi+=%d;' % (n, n, n // 8, n // 8)
        if mn == 'stos': n = 8 if 'BYTE' in ops else 32 if 'DWORD' in ops else 16; return 'M%d(edi)=eax;edi+=%d;' % (n, n // 8)
        if mn == 'cbw': return 'eax=(eax&0xffff0000u)|(uint16_t)(int8_t)eax;'
        if mn == 'cwd': return 'edx=(edx&0xffff0000u)|(uint16_t)((int16_t)eax>>15);'
        if mn == 'cwde': return 'eax=(uint32_t)(int32_t)(int16_t)eax;'
        if mn == 'lahf': return 'eax=(eax&0xffff00ffu)|((uint32_t)(cf|2|pf<<2|zf<<6|sf<<7)<<8);'
        if mn == 'sahf': return '{uint32_t h=eax>>8;cf=h&1;pf=h>>2&1;zf=h>>6&1;sf=h>>7&1;lf=sf;}'
        if mn.startswith('set'): return self.wr(self.op(o[0], 8), CC[mn[3:]], 8)
        if mn.startswith('cmov'): d = self.op(o[0]); return '{uint32_t v_=%s;if(%s)%s}' % (self.rd(self.op(o[1]), 32), CC[mn[4:]], self.wr(d, 'v_'))
        if mn == 'xadd':
            d, s = self.op(o[0]), self.op(o[1])
            return '{uint32_t a=%s,b=%s,r=a+b;%s%s%s}' % (self.rd(d), self.rd(s), self.flags(a, 'add', 32), self.wr(s, 'a'), self.wr(d, 'r'))
        if mn == 'cmpxchg':
            d, s = self.op(o[0]), self.op(o[1])
            return '{uint32_t a=eax,b=%s,r=a-b;%sif(a==b){%s}else eax=b;}' % (self.rd(d), self.flags(a, 'sub', 32), self.wr(d, self.rd(s)))
        if mn == 'rep':
            w, _, r = ops.partition(' '); n = 8 if 'BYTE' in r else 16 if ' WORD' in ' ' + r and 'DWORD' not in r else 32
            if w == 'stos': return 'while(ecx){M%d(edi)=eax;edi+=%d;ecx--;}' % (n, n // 8)
            if w == 'movs': return 'while(ecx){M%d(edi)=M%d(esi);edi+=%d;esi+=%d;ecx--;}' % (n, n, n // 8, n // 8)
            raise Unimpl('rep ' + w)
        # ---- control
        if mn == 'jmp':
            if a in self.sw:
                r = re.match(r'DWORD PTR \[(\w+)', ops).group(1); by = collections.defaultdict(list)
                for i, t in enumerate(self.sw[a]): by[t].append(i)
                return 'switch(%s){%sdefault:x_trap(0x%xu);}' % (r, ''.join('%s goto L_%x;' % (''.join('case %d:' % i for i in v), t) for t, v in by.items()), a)
            if ops.startswith('0x'):
                t = num(ops)
                if t in self.t.entries and t != self.va:
                    f = '%s_%x(esp,ecx,edx)' % ('F' if t in self.t.done else 'X', t); P = getattr(self.t, 'pur', {}); pre = self.pasa(t) if self.t.viv is not None else ''
                    # quien nos llama mirara g_esp si nuestra retirada no es conocida; la funcion a la que saltamos no lo escribe si la suya si lo es
                    if P.get(self.va) is None and P.get(t) is not None: return '%srr=%s;g_esp=esp+%du;return rr;' % (pre, f, 4 + P[t])
                    return '%sreturn %s;' % (pre, f)
                return 'goto L_%x;' % t
            return 'return x_dispatch(%s,esp,ecx,edx);' % self.rd(self.op(o[0]))
        if mn == 'jecxz': return 'if(!ecx)goto L_%x;' % num(ops)
        if mn[0] == 'j': return 'if(%s)goto L_%x;' % (CC[mn[1:]], num(ops))
        if mn == 'call':
            if self.t.viv is not None and ops.startswith('0x') and num(ops) in RTL:
                t = num(ops)
                if t in (0x1d78a20, 0x1d78a80): return RTL[t][0].replace('x0', self.xn('xmm0', self.xo))
                return RTL[t][0].format(self.st(0), self.st(1)) if t in RTLF else RTL[t][0]
            if self.t.viv is not None and ops.startswith('0x') and num(ops) in INL: return INL[num(ops)].replace('x0', self.xn('xmm0', self.xi))
            FP = getattr(self.t, 'fpret', None)
            if self.d and FP is None: raise Unimpl('llamada con la pila x87 ocupada')
            q = '' if FP is None or not ((num(ops) in FP) if ops.startswith('0x') else self.usa_st(a)) else 'st%d=g_st0;' % self.d
            if ops.startswith('0x'): return self.callx(None, num(ops)) + q
            return self.callx(self.rd(self.op(o[0])), None) + q
        if mn == 'ret': return self.ret(num(ops) if ops else 0)
        if mn[0] == 'f': return self.x87(mn, o)
        return self.sse(mn, o, L)

    def x87(self, mn, o):
        m = self.op(o[0]) if o and not o[0].startswith('st') and o[0] != 'ax' and mn not in ('fnstenv', 'fldenv') else None
        si = int(re.sub(r'\D', '', o[-1 if mn[-1] != 'p' else 0]) or 0) if o and o[0].startswith('st') else 0
        push = 'st%d' % self.d
        if mn == 'fld': return '%s=%s;' % (push, self.mm('F' if m[1] == 32 else 'D', m[2]) if m else self.st(si))
        if mn == 'fild': return '%s=(double)(int%d_t)%s;' % (push, m[1], self.mm(m[1], m[2]))
        if mn in ('fldz', 'fld1'): return '%s=%s;' % (push, '0.0' if mn == 'fldz' else '1.0')
        if mn in ('fst', 'fstp'):
            if not m: return '%s=%s;' % (self.st(si), self.st()) if si else ''
            if m[1] == 80: raise Unimpl('fstp de 80 bits')
            q = self.mm('F' if m[1] == 32 else 'D', m[2]); return 'SD(%s,%s);' % (m[2], self.st()) if q[:2] == 'MD' else '%s=%s;' % (q, self.st())
        if mn in ('fnstcw', 'fstcw'): return 'M16(%s)=cw;' % m[2]
        if mn == 'fldcw': return 'cw=M16(%s);' % m[2]
        if mn in ('fistp', 'fist', 'fisttp'):
            f = 'x_d2i_trunc(%s)' % self.st() if mn == 'fisttp' else 'x_d2i(%s,cw)' % self.st()
            if m[1] == 64: return 'M64(%s)=(uint64_t)%s;' % (m[2], f)
            return 'M%d(%s)=x_sat%d(%s);' % (m[1], m[2], m[1], f)
        if mn == 'fchs': return '%s=-%s;' % (self.st(), self.st())
        if mn == 'fabs': return '%s=__builtin_fabs(%s);' % (self.st(), self.st())
        if mn == 'fsqrt': return '%s=__builtin_sqrt(%s);' % (self.st(), self.st())
        if mn == 'fxch': return '{double t_=%s;%s=%s;%s=t_;}' % (self.st(), self.st(), self.st(si or 1), self.st(si or 1))
        k = {'fadd': '%s+%s', 'fmul': '%s*%s', 'fsub': '%s-%s', 'fdiv': '%s/%s'}
        if mn in k and m: return '%s=%s;' % (self.st(), k[mn] % (self.st(), self.mm('F' if m[1] == 32 else 'D', m[2])))
        KR = {'fsubr': '%s-%s', 'fdivr': '%s/%s'}
        if mn in KR and m: return '%s=%s;' % (self.st(), KR[mn] % (self.mm('F' if m[1] == 32 else 'D', m[2]), self.st()))
        if mn in ('fadd', 'fmul', 'fsub', 'fdiv', 'fsubr', 'fdivr') and not m:      # st(i),st  o  st,st(i)
            r = [int(re.sub(r'\D', '', x) or 0) for x in (o if len(o) == 2 else ['st'] + o)]; x, y = self.st(r[0]), self.st(r[1]); b = mn.rstrip('r') if mn[-1] == 'r' else mn
            return '%s=%s;' % (x, k[b] % ((y, x) if mn != b else (x, y)))
        if mn in ('fsubp', 'fdivp', 'fsubrp', 'fdivrp'):
            x, y = self.st(si or 1), self.st(); b = mn[:4]; return '%s=%s;' % (x, k[b] % ((y, x) if mn[4] == 'r' else (x, y)))
        if mn in ('fldpi', 'fldln2', 'fldl2e'): return '%s=%s;' % (push, {'fldpi': '3.14159265358979323846', 'fldln2': '0.693147180559945309417', 'fldl2e': '1.44269504088896340736'}[mn])
        if mn == 'fild' and m: pass
        if mn == 'frndint': return '%s=x_rint(%s,cw);' % (self.st(), self.st())
        if mn in ('fcomip', 'fucomip', 'fcomi', 'fucomi'):
            r = int(re.sub(r'\D', '', o[-1]) or 0); return '{double a=%s,b=%s;zf=!(a<b||a>b);cf=!(a>=b);pf=a!=a||b!=b;}' % (self.st(), self.st(r))
        if mn in ('fcom', 'fcomp', 'fucom', 'fucomp', 'fcompp', 'fucompp'):
            y = self.mm('F' if m[1] == 32 else 'D', m[2]) if m else self.st(si or 1)
            return '{double a=%s,b=%s;fsw=a!=a||b!=b?0x4500:a<b?0x100:a==b?0x4000:0;}' % (self.st(), y)
        if mn in ('fnstsw', 'fstsw'): return 'eax=(eax&0xffff0000u)|fsw;' if o[0] == 'ax' else 'M16(%s)=(uint16_t)fsw;' % m[2]
        if mn in ('fnclex', 'fclex', 'fninit'): return 'fsw=0;'
        if mn == 'fnstenv': return 'memset((void*)(uintptr_t)(%s),0,28);M32(%s)=0xffff0000u|cw;M32(%s+4u)=0xffff0000u;M32(%s+8u)=~0u;' % ((self.addr(o[0]),) * 4)
        if mn == 'fldenv': return ''
        if mn in ('faddp', 'fmulp'): return '%s=%s;' % (self.st(si or 1), k[mn[:-1]] % (self.st(si or 1), self.st()))
        raise Unimpl(mn)

    def sse(self, mn, o, L):
        X = lambda i: self.op(o[i])
        if not o: raise Unimpl(mn)
        d = X(0); V = self.t.viv is not None; lv = self.xl.get(self.a, 7) if V else 7
        if d[0] == 'x': d = ('x', 128, self.xo.get(self.a, {}).get(int(o[0][3:]), d[2]))
        D = d[2]
        if mn in ('movsd', 'movss', 'movq', 'movd', 'movlpd', 'movlps'):
            n = {'movsd': 'd', 'movss': 'f', 'movq': 'q', 'movd': 'u', 'movlpd': 'd', 'movlps': 'd'}[mn]
            s = X(1)
            if d[0] == 'x':
                fld = {'d': 'q', 'q': 'q', 'f': 'u', 'u': 'u'}[n]; e = '%s.%s[0]=%s;' % (D, fld, self.xs(o[1], fld))
                if mn in ('movlpd', 'movlps') or (s[0] == 'x' and mn != 'movq'): return e
                if V: return e + ('%s.u[1]=0;' % D if fld == 'u' and lv & 2 else '') + ('%s.q[1]=0;' % D if lv & 4 else '')
                return e + ('%s.q[1]=0;' % D if fld == 'q' else '%s.u[1]=0;%s.q[1]=0;' % (D, D))
            fld = 'q' if n in 'dq' else 'u'
            if fld == 'q' and self.t.viv is not None and s[2] in self.calc and self.mm(64, D)[0] == 'M': return 'SD(%s,%s.d[0]);' % (D, s[2])
            return self.wr(d, '%s.%s[0]' % (s[2], fld), 64 if fld == 'q' else 32)
        if mn == 'movhpd': return '%s.q[1]=M64(%s);' % (D, X(1)[2]) if d[0] == 'x' else 'M64(%s)=%s.q[1];' % (D, X(1)[2])
        if mn in ('movaps', 'movups', 'movapd', 'movupd', 'movdqa', 'movdqu'):
            
            if self.t.viv is None: return '%s=%s;' % (D, self.xv(o[1])) if d[0] == 'x' else 'MX(%s)=%s;' % (D, X(1)[2])
            h = lambda k, v, i: '%s.q[%d]' % (v, i) if k == 'x' else self.mm(64, self.mas(v, 8 * i))
            s = X(1)
            if d[0] == 'x' and not lv & 6: return '%s.u[0]=%s;' % (D, self.lane(o[1], 'u', 0))
            return ''.join('%s=%s;' % (h(d[0], D, i), h(s[0], s[2], i)) for i in ((0, 1) if lv & 4 or d[0] != 'x' else (0,)))
        A = {'add': '+', 'sub': '-', 'mul': '*', 'div': '/'}
        m = re.fullmatch(r'(add|sub|mul|div|min|max|sqrt)(ss|sd|ps|pd)', mn)
        if m:
            q, t = m.groups(); f = 'f' if t[1] == 's' else 'd'; cnt = 1 if t[0] == 's' else 4 if f == 'f' else 2
            if cnt == 1: ex = [('%s.%s[0]' % (D, f), self.xs(o[1], f))]; pre = ''
            elif V: pre = ''; ex = [('%s.%s[%d]' % (D, f, i), self.lane(o[1], f, i)) for i in range(cnt) if lv & ((1, 2, 4, 4) if f == 'f' else (3, 4))[i]]
            else: pre = '{xmm_t s_=%s;' % self.xv(o[1]); ex = [('%s.%s[%d]' % (D, f, i), 's_.%s[%d]' % (f, i)) for i in range(cnt)]
            r = ''
            for x, y in ex:
                if q in A: r += '%s=%s%s%s;' % (x, x, A[q], y)
                elif q == 'sqrt': r += '%s=__builtin_sqrt%s(%s);' % (x, 'f' if f == 'f' else '', y)
                else: r += '{%s v_=%s;%s=%s%sv_?%s:v_;}' % ('float' if f == 'f' else 'double', y, x, x, '<' if q == 'min' else '>', x)
            return pre + r + ('}' if pre else '')
        if mn in ('comisd', 'ucomisd', 'comiss', 'ucomiss'):
            f = mn[-1] == 'd' and 'd' or 'f'; e = '{%s a=%s,b=%s;(void)a;(void)b;' % ('double' if f == 'd' else 'float', self.xs(o[0], f), self.xs(o[1], f))
            if 'zf' in L: e += 'zf=!__builtin_islessgreater(a,b);'
            if 'cf' in L: e += 'cf=!__builtin_isgreaterequal(a,b);'
            if 'pf' in L: e += 'pf=__builtin_isunordered(a,b);'
            if 'sf' in L: e += 'sf=0;'
            if 'of' in L: e += 'of=0;'
            if 'lf' in L: e += 'lf=0;'
            if self.nx in self.lah: e += 'qf=a==b;'
            return e + '}'
        W = {'xorps': '^', 'xorpd': '^', 'pxor': '^', 'andps': '&', 'andpd': '&', 'pand': '&', 'orps': '|', 'orpd': '|', 'por': '|'}
        if mn in W:
            if V:
                L_ = [('u', 0)] if not lv & 6 else [('q', 0)] if not lv & 4 else [('q', 0), ('q', 1)]
                return ''.join('%s.%s[%d]%s;' % (D, f, i, '=0' if W[mn] == '^' and o[0] == o[1] else '%s=%s' % (W[mn], self.lane(o[1], f, i))) for f, i in L_)
            if W[mn] == '^' and o[0] == o[1]: return '%s.q[0]=0;%s.q[1]=0;' % (D, D)
            return '{xmm_t s_=%s;%s}' % (self.xv(o[1]), ''.join('%s.q[%d]%s=s_.q[%d];' % (D, i, W[mn], i) for i in (0, 1)))
        if mn in ('andnps', 'andnpd', 'pandn') and V: return ''.join('%s.%s[%d]=~%s.%s[%d]&%s;' % (D, f, i, D, f, i, self.lane(o[1], f, i)) for f, i in ([('u', 0)] if not lv & 6 else [('q', 0)] if not lv & 4 else [('q', 0), ('q', 1)]))
        if mn in ('andnps', 'andnpd', 'pandn'): return '{xmm_t s_=%s;%s}' % (self.xv(o[1]), ''.join('%s.q[%d]=~%s.q[%d]&s_.q[%d];' % (D, i, D, i, i) for i in (0, 1)))
        if mn == 'cvtsd2ss': return '%s.f[0]=(float)%s;' % (D, self.xs(o[1], 'd'))
        if mn == 'cvtss2sd': return '%s.d[0]=(double)%s;' % (D, self.xs(o[1], 'f'))
        if V and not lv & 4 and mn in ('cvtps2pd', 'cvtdq2pd'): return '%s.d[0]=(double)%s%s;' % (D, '' if mn == 'cvtps2pd' else '(int32_t)', self.lane(o[1], 'f' if mn == 'cvtps2pd' else 'u', 0))
        if V and mn == 'cvtdq2ps': return ''.join('%s.f[%d]=(float)(int32_t)%s;' % (D, i, self.lane(o[1], 'u', i)) for i in range(4) if lv & (1, 2, 4, 4)[i])
        if V and mn == 'cvtpd2ps' and not lv & 6: return '%s.f[0]=(float)%s;' % (D, self.lane(o[1], 'd', 0))
        if mn in ('cvtps2pd',): return '{float a_=%s,b_=%s;%s.d[0]=a_;%s.d[1]=b_;}' % ((D, D)[:0] + self.pair(o[1], 'f') + (D, D))
        if mn == 'cvtdq2pd': return '{int32_t a_=(int32_t)%s,b_=(int32_t)%s;%s.d[0]=a_;%s.d[1]=b_;}' % (self.pair(o[1], 'u') + (D, D))
        if mn == 'cvtdq2ps': return '{xmm_t s_=%s;%s}' % (self.xv(o[1]), ''.join('%s.f[%d]=(float)(int32_t)s_.u[%d];' % (D, i, i) for i in range(4)))
        if mn == 'cvtpd2ps': return '{xmm_t s_=%s;%s.f[0]=(float)s_.d[0];%s.f[1]=(float)s_.d[1];%s.q[1]=0;}' % (self.xv(o[1]), D, D, D)
        if mn in ('cvtsi2sd', 'cvtsi2ss'): return '%s.%s[0]=(%s)(int32_t)%s;' % (D, 'd' if mn[-1] == 'd' else 'f', 'double' if mn[-1] == 'd' else 'float', self.rd(X(1), 32))
        if mn in ('cvttsd2si', 'cvttss2si'): return self.wr(d, 'x_t32%s(%%s)' % ('' if mn == 'cvttsd2si' else 'f') % self.xs(o[1], 'd' if mn == 'cvttsd2si' else 'f'))
        if mn in ('cvtsd2si', 'cvtss2si'): return self.wr(d, 'x_r32%s(%%s)' % ('' if mn == 'cvtsd2si' else 'f') % self.xs(o[1], 'd' if mn == 'cvtsd2si' else 'f'))
        m = re.fullmatch(r'cmp(eq|lt|le|unord|neq|nlt|nle|ord)(sd|ss|pd|ps)', mn)
        if m:
            c, t = m.groups(); f = 'd' if t[1] == 'd' else 'f'; cnt = 1 if t[0] == 's' else 2 if f == 'd' else 4
            C = {'eq': 'a==b', 'lt': 'a<b', 'le': 'a<=b', 'neq': '!(a==b)', 'nlt': '!(a<b)', 'nle': '!(a<=b)', 'unord': '(a!=a||b!=b)', 'ord': '(a==a&&b==b)'}[c]
            I = 'q' if f == 'd' else 'u'; T = 'double' if f == 'd' else 'float'
            if cnt == 1: return '{%s a=%s.%s[0],b=%s;%s.%s[0]=(%s)?~(uint%d_t)0:0;}' % (T, D, f, self.xs(o[1], f), D, I, C, 64 if f == 'd' else 32)
            return '{xmm_t s_=%s;%s}' % (self.xv(o[1]), ''.join('{%s a=%s.%s[%d],b=s_.%s[%d];%s.%s[%d]=(%s)?~(uint%d_t)0:0;}' % (T, D, f, i, f, i, D, I, i, C, 64 if f == 'd' else 32) for i in range(cnt)))
        two = {'unpcklpd': ('q', [('d', 0), ('s', 0)]), 'unpckhpd': ('q', [('d', 1), ('s', 1)]), 'punpcklqdq': ('q', [('d', 0), ('s', 0)]),
               'unpcklps': ('u', [('d', 0), ('s', 0), ('d', 1), ('s', 1)]), 'punpckldq': ('u', [('d', 0), ('s', 0), ('d', 1), ('s', 1)]),
               'unpckhps': ('u', [('d', 2), ('s', 2), ('d', 3), ('s', 3)]), 'movlhps': ('q', [('d', 0), ('s', 0)]), 'movhlps': ('q', [('s', 1), ('d', 1)])}
        if mn in two:
            f, P = two[mn]
            if V:
                k = [i for i in range(len(P)) if lv & ((3, 4) if f == 'q' else (1, 2, 4, 4))[i]]; T = 'uint%d_t' % (64 if f == 'q' else 32)
                return '{%s%s}' % (''.join('%s v%d=%s;' % (T, i, '%s.%s[%d]' % (D, f, P[i][1]) if P[i][0] == 'd' else self.lane(o[1], f, P[i][1])) for i in k), ''.join('%s.%s[%d]=v%d;' % (D, f, i, i) for i in k))
            return '{xmm_t s_=%s,d_=%s;%s}' % (self.xv(o[1]), D, ''.join('%s.%s[%d]=%s_.%s[%d];' % (D, f, i, w, f, j) for i, (w, j) in enumerate(P)))
        if mn in ('pshufd', 'shufps', 'shufpd'):
            k = num(o[2])
            if mn == 'shufpd': P = [('d', k & 1), ('s', k >> 1 & 1)]; f = 'q'
            else: P = [('s' if mn == 'pshufd' or i > 1 else 'd', k >> 2 * i & 3) for i in range(4)]; f = 'u'
            return '{xmm_t s_=%s,d_=%s;(void)d_;%s}' % (self.xv(o[1]), D, ''.join('%s.%s[%d]=%s_.%s[%d];' % (D, f, i, w, f, j) for i, (w, j) in enumerate(P)))
        P8 = {'paddb': (8, 'a+b'), 'paddw': (16, 'a+b'), 'psubb': (8, 'a-b'), 'psubw': (16, 'a-b'), 'pcmpeqb': (8, 'a==b?~0:0'), 'pcmpeqw': (16, 'a==b?~0:0'), 'pcmpeqd': (32, 'a==b?~0u:0'),
              'pcmpgtd': (32, '(int32_t)a>(int32_t)b?~0u:0'), 'pcmpgtw': (16, '(int16_t)a>(int16_t)b?~0:0'), 'pcmpgtb': (8, '(int8_t)a>(int8_t)b?~0:0'), 'pminsd': (32, '(int32_t)a<(int32_t)b?a:b'), 'pmaxsd': (32, '(int32_t)a>(int32_t)b?a:b'),
              'pminud': (32, 'a<b?a:b'), 'pmaxud': (32, 'a>b?a:b'), 'pminub': (8, 'a<b?a:b'), 'pmaxub': (8, 'a>b?a:b'), 'pmaxuw': (16, 'a>b?a:b'), 'pminuw': (16, 'a<b?a:b'), 'pmaxsw': (16, '(int16_t)a>(int16_t)b?a:b'), 'pminsw': (16, '(int16_t)a<(int16_t)b?a:b'),
              'pmulld': (32, 'a*b'), 'pmullw': (16, 'a*b')}
        if mn in P8:
            n, e = P8[mn]; U = 'uint%d_t' % n
            return '{xmm_t s_=%s;for(int i=0;i<%d;i++){%s a=((%s*)&%s)[i],b=((%s*)&s_)[i];((%s*)&%s)[i]=(%s)(%s);}}' % (self.xv(o[1]), 128 // n, U, 'x' + U, D, 'x' + U, 'x' + U, D, U, e)
        m = re.fullmatch(r'ps(ll|rl|ra)(w|d|q)', mn)
        if m and not (m.group(2) == 'q' and not o[1].startswith('xmm')):
            k, w = m.groups(); n = {'w': 16, 'd': 32, 'q': 64}[w]; U = 'uint%d_t' % n; c = '%s.q[0]' % X(1)[2] if X(1)[0] == 'x' else '%d' % num(o[1])
            e = {'ll': 'c>%d?0:(%s)(a<<c)' % (n - 1, U), 'rl': 'c>%d?0:(%s)(a>>c)' % (n - 1, U), 'ra': '(%s)((int%d_t)a>>(c>%d?%d:c))' % (U, n, n - 1, n - 1)}[k]
            return '{uint64_t c=%s;for(int i=0;i<%d;i++){%s a=((x%s*)&%s)[i];((x%s*)&%s)[i]=%s;}}' % (c, 128 // n, U, U, D, U, D, e)
        if mn in ('punpcklbw', 'punpcklwd', 'punpckhbw', 'punpckhwd'):
            n = 8 if mn[-2:] == 'bw' else 16; c = 64 // n; h = c if mn[5] == 'h' else 0
            return '{xmm_t s_=%s,d_=%s;for(int i=0;i<%d;i++){((xuint%d_t*)&%s)[2*i]=((xuint%d_t*)&d_)[i+%d];((xuint%d_t*)&%s)[2*i+1]=((xuint%d_t*)&s_)[i+%d];}}' % (self.xv(o[1]), D, c, n, D, n, h, n, D, n, h)
        if mn in ('pmovsxwd', 'pmovzxwd'):
            return '{uint64_t v_=%s;for(int i=0;i<4;i++)%s.u[i]=(uint32_t)(%s)(v_>>16*i);}' % (self.xs(o[1], 'q'), D, 'int16_t' if mn[4] == 's' else 'uint16_t')
        if mn in ('pshuflw', 'pshufhw'):
            k = num(o[2]); h = 4 if mn == 'pshufhw' else 0
            return '{xmm_t s_=%s;%s=s_;%s}' % (self.xv(o[1]), D, ''.join('((xuint16_t*)&%s)[%d]=((xuint16_t*)&s_)[%d];' % (D, h + i, h + (k >> 2 * i & 3)) for i in range(4)))
        if mn == 'pmuludq': return '{xmm_t s_=%s;%s}' % (self.xv(o[1]), ''.join('%s.q[%d]=(uint64_t)%s.u[%d]*s_.u[%d];' % (D, i, D, 2 * i, 2 * i) for i in (0, 1)))
        if mn == 'pmovmskb': return self.wr(d, 'x_mskb(&%s)' % X(1)[2])
        if mn == 'pextrw': return self.wr(d, '(uint32_t)((xuint16_t*)&%s)[%d]' % (X(1)[2], num(o[2]) & 7))
        if mn == 'pinsrw': return '((xuint16_t*)&%s)[%d]=(uint16_t)%s;' % (D, num(o[2]) & 7, self.rd(X(1), 32) if X(1)[0] == 'r' else 'M16(%s)' % X(1)[2])
        if mn in ('psrldq', 'pslldq') and num(o[1]) != 8:
            n = num(o[1]); return ('{xmm_t s_=%s;%s.q[0]=0;%s.q[1]=0;memcpy(%s,%s,%d);}' % (D, D, D, *(('&' + D, '(char*)&s_+%d' % n) if mn == 'psrldq' else ('(char*)&%s+%d' % (D, n), '&s_')), 16 - n))
        if mn in ('psrldq', 'pslldq') and num(o[1]) == 8: return '%s.q[%d]=%s.q[%d];%s.q[%d]=0;' % ((D, 0, D, 1, D, 1) if mn == 'psrldq' else (D, 1, D, 0, D, 0))
        if mn in ('paddd', 'psubd'): return '{xmm_t s_=%s;%s}' % (self.xv(o[1]), ''.join('%s.u[%d]%s=s_.u[%d];' % (D, i, '+' if mn == 'paddd' else '-', i) for i in range(4)))
        if mn in ('paddq', 'psubq'): return '{xmm_t s_=%s;%s}' % (self.xv(o[1]), ''.join('%s.q[%d]%s=s_.q[%d];' % (D, i, '+' if mn == 'paddq' else '-', i) for i in (0, 1)))
        if mn in ('psllq', 'psrlq') and not o[1].startswith('xmm'): return ''.join('%s.q[%d]%s=%d;' % (D, i, '<<' if mn == 'psllq' else '>>', num(o[1])) for i in (0, 1))
        if mn in ('movmskpd',): return self.wr(d, '(uint32_t)((%s.q[0]>>63)|((%s.q[1]>>63)<<1))' % (o[1].replace('xmm', 'x'),) * 2 if False else '(uint32_t)(({0}.q[0]>>63)|(({0}.q[1]>>63)<<1))'.format(X(1)[2]))
        raise Unimpl(mn)

    def mas(self, v, n):
        if not n: return v
        m = re.fullmatch(r'D\(0x([0-9a-f]+)u\)', v)
        if m: return 'D(0x%xu)' % (int(m.group(1), 16) + n)
        m = re.fullmatch(r'(\w+)([+-])0x([0-9a-f]+)u', v)
        if m: k = int(m.group(3), 16) * (1 if m.group(2) == '+' else -1) + n; return m.group(1) + ('' if not k else '%s0x%xu' % ('+' if k > 0 else '-', abs(k)))
        return '%s+0x%xu' % (v, n)

    def pair(self, s, f):
        o = self.op(s)
        if o[0] == 'x': return ('%s.%s[0]' % (o[2], f), '%s.%s[1]' % (o[2], f))
        q = 'MF' if f == 'f' else 'M32'
        return ('%s(%s)' % (q, o[2]), '%s(%s+4u)' % (q, o[2]))

    def prologo(self):
        """muerto: push de entrada que solo guardan un registro de quien llama (aqui vale siempre 0). marco: ebp es la base de la pila"""
        pred = collections.Counter(t for s in self.succ.values() for t in s); self.varios = {t for t, n in pred.items() if n > 1}; self.muerto = set(); w = set(); a = self.va; viv = (self.t.viv or {}).get(self.va, ())
        E = [(m, o) for m, o, n in self.ins.values() if m not in ('push', 'cmp', 'test', 'call') and re.match(r'(ebp|bp)\b', o)]
        self.marco = any(m == 'mov' and o.replace(' ', '') == 'ebp,esp' for m, o in E) and all(m == 'pop' or m == 'mov' and o.replace(' ', '') == 'ebp,esp' for m, o in E) and not any(m == 'xchg' and 'ebp' in o for m, o, n in self.ins.values())
        if self.t.viv is None or self.va >= CRT0: self.marco = False; return
        while a in self.ins and not (a != self.va and pred[a] > 1):
            mn, ops, nx = self.ins[a]
            if mn in ('call', 'ret', 'jmp', 'leave') or (a == self.va and pred[a]): break
            if mn == 'push' and ops in ('ebx', 'esi', 'edi', 'ebp') and ops not in w and ops not in viv: self.muerto.add(a)
            elif mn not in ('push', 'cmp', 'test'):
                for x in re.findall(r'\w+', ops):
                    if x in REG: w.add(REG[x][0])
            a = nx

    def anota(self, a):
        """calc: registros xmm cuyo valor acaba de salir de una cuenta con decimales"""
        mn, ops, nx = self.ins[a]; o = self.split(ops)
        if mn == 'call': self.calc = set()
        elif o and re.fullmatch(r'xmm\d', o[0]):
            x = self.xo.get(a, {}).get(int(o[0][3:]), 'x' + o[0][3:])
            if re.fullmatch(r'(add|sub|mul|div|min|max|sqrt)sd|cvt(si2sd|ss2sd|dq2pd|ps2pd)', mn): self.calc.add(x)
            elif mn not in ('comisd', 'ucomisd', 'comiss', 'ucomiss'): self.calc.discard(x)

    def valores(self):
        """da un nombre propio a cada valor que pasa por un registro xmm; xl: partes vivas del destino tras la instruccion"""
        self.xi = {}; self.xo = {}; self.xl = {}
        if self.t.viv is None: return
        T = self.t; K = {}; pred = collections.defaultdict(list)
        xr = lambda v: [int(r[3:]) for r in v if r[0] == 'x']
        for a, (mn, ops, nx) in self.ins.items():
            for t in self.succ[a]: pred[t].append(a)
            if mn in ('lock', 'rep', 'repz', 'repnz', 'nop'): continue
            c = None
            if mn == 'call' and ops.startswith('0x'):
                t = num(ops)
                if t in RTL: c = (None, 0, 0, tuple(xr(RTL[t][1])), 7, tuple(xr(RTL[t][2])))
                elif t in INL: c = (None, 0, 0, (0,) if 'x0' in INL[t] else (), 3, ())
                else: c = (None, 0, 0, tuple(xr(T.viv.get(t, ()))), 7, tuple(xr(T.dev.get(t, ()))))
            elif mn == 'jmp' and ops.startswith('0x') and num(ops) in T.entries and num(ops) != self.va: c = (None, 0, 0, tuple(xr(T.viv.get(num(ops), ()))), 7, ())
            elif mn == 'ret': c = (None, 0, 0, tuple(xr(T.dev.get(self.va, ()))), 7, ())
            elif 'xmm' in ops:
                c = xclase(mn, self.split(ops))
                if c: c = c[:3] + (c[3] if isinstance(c[3], tuple) else () if c[3] is None else (c[3],), c[4], ())
            if c and (c[0] is not None or c[3] or c[5]): K[a] = c
        ent = xr(T.viv.get(self.va, ()))
        if not K and not ent: return
        def paso(a, out):
            c = K.get(a)
            if c is None: return out
            d, w, rd, ss, rs, df = c; n = out
            for q in df: n &= ~(7 << 3 * q)
            if d is not None:
                l = out >> 3 * d & 7; n &= ~(w << 3 * d); l &= w
                n |= (XF[rd](l) if isinstance(rd, str) else rd) << 3 * d
            else: l = 7
            for q in ss:
                if q is not None: n |= (XF[rs](l) if isinstance(rs, str) else rs) << 3 * q
            return n
        inn = dict.fromkeys(self.ins, 0); W = collections.deque(a for a in reversed(self.order) if a in K); en = set(W)
        while W:
            a = W.popleft(); en.discard(a); o = 0
            for t in self.succ[a]: o |= inn[t]
            n = paso(a, o)
            if n != inn[a]:
                inn[a] = n
                for q in pred[a]:
                    if q not in en: en.add(q); W.append(q)
        P = {}
        def raiz(x):
            while P.setdefault(x, x) != x: P[x] = P[P[x]]; x = P[x]
            return x
        sal = {}
        for a in self.ins:
            o = 0
            for t in self.succ[a]: o |= inn[t]
            c = K.get(a); S = {}
            for q in range(8):
                if o >> 3 * q & 7 or c and (q == c[0] or q in c[5]):
                    if c and q == c[0]:
                        l = o >> 3 * q & 7; self.xl[a] = l; lee = c[2] != 0 or l & ~c[1]
                        S[q] = ('i', a, q) if lee else ('o', a, q)
                    elif c and q in c[5]: S[q] = ('o', a, q)
                    else: S[q] = ('i', a, q)
            sal[a] = S
        for a in self.ins:
            for t in self.succ[a]:
                for q in range(8):
                    if inn[t] >> 3 * q & 7: P[raiz(sal[a][q])] = raiz(('i', t, q))
        nom = {}; cta = collections.Counter()
        def nombre(x, q):
            k = raiz(x)
            if k not in nom: nom[k] = 'x%d' % q if not cta[q] else 'x%d_%d' % (q, cta[q]); cta[q] += 1
            return nom[k]
        for q in ent: nombre(('i', self.va, q), q)
        for a in self.order:
            c = K.get(a)
            if not c: continue
            I = {}; O = {}
            for q in c[3]:
                if q is not None: I[q] = nombre(('i', a, q), q)
            if c[0] is not None: O[c[0]] = nombre(sal[a][c[0]], c[0])
            for q in c[5]: O[q] = nombre(sal[a][q], q)
            self.xi[a] = I; self.xo[a] = O

    def lane(self, s, f, i):
        """parte i (de tipo f) de una fuente xmm o de memoria de 128 bits"""
        o = self.op(s)
        if o[0] == 'x': return '%s.%s[%d]' % (o[2], f, i)
        return self.mm({'f': 'F', 'd': 'D', 'q': 64, 'u': 32}[f], self.mas(o[2], i * (4 if f in 'fu' else 8)))

    def trampa(self, a, w): self.trampas.append((a, w)); return 'x_trap(0x%xu);/* %s */' % (a, w)

    def code(self):
        self.trampas = []
        if self.va in PROPIA: return 'uint64_t F_%x(uint32_t esp,uint32_t ecx,uint32_t edx){%s}\n' % (self.va, PROPIA[self.va])
        self.liveness(); self.depth(); self.prologo(); self.valores()
        out = ['uint64_t %s_%x(uint32_t esp,uint32_t ecx,uint32_t edx){ /* %s */' % ('O' if self.va in GANCHO or self.va in NATIVA else 'F', self.va, self.t.name.get(self.va, '')),
               'uint32_t eax=0,ebx=0,esi=0,edi=0,ebp=0;uint64_t rr=0;(void)ebx;(void)esi;(void)edi;(void)ebp;(void)rr;CV(0x%xu);' % self.va]
        body = []; nx = None
        if self.order[0] != self.va: nx = self.va      # el cuerpo tiene trozos por delante de la entrada
        self.calc = set()
        for a in self.order:
            if a in self.labels or a in self.varios: self.calc = set()
            if nx is not None and nx != a: body.append('goto L_%x;' % nx); self.labels.add(nx)
            try: c = self.emit(a) if not (self.va >= CRT0 and self.malfp and self.ins[a][0][0] == 'f') else self.trampa(a, 'x87 ' + self.ins[a][0])
            except Unimpl as e:
                if self.t.viv is None or self.va < CRT0: raise
                c = self.trampa(a, str(e))
            body.append((a, c)); s = self.succ[a]; self.anota(a)
            nx = self.ins[a][2] if s and self.ins[a][0] != 'jmp' else None
        txt = '\n'.join('%s%s' % ('L_%x:CV(0x%xu);' % (b[0], b[0]) + TROZO.get(b[0], '') if b[0] in self.labels else '', b[1]) if isinstance(b, tuple) else b for b in body)
        # tablas de datos dentro del codigo (switch de dos niveles de MSVC): se copian al C
        tabs = {}
        def tab(m):
            v = int(m.group(3), 16)
            if not self.t.pe.intext(v) or v not in self.t.relv: return m.group(0)
            tabs[v] = 1; return '%s(%s(uint32_t)(uintptr_t)T_%x)' % (m.group(1), m.group(2), v)
        txt = re.sub(r'\b([MA](?:8|16|32|64|D|F|X))\(((?:\w+(?:\*\d+u?)?\+)*)0x([0-9a-f]+)u\)', tab, txt)
        if self.t.viv is not None and self.t.viv.get(self.va): txt = ''.join('x%s=g_x[%s];' % (r[3:], r[3:]) if r[0] == 'x' else '%s=g_re[%d];' % (r, R32.index(r)) for r in self.t.viv[self.va]) + '\n' + txt
        for v in tabs: out.insert(0, 'static const uint8_t __attribute__((aligned(8))) T_%x[256]={%s};' % (v, ','.join(map(str, self.t.pe.d[self.t.pe.off(v):self.t.pe.off(v) + 256]))))
        used = lambda r: re.search(r'\b%s\b' % r, txt)
        fl = [f for f in sorted(ALLF) if used(f)]
        if fl: out.append('uint32_t %s;' % ','.join(f + '=0' for f in fl))
        if used('qf'): out.append('uint32_t qf=0;')
        if used('fsw'): out.append('uint32_t fsw=0;')
        if used('cw'): out.append('uint16_t cw=0x27f;')
        xs = sorted(set(re.findall(r'\bx[0-7](?:_\d+)?\b', txt)))
        if xs: out.append('xmm_t %s;' % ','.join(x + '={{0}}' for x in xs))
        sts = [x for x in ('st%d' % i for i in range(8)) if used(x)]
        if sts: out.append('double %s;' % ','.join(x + '=0' for x in sts))
        return '\n'.join(out) + '\n' + txt + '\n}\n'


# ---- registros xmm: que partes lee y escribe cada instruccion. Partes: 1 = 32 bits bajos, 2 = los 32 siguientes, 4 = los 64 altos
XF = {'L': lambda l: l, 'A': lambda l: (1 if l & 3 else 0) | (2 if l & 4 else 0), 'B': lambda l: (3 if l & 1 else 0) | (4 if l & 2 else 0),
      'U1': lambda l: (1 if l & 1 else 0) | (2 if l & 4 else 0), 'U2': lambda l: (1 if l & 2 else 0) | (2 if l & 4 else 0), 'P1': lambda l: l & 3, 'P2': lambda l: 3 if l & 4 else 0}


def xclase(mn, o):
    """(destino xmm o None, partes que escribe, lee del destino, fuente xmm o None, lee de la fuente); lo leido: numero fijo o clave de XF"""
    X = lambda k: int(o[k][3:]) if k < len(o) and re.fullmatch(r'xmm\d', o[k]) else None
    d, s = X(0), X(1)
    if d is None and s is None: return None
    if d is None: return None, 0, 0, s, {'movd': 1, 'movss': 1, 'movsd': 3, 'movq': 3, 'movlpd': 3, 'movlps': 3, 'cvttss2si': 1, 'cvtss2si': 1, 'cvttsd2si': 3, 'cvtsd2si': 3}.get(mn, 7)
    if mn in ('movsd', 'movss', 'movq', 'movd', 'movlpd', 'movlps'):
        if s is None or mn == 'movq': return d, 3 if mn in ('movlpd', 'movlps') else 7, 0, s, 3
        k = 1 if mn == 'movss' else 3; return d, k, 0, s, k
    if mn in ('movaps', 'movups', 'movapd', 'movupd', 'movdqa', 'movdqu'): return d, 7, 0, s, 'L'
    m = re.fullmatch(r'(add|sub|mul|div|min|max|sqrt)(ss|sd|ps|pd)', mn)
    if m: k = {'ss': 1, 'sd': 3}.get(m.group(2), 'L'); w = 7 if k == 'L' else k; return d, w, 0 if m.group(1) == 'sqrt' else k, s, k
    if mn in ('comisd', 'ucomisd'): return None, 0, 0, (d, s), 3
    if mn in ('comiss', 'ucomiss'): return None, 0, 0, (d, s), 1
    if mn in ('xorps', 'xorpd', 'pxor') and d == s: return d, 7, 0, None, 0
    if mn in ('xorps', 'xorpd', 'pxor', 'andps', 'andpd', 'pand', 'orps', 'orpd', 'por', 'andnps', 'andnpd', 'pandn'): return d, 7, 'L', s, 'L'
    if mn == 'cvtss2sd': return d, 3, 0, s, 1
    if mn == 'cvtsd2ss': return d, 1, 0, s, 3
    if mn == 'cvtsi2sd': return d, 3, 0, None, 0
    if mn == 'cvtsi2ss': return d, 1, 0, None, 0
    if mn in ('cvtdq2pd', 'cvtps2pd'): return d, 7, 0, s, 'A'
    if mn == 'cvtpd2ps': return d, 7, 0, s, 'B'
    if mn == 'cvtdq2ps': return d, 7, 0, s, 'L'
    m = re.fullmatch(r'cmp(eq|lt|le|unord|neq|nlt|nle|ord)(sd|ss)', mn)
    if m: k = 3 if m.group(2) == 'sd' else 1; return d, k, k, s, k
    if mn in ('unpcklps', 'punpckldq'): return d, 7, 'U1', s, 'U2'
    if mn in ('unpcklpd', 'punpcklqdq', 'movlhps'): return d, 7, 'P1', s, 'P2'
    if mn == 'pshufd': return d, 7, 0, s, 7
    return d, 7, 7, s, 7


def reads_first(fn, reg):
    """la funcion lee ese registro antes de escribirlo (recorrido lineal de la entrada)"""
    a = fn.va
    for _ in range(12):
        mn, ops, nx = fn.ins[a]; o = fn.split(ops)
        if o:
            if mn.startswith(('mov', 'lea', 'cvt')) and o[0] == reg and not any(reg in x for x in o[1:]): return False
            if mn in ('xor', 'xorps', 'pxor') and o[0] == o[-1] == reg: return False
            if any(re.search(r'\b%s\b' % reg, x) for x in o) and mn not in ('push', 'pop'): return True
        if mn in ('ret', 'call', 'jmp'): return False
        a = nx
    return False


def main():
    folder, outdir = sys.argv[1:3]; args = sys.argv[3:]; hooks = None
    # --motor ARCHIVO: traduce tambien las funciones del motor alcanzables; ARCHIVO (motor_falso.h) nombra las que se sustituyen
    if args[0] == '--motor': hooks = set(int(x, 16) for x in re.findall(r'\{0x(1[0-9a-f]{6}),', open(args[1]).read())); args = args[2:]
    pats = [re.compile(p) for p in args]
    os.makedirs(outdir, exist_ok=True); tr = Tr(folder); tr.done = {}; tr.xabi = set(); tr.chkstk = set()
    glo, ghi = min(tr.gml.values()), max(tr.gml.values())
    work = [v for k, v in sorted(tr.gml.items()) if any(p.fullmatch(k) for p in pats)]; root = len(work)
    fns = {}; ext = collections.Counter(); bad = {}
    # las funciones gml y los auxiliares en linea que viven dentro del bloque gml se traducen; el motor queda fuera (X_)
    while work:
        va = work.pop()
        if va in fns or va in bad: continue
        try: fns[va] = Fn(tr, va)
        except Unimpl as e: bad[va] = str(e); continue
        for t in fns[va].calls:
            tr.entries.add(t)
            if (t < ghi + 0x100 and t not in tr.name) or (hooks is not None and ghi < t < CRT0 and t not in hooks): work.append(t)
            elif t not in fns and t not in work: ext[t] += 1
    # un salto directo a una entrada descubierta despues es una llamada final: rehacer esas funciones
    for va, f in list(fns.items()):
        if any(t in tr.entries and t != va and f.ins[a][0] == 'jmp' for a, s in f.succ.items() for t in s if a not in f.sw): fns[va] = Fn(tr, va)
    for t in set(x for f in fns.values() for x in f.calls):
        if t in fns: g = fns[t]
        else:
            try: g = Fn(tr, t)
            except Unimpl: continue
        if reads_first(g, 'xmm0') or t in XRET: tr.xabi.add(t)
        if reads_first(g, 'eax') and any(m == 'xchg' and 'esp' in o for m, o, _ in g.ins.values()): tr.chkstk.add(t)
    while True:
        tr.done = {v: 1 for v in fns}; again = False; code = {}
        for va, f in fns.items():
            try: code[va] = f.code()
            except Unimpl as e: bad[va] = str(e); del fns[va]; again = True; break
        if not again: break
    ni = sum(len(f.ins) for f in fns.values()); X = sorted(set(t for f in fns.values() for t in f.calls if t not in fns))
    with open(outdir + '/protos.h', 'w') as h:
        h.write('#include "x86rt.h"\n')
        for v in sorted(fns): h.write('uint64_t F_%x(uint32_t,uint32_t,uint32_t);\n' % v)
        for v in X: h.write('uint64_t X_%x(uint32_t,uint32_t,uint32_t);\n' % v)
    # archivos de tamano parecido, para compilar en paralelo
    bins = [[0, []] for _ in range(24)]
    for va in sorted(fns, key=lambda v: -len(fns[v].ins)): b = min(bins); b[0] += len(fns[va].ins); b[1].append(va)
    for f in glob.glob(outdir + '/t*.c'): os.remove(f)
    for i, (n, vs) in enumerate(bins):
        if vs:
            with open(outdir + '/t%02d.c' % i, 'w') as h: h.write('#include "protos.h"\n' + '\n'.join(code[v] for v in sorted(vs)))
    with open(outdir + '/tabla.c', 'w') as h:
        h.write('#include "protos.h"\nconst x_ent x_tab[]={\n' + ''.join('{0x%xu,F_%x,"%s"},\n' % (v, v, tr.name.get(v, '')) for v in sorted(fns)) + '};\nconst int x_ntab=%d;\n' % len(fns))
    with open(outdir + '/externas.c', 'w') as h:
        h.write('#include "protos.h"\n' + ''.join('uint64_t X_%x(uint32_t s,uint32_t c,uint32_t d){return x_extern(0x%xu,s,c,d);}\n' % (v, v) for v in X))
    ids = set(int(x, 16) for c in code.values() for x in re.findall(r'M32\(D\((0x20[0-9a-f]{5})u\)\)', c))
    d0 = [s for s in tr.pe.secs if s[0] == '.data'][0]
    ids = sorted(x for x in ids if d0[1] <= x < 0x20a0000 and x % 4 == 0 and tr.pe.off(x) and tr.pe.u32(x) in (0, 0xffffffff))
    with open(outdir + '/ids.txt', 'w') as h: h.write('\n'.join('%x' % x for x in ids))
    lo = sum(f.ins[a][2] - a for f in fns.values() for a in f.ins)
    nb = sum(len(f.labels & set(f.ins)) + 1 for f in fns.values())
    open(outdir + '/bloques.txt', 'w').write(str(nb))
    with open(outdir + '/raices.txt', 'w') as h: h.write('\n'.join('%x %s' % (v, tr.name[v]) for v in sorted(fns) if v in tr.name and any(p.fullmatch(tr.name[v]) for p in pats)))
    print('raices %d, traducidas %d funciones, %d instrucciones, %.2f MiB de x86 alcanzable' % (root, len(fns), ni, lo / 2**20))
    print('externas (motor) %d; con xmm0: %s; chkstk: %s' % (len(X), [hex(x) for x in tr.xabi], [hex(x) for x in tr.chkstk]))
    print('sin traducir %d:' % len(bad), collections.Counter(re.sub(r'[0-9a-f]{6,}', '*', b) for b in bad.values()).most_common(20))
    for v, b in list(bad.items())[:20]: print('   %x %s: %s' % (v, tr.name.get(v, ''), b))
    cnt = collections.Counter(n for f in fns.values() for (m, o, _) in f.ins.values() if m == 'call' and o.startswith('0x') for n in [num(o)] if n not in fns)
    print('motor mas llamado:', ' '.join('%x:%d' % x for x in cnt.most_common(70)))


if __name__ == '__main__': main()

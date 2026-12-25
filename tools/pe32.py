"""Lector de un PE de Windows de 32 bits: secciones, relocalizaciones, importaciones y tabla gml_*.
Herramienta propia: no contiene nada del juego."""
import re, struct


class PE32:
    def __init__(self, path):
        d = self.d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        nsec, = struct.unpack_from('<H', d, pe + 6)
        so, = struct.unpack_from('<H', d, pe + 20)
        opt = pe + 24
        assert struct.unpack_from('<H', d, opt)[0] == 0x10b, 'no es un PE de 32 bits'
        self.base, = struct.unpack_from('<I', d, opt + 28)
        self.imgsize, = struct.unpack_from('<I', d, opt + 56)
        self.dirs = [struct.unpack_from('<II', d, opt + 96 + 8 * i) for i in range(16)]
        self.secs = []          # (nombre, va, tam virtual, offset, tam en archivo)
        for i in range(nsec):
            nm, vs, va, rs, ro = struct.unpack_from('<8sIIII', d, opt + so + 40 * i)
            self.secs.append((nm.rstrip(b'\0').decode(), self.base + va, vs, ro, rs))
        t = next(s for s in self.secs if s[0] == '.text')
        self.text = (t[1], t[1] + t[2])

    def off(self, va):
        for n, v, vs, ro, rs in self.secs:
            if v <= va < v + rs:
                return va - v + ro
        return None

    def intext(self, va): return self.text[0] <= va < self.text[1]
    def inimage(self, va): return self.base <= va < self.base + self.imgsize
    def u8(self, va): return self.d[self.off(va)]
    def u32(self, va): return struct.unpack_from('<I', self.d, self.off(va))[0]

    def cstr(self, va, maxlen=200):
        o = self.off(va)
        if o is None: return None
        e = self.d.find(b'\0', o, o + maxlen)
        return self.d[o:e].decode('latin1') if e >= 0 else None

    def relocs(self):
        """direcciones (va) de cada puntero absoluto de 32 bits de la imagen"""
        rva, sz = self.dirs[5]
        o = self.off(self.base + rva); end = o + sz; out = []
        while o < end:
            pg, bs = struct.unpack_from('<II', self.d, o)
            if bs < 8: break
            for e in struct.unpack_from('<%dH' % ((bs - 8) // 2), self.d, o + 8):
                if e >> 12 == 3: out.append(self.base + pg + (e & 0xfff))
            o += bs
        return out

    def imports(self):
        """direccion de la casilla IAT -> 'DLL!funcion'"""
        out = {}; p = self.base + self.dirs[1][0]
        while self.u32(p + 12):
            dll = self.cstr(self.base + self.u32(p + 12))
            names = self.u32(p) or self.u32(p + 16); iat = self.base + self.u32(p + 16); i = 0
            while True:
                t = self.u32(self.base + names + 4 * i)
                if not t: break
                out[iat + 4 * i] = '%s!%s' % (dll, '#%d' % (t & 0xffff) if t >> 31 else self.cstr(self.base + t + 2))
                i += 1
            p += 20
        return out

    def gmltable(self):
        """nombre gml_* -> direccion, de los pares (cadena, funcion) de .data/.rdata"""
        names = {}
        for m in re.finditer(rb'(?<=\0)gml_[\w@$]+(?=\0)', self.d):
            for n, v, vs, ro, rs in self.secs:
                if ro <= m.start() < ro + rs: names[v + m.start() - ro] = m.group().decode()
        out = {}
        for n, v, vs, ro, rs in self.secs:
            if n not in ('.data', '.rdata'): continue
            w = struct.unpack_from('<%dI' % (rs // 4), self.d, ro)
            for i in range(len(w) - 1):
                if w[i] in names and self.intext(w[i + 1]): out[names[w[i]]] = w[i + 1]
        return out

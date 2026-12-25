"""Prueba cada forma de instruccion del codigo gml_* contra el procesador real (WSL, 32 bits).
Uso: fuzz_x86.py CARPETA SALIDA [semillas]. Genera C por formas unicas, lo compila en paralelo y lo ejecuta.
Compara registros, xmm, memoria y los flags definidos por la arquitectura. Deja fuera saltos, llamadas y x87."""
import collections, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from x86c import *

SKIP = re.compile(r'^(j|f|call|ret|int|nop|leave|ud2|hlt|lahf|sahf|enter|iret|in$|out|aa|da|les|lds|push[af]|pop[af]|bound|arpl|xlat|loop|cli|sti|st[cd]|cl[cd]|cmc|lods|cmps|scas|ins|sal|std|data|\(|\.|lock|rep|bnd|addr|cpuid|rdtsc|lea$|notrack|cs|ds|es|ss|gs)')
INV = {'shl': {'of'}, 'shr': {'of'}, 'sar': {'of'}, 'imul': {'zf', 'sf', 'pf'}, 'mul': {'zf', 'sf', 'pf'}}
BIT = {'cf': 1, 'pf': 4, 'zf': 0x40, 'sf': 0x80, 'of': 0x800}


def main():
    folder, out = sys.argv[1:3]; seeds = int(sys.argv[3]) if len(sys.argv) > 3 else 60
    os.makedirs(out, exist_ok=True); tr = Tr(folder); tr.done = {}; tr.xabi = set(); tr.chkstk = set()
    lo, hi = min(tr.gml.values()), max(tr.gml.values()); forms = {}; cnt = collections.Counter()
    for A, O, m in tr.dis.parts:
        for l in m[:].split(b'\n'):
            i = l.find(b':')
            if i < 0: continue
            t = l[i + 1:].decode().strip()
            mn = t.split(None, 1)[0] if t else ''
            if not mn or SKIP.match(mn): continue
            k = re.sub(r'0x[0-9a-f]+', 'N', t); cnt[k] += 1
            if k not in forms:
                a = int(l[:i], 16)
                if lo <= a < hi: forms[k] = a
    fn = Fn.__new__(Fn); fn.t = tr; fn.d = 0; code = []; no = collections.Counter(); n = 0
    for k, a in sorted(forms.items(), key=lambda x: x[1]):
        try:
            txt, nx = tr.dis.get(a)
            while re.match(r'(data16|cs|ds)\s', txt): txt = txt.split(None, 1)[1]
            mn, _, ops = txt.partition(' '); ops = ops.strip()
            fn.ins = {a: (mn, ops, nx)}; fn.succ = {a: []}; fn.sw = {}; fn.fp = {a: 0}; fn.va = a; fn.labels = set()
            D, U = fn.fl(mn, ops); fn.live = {a: frozenset(D) - INV.get(mn, set())}; fn.a, fn.nx = a, nx
            os_ = fn.split(ops); mem = [fn.op(o) for o in os_ if '[' in o]
            if 'fs:' in ops or 'gs:' in ops: continue
            c = fn.emit(a)
        except (Unimpl, KeyError, ValueError, IndexError, TypeError) as e:
            no[(mn, str(e)[:30])] += cnt[k]; continue
        # registros de direccion: base = memoria - resto
        fix = ''
        ms = [re.search(r'\[(.+)\]', o).group(1) for o in os_ if '[' in o]
        used = []
        if ms:
            toks = re.findall(r'([+-]?)([^+-]+)', ms[0]); regs = [t for s, t in toks if t in REG]; idx = [t for s, t in toks if '*' in t]; dsp = sum((-1 if s == '-' else 1) * num(t) for s, t in toks if t not in REG and '*' not in t)
            used = regs + [t.split('*')[0] for t in idx]
            if not regs:
                if idx: continue
            else:
                rest = '+'.join(['s->r[%d]' % R32.index(r) for r in regs[1:]] + ['s->r[%d]*%su' % (R32.index(t.split('*')[0]), t.split('*')[1]) for t in idx if not t.startswith('eiz')]) or '0'
                if any(r == regs[0] for r in used[1:]): continue
                fix = ''.join('s->r[%d]&=0x1f;' % R32.index(r) for r in set(used[1:]) if r != 'eiz') + 's->r[%d]=mem-(uint32_t)(%s)-0x%xu;' % (R32.index(regs[0]), rest, dsp & 0xffffffff)
        if mn in ('div', 'idiv'):
            continue  # el rango valido se prueba aparte, en el banco de funciones
        if 'esp' in used or mn in ('push', 'pop') or 'esp' in ops: fix = fix if 'esp' in used and used[0] == 'esp' else fix + 's->r[4]=mem;'
        else: fix += 's->r[4]=mem;'
        by = ','.join(str(b) for b in tr.pe.d[tr.pe.off(a):tr.pe.off(a) + nx - a]); mask = sum(BIT[f] for f in fn.live[a])
        body = c or ''
        code.append('static void c%d(st*s){LOAD %s SAVE}\nstatic void p%d(st*s,uint32_t mem){%s}\nstatic const uint8_t b%d[]={%s};' % (n, body, n, fix, n, by))
        code.append('/*T*/{c%d,p%d,b%d,sizeof b%d,0x%x,%d,"%s"},' % (n, n, n, n, mask, 1 if mn in ('shl', 'shr', 'sar', 'shld', 'shrd', 'rol', 'ror') else 0, txt)); n += 1
    P = 7; H = HEAD.replace('@SEEDS', str(seeds))
    def run(p):
        T = [x for i in range(p * 2, len(code), P * 2) for x in code[i:i + 2]]; f = '%s/fz%d' % (out, p)
        with open(f + '.c', 'w') as h: h.write(H + '\n'.join(x for x in T if not x.startswith('/*T*/')) + '\nstatic const T_ T[]={\n' + '\n'.join(x[5:] for x in T if x.startswith('/*T*/')) + '};\n' + MAIN)
        r = subprocess.run('gcc -m32 -O1 -msse2 -msse4.1 -mfpmath=sse -ffp-contract=off -fno-strict-aliasing -no-pie -fno-pie -DX_IMAGEN_FIJA -w -I%s %s.c -o %s && timeout 60 %s %s/juego.exe' % (os.path.dirname(os.path.abspath(__file__)), f, f, f, folder), shell=True, capture_output=True, text=True)
        return r.stdout + r.stderr[:1500]
    with ThreadPoolExecutor(P) as ex: R = list(ex.map(run, range(P)))
    tot = [list(map(int, re.search(r'FORMAS (\d+) CASOS (\d+) MAL (\d+)', r).groups())) if 'FORMAS' in r else (print(r[:1500]) or [0, 0, 0]) for r in R]
    print('formas %d, casos %d, formas con fallo %d' % tuple(map(sum, zip(*tot))))
    print('\n'.join(l for r in R for l in r.split('\n') if l.startswith('MAL'))[:5000])
    saltos(out)
    print('sin traducir (incluye datos leidos como codigo):', no.most_common(25))


def saltos(out):
    """las 16 condiciones de salto (tabla CC del traductor) y fild/fistp de 64 y 32 bits contra el procesador"""
    c = ['#include <stdio.h>', '#include <stdint.h>', '#include "x86rt.h"', 'uint32_t g_fs[64],g_esp;double g_st0;xmm_t g_x0;void x_trap(uint32_t v){}', 'int main(){int bad=0,n=0;for(uint32_t f=0;f<32;f++){uint32_t cf=f&1,pf=f>>1&1,zf=f>>2&1,sf=f>>3&1,of=f>>4&1,fl=0x202|cf|pf<<2|zf<<6|sf<<7|of<<11;uint8_t r;']
    for k, e in CC.items():
        c.append('__asm__ volatile("push %%1; popf; set%s %%0":"=q"(r):"r"(fl):"cc","memory");n++;if(r!=!!(%s)){bad++;puts("MAL j%s");}' % (k, e, k))
    c.append('}static const int64_t K[]={0,1,-1,0x7fffffffffffffffLL,(-0x7fffffffffffffffLL-1),1LL<<53,(1LL<<53)+1,(1LL<<53)+3,-(1LL<<53)-1,123456789012345678LL,0x80000000LL,-0x80000001LL};uint64_t s=99;for(int i=0;i<200000;i++){int64_t v=i<12?K[i]:(int64_t)(s=s*6364136223846793005ull+1442695040888963407ull)>>(i%60);double a,b=(double)v;__asm__ volatile("fildll %1; fstpl %0":"=m"(a):"m"(v));n++;if(memcmp(&a,&b,8)){if(!bad++)printf("MAL fild %lld\\n",(long long)v);}}')
    c.append('printf("condiciones y fild: casos %d, mal %d\\n",n,bad);return 0;}')
    open(out + '/cc.c', 'w').write('\n'.join(c))
    r = subprocess.run('gcc -m32 -O1 -msse2 -mfpmath=sse -w -I%s %s/cc.c -o %s/cc -lm && %s/cc | sort | uniq -c | head' % (os.path.dirname(os.path.abspath(__file__)), out, out, out), shell=True, capture_output=True, text=True)
    print(r.stdout + r.stderr[:800])


HEAD = r'''
#include "x86rt.h"
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <setjmp.h>
#include <sys/mman.h>
typedef struct { uint32_t r[8]; uint32_t fl; uint32_t pad[3]; xmm_t x[8]; } st;
typedef struct { void(*c)(st*); void(*p)(st*,uint32_t); const uint8_t*b; int n; uint32_t mask; int sh; const char*s; } T_;
#define SEEDS @SEEDS
uint32_t g_fs[64],g_esp; double g_st0; xmm_t g_x0; uint8_t*g_cov; void x_trap(uint32_t v){}
#define LOAD uint32_t eax=s->r[0],ecx=s->r[1],edx=s->r[2],ebx=s->r[3],esp=s->r[4],ebp=s->r[5],esi=s->r[6],edi=s->r[7];uint32_t cf=s->fl&1,pf=s->fl>>2&1,zf=s->fl>>6&1,sf=s->fl>>7&1,of=s->fl>>11&1;xmm_t x0=s->x[0],x1=s->x[1],x2=s->x[2],x3=s->x[3],x4=s->x[4],x5=s->x[5],x6=s->x[6],x7=s->x[7];
#define SAVE s->r[0]=eax;s->r[1]=ecx;s->r[2]=edx;s->r[3]=ebx;s->r[4]=esp;s->r[5]=ebp;s->r[6]=esi;s->r[7]=edi;s->fl=cf|pf<<2|zf<<6|sf<<7|of<<11;s->x[0]=x0;s->x[1]=x1;s->x[2]=x2;s->x[3]=x3;s->x[4]=x4;s->x[5]=x5;s->x[6]=x6;s->x[7]=x7;
'''
MAIN = r'''
st N __attribute__((aligned(16))); uint32_t hostsp, espfl;
static uint8_t *cd; static uint32_t rs=12345; static uint32_t rn(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
static uint32_t val(void){static const uint32_t K[]={0,1,2,0x7f,0x80,0xff,0x100,0x7fff,0x8000,0xffff,0x7fffffff,0x80000000,0xffffffff,0xfffffffe,31,32,33};uint32_t r=rn();return r%3?rn()>>(rn()%32):K[(r/3)%17];}
static uint32_t fval(int hi){static const double D[]={0,-0.0,1,-1,0.5,1.5,2.5,-2.5,1e10,-1e10,3e9,-3e9,1e300,1e-310,1.0/0,-1.0/0,0.0/0,2147483647.0,-2147483648.0,0.1};static double d;if(!hi){d=rn()%2?D[rn()%20]:(double)(int)rn()/(1+rn()%1000);if(rn()%4==0){float f=(float)d;memcpy(&d,&f,4);memcpy((char*)&d+4,&f,4);}}uint32_t w[2];memcpy(w,&d,8);return w[hi];}
static jmp_buf jb; static void sg(int s){siglongjmp(jb,1);}
static void e8(uint8_t**p,int v){*(*p)++=v;} static void e32(uint8_t**p,uint32_t v){memcpy(*p,&v,4);*p+=4;}
#define A(f) ((uint32_t)&N.f)
static void build(const T_*t){uint8_t*p=cd;int i; e8(&p,0x60);e8(&p,0x9c);e8(&p,0x89);e8(&p,0x25);e32(&p,(uint32_t)&hostsp);
 for(i=0;i<8;i++){e8(&p,0x0f);e8(&p,0x28);e8(&p,5|i<<3);e32(&p,A(x[i]));}
 e8(&p,0xff);e8(&p,0x35);e32(&p,A(fl));e8(&p,0x9d);
 for(i=0;i<8;i++){e8(&p,0x8b);e8(&p,5|i<<3);e32(&p,A(r[i]));}
 memcpy(p,t->b,t->n);p+=t->n;
 for(i=0;i<8;i++){e8(&p,0x89);e8(&p,5|i<<3);e32(&p,A(r[i]));}
 e8(&p,0x8b);e8(&p,0x25);e32(&p,(uint32_t)&hostsp);e8(&p,0x9c);e8(&p,0x8f);e8(&p,5);e32(&p,A(fl));
 for(i=0;i<8;i++){e8(&p,0x0f);e8(&p,0x29);e8(&p,5|i<<3);e32(&p,A(x[i]));}
 e8(&p,0x9d);e8(&p,0x61);e8(&p,0xc3);}
static int same(const uint8_t*a,const uint8_t*b,int n){ /* NaN: basta con que ambos lo sean (el signo de un NaN nuevo no esta garantizado) */
 for(int i=0;i<n;i+=8){double x,y;memcpy(&x,a+i,8);memcpy(&y,b+i,8);if(!memcmp(a+i,b+i,8)||(x!=x&&y!=y))continue;for(int k=0;k<8;k+=4){float f,g;memcpy(&f,a+i+k,4);memcpy(&g,b+i+k,4);if(memcmp(a+i+k,b+i+k,4)&&!(f!=f&&g!=g))return 0;}}return 1;}
int main(int c,char**v){FILE*f=fopen(v[1],"rb");fseek(f,0,2);long n=ftell(f);rewind(f);uint8_t*x=malloc(n);fread(x,1,n,f);uint32_t pe=*(uint32_t*)(x+0x3c),sz=*(uint32_t*)(x+pe+80);
 if(mmap((void*)0x400000,sz,7,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0)!=(void*)0x400000){perror("mmap");return 1;}
 uint8_t*sh=x+pe+24+*(uint16_t*)(x+pe+20);for(int i=0;i<*(uint16_t*)(x+pe+6);i++,sh+=40)memcpy((void*)(0x400000+*(uint32_t*)(sh+12)),x+*(uint32_t*)(sh+20),*(uint32_t*)(sh+16));
 cd=mmap(0,4096,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);static uint8_t mm[512] __attribute__((aligned(16))),m0[512],m1[512];
 stack_t ss={.ss_sp=malloc(65536),.ss_size=65536};sigaltstack(&ss,0);struct sigaction sa={.sa_handler=sg,.sa_flags=SA_ONSTACK|SA_NODEFER};sigaction(SIGSEGV,&sa,0);sigaction(SIGFPE,&sa,0);sigaction(SIGILL,&sa,0);
 int nt=sizeof T/sizeof*T,bad=0;long cas=0;uint16_t cw=0x27f;__asm__("fldcw %0"::"m"(cw));
 for(int t=0;t<nt;t++){int fl=0;build(&T[t]);rs=12345+t*77;for(int s=0;s<SEEDS&&!fl;s++){st a;int i,fp=rn()%2;for(i=0;i<8;i++)a.r[i]=val();a.fl=0x202|(rn()&0x8c5);for(i=0;i<32;i++)a.x[i/4].u[i%4]=fp?fval(i&1):val();
  for(i=0;i<128;i++){uint32_t w=fp?fval(i&1):val();memcpy(m0+i*4,&w,4);}T[t].p(&a,(uint32_t)mm+256);
  st in=a;memcpy(mm,m0,512);N=a;volatile int z1=0,z2=0;if(!sigsetjmp(jb,1))((void(*)(void))cd)();else z1=1;memcpy(m1,mm,512);st r1=N;
  memcpy(mm,m0,512);st b=in;if(!sigsetjmp(jb,1))T[t].c(&b);else z2=1;if(z1||z2){if(z1!=z2){fl=1;printf("MAL %s | excepcion %d/%d\n",T[t].s,z1,z2);}continue;}cas++;
  uint32_t mk=T[t].mask;const char*q=0;for(i=0;i<8;i++)if(r1.r[i]!=b.r[i])q="registro";if((r1.fl^b.fl)&mk)q="flags";if(!same((uint8_t*)r1.x,(uint8_t*)b.x,128))q="xmm";if(!same(m1,mm,512))q="memoria";
  if(q){fl=1;printf("MAL %s | %s | fl %x/%x eax %x->%x/%x\n",T[t].s,q,r1.fl&mk,b.fl&mk,in.r[0],r1.r[0],b.r[0]);}}bad+=fl;}
 printf("FORMAS %d CASOS %ld MAL %d\n",nt,cas,bad);return 0;}
'''
if __name__ == '__main__': main()

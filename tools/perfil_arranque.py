import re,sys,os,bisect,collections,sys
os.chdir(os.path.expanduser('~/flynn'))
b=set()
for i in range(6):
    for l in open(f'dis{i}.txt',errors='replace'):
        m=re.search(r'call\s+0x([0-9a-f]+)$',l)
        if m: b.add(int(m[1],16))
b=sorted(b);h=collections.Counter();ext=collections.Counter();n=0
for l in open('arr/perfil.txt'):
    e,r=[int(x,16) for x in l.split()];n+=1
    if 0x401000<=e<0x1db9000: h[b[bisect.bisect(b,e)-1]]+=1
    else: h['propio']+=1; ext[e]+=1
print('muestras',n,'GML %d'%sum(c for k,c in h.items() if k!='propio' and k<0x1b0b7f0),'motor+CRT %d'%sum(c for k,c in h.items() if k!='propio' and k>=0x1b0b7f0))
for k,c in h.most_common(28): print('%5.1f%% %s'%(100*c/n,k if k=='propio' else '%x'%k))
os.system('addr2line -f -e arr/arranque '+' '.join('%x'%e for e,_ in ext.most_common(400))+' | grep -v : | sort | uniq -c | sort -rn | head -8')
t=collections.Counter()
for l in open('arr/perfil.txt'):
    e,r=[int(x,16) for x in l.split()]; t[(r,'GML' if 0x401000<=e<0x1b0b7f0 else 'motor' if 0x1b0b7f0<=e<0x1db9000 else 'capa')]+=1
for k,c in sorted(t.items()): print('tarea',k,'%.1f%%'%(100*c/n))

"""Junta en build/publico lo que se puede compartir: motor, traductor, convertidor, arte del port y letras libres. Nada del juego.
Uso: python tools/haz_publico.py VERSION. Solo entra lo que esta en git, de una lista cerrada; se niega si ve algo privado o raro."""
import hashlib, os, re, subprocess, sys, zipfile
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); V = sys.argv[1]
LLEVA = re.compile(r'(src|tools|recursos|docs)/|(CONVERTIR\.bat|README\.md|\.gitignore)$')
TIPOS = {'.h', '.c', '.py', '.sh', '.ps1', '.bat', '.png', '.xml', '.txt', '.md', '.ttf', ''}
PRIVADO = re.compile(rb'Users[\\/]+(?!<)[A-Za-z]|/home/[a-z]|192\.168\.\d|\b10\.\d+\.\d+\.\d+|[\w.]+@(?!users\.noreply)[\w]+\.(com|es|net)')
MAGIA = (b'MZ', b'\x7fELF', b'FORM', b'PK\x03\x04', b'SCE\x00', b'OggS')
l = [f for f in subprocess.check_output(['git', '-c', 'core.quotepath=off', 'ls-files', '-z'], cwd=R).decode('utf8').split('\0') if f and LLEVA.match(f)]; mal = []
if subprocess.check_output(['git', 'status', '--porcelain'], cwd=R).strip(): mal.append('hay cambios sin guardar en git')
for f in l:
    b = open(os.path.join(R, f), 'rb').read(); x = os.path.splitext(f)[1] if not f.endswith('.gitignore') else ''
    if x not in TIPOS or len(b) > 700000 or b.startswith(MAGIA): mal.append(f + ': tipo o tamano raro')
    if x in ('.sh', '.py', '.c', '.h') and b'\r\n' in b: mal.append(f + ': saltos de linea de Windows, bash no lo entiende')
    m = None if x in ('.png', '.ttf') or 'recursos/letras/' in f else PRIVADO.search(b)  # las licencias llevan el correo publico de sus autores
    if m: mal.append('%s: dato privado' % f)
if mal: sys.exit('NO se crea:\n' + '\n'.join(mal))
os.makedirs(R + '/build/publico', exist_ok=True); z = R + '/build/publico/FlynnSoCVita-%s-convertidor.zip' % V
with zipfile.ZipFile(z, 'w', zipfile.ZIP_DEFLATED) as o:
    for f in sorted(l):
        b = open(os.path.join(R, f), 'rb').read()
        if f.endswith('.bat'): b = b.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
        o.writestr(zipfile.ZipInfo('FlynnSoCVita/' + f, (2026, 12, 27, 12, 0, 0)), b, zipfile.ZIP_DEFLATED)
print(z, len(l), 'archivos', os.path.getsize(z), 'bytes', hashlib.sha256(open(z, 'rb').read()).hexdigest())

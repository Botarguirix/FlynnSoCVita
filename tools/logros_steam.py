"""Baja de la pagina publica de Steam los logros del juego (nombre, descripcion e imagenes) a work/logros. No se publica nada de esto."""
import re, json, os, sys, urllib.request
ID = 737520; D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'work', 'logros'); os.makedirs(D, exist_ok=True)
def trae(u): return urllib.request.urlopen(urllib.request.Request(u, headers={'User-Agent': 'Mozilla/5.0'}), timeout=40).read()
s = trae('https://steamcommunity.com/stats/%d/achievements/' % ID).decode('utf8')
for _ in range(3): s = s.replace('\\\\', '\\').replace('\\"', '"')
L = []; vistos = set()
for m in re.finditer(r'"api_name":"(\w+)","name":"(.*?)","description":"(.*?)","hidden":(\w+),.*?"icon_achieved":"([0-9a-f]+\.jpg)","icon_unachieved":"([0-9a-f]+\.jpg)"', s):
    if m[1] in vistos: continue
    vistos.add(m[1]); L.append(dict(id=m[1], nombre=m[2], texto=m[3], oculto=m[4] == 'true', si=m[5], no=m[6]))
for a in L:
    for k in ('si', 'no'):
        f = os.path.join(D, a['id'] + '_' + k + '.jpg')
        if not os.path.exists(f): open(f, 'wb').write(trae('https://shared.fastly.steamstatic.com/community_assets/images/apps/%d/%s' % (ID, a[k])))
json.dump(L, open(os.path.join(D, 'logros.json'), 'w', encoding='utf8'), ensure_ascii=False, indent=1); print(len(L), [(a['id'], a['nombre']) for a in L])

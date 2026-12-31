"""Rehace la tabla de biblioteca/AUTORES-LDRAW.md con todos los archivos LDraw de los que salen las mallas:
python -I tools/autores.py <carpeta ldraw> <AUTORES-LDRAW.md>"""
import sys, os, re
L, F = sys.argv[1:3]; B = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'biblioteca')
def busca(n):
    n = n.replace('\\', '/').lower()
    for d in ('parts', 'p'):
        if os.path.exists(f'{L}/{d}/{n}'): return f'{d}/{n}'
V = {}
def ve(n):
    r = busca(n)
    if not r: print('falta', n); return
    if r in V: return
    V[r] = None; d = a = ''; h = []; li = ''; t = open(f'{L}/{r}', encoding='utf8', errors='replace').read().splitlines()
    for i, l in enumerate(t):
        l = l.strip()
        if i == 0: d = l[1:].strip()
        elif l.startswith('0 Author:'): a = l[9:].strip()
        elif l.startswith('0 !LICENSE'): li = l
        elif l.startswith('0 !HISTORY'):
            m = re.search(r'[\[{]([^\]}]+)[\]}]', l)
            if m: h.append(m[1])
        elif l[:2] == '1 ': ve(l.split(None, 14)[14])
    V[r] = d, a, h, li
P = set()
for f in ('ldraw.tsv', 'auto.tsv'):
    for l in open(f'{B}/{f}', encoding='utf8'):
        c = l.rstrip('\n').split('\t')
        if l[0] != '#' and len(c) > 1 and c[1] and c[1] != 'blender': P.add(c[1])
for p in sorted(P): ve(p + '.dat')
def fila(r):
    d, a, h, li = V[r]; m = re.search(r'\[([^\]]+)\]', a); yo = m[1] if m else a
    o = sorted({x for x in h if x not in (yo, 'PTadmin', 'LDraw', 'OrionP')}); return f"| {r}{chr(92) + '*' if '2.0' in li and '4.0' in li else ''} | {d.replace('|', chr(92) + '|')} | {a} | {', '.join(o)} |"
t = open(F, encoding='utf8').read().split('\n'); i = next(k for k, l in enumerate(t) if l.startswith('|---')) + 1; j = i
while j < len(t) and t[j].startswith('|'): j += 1
n = [fila(r) for r in sorted(V)]; viejas = set(t[i:j]); print('antes', j - i, 'ahora', len(n), 'filas antiguas que ya no salen igual', len(viejas - set(n)))
for x in sorted(viejas - set(n))[:12]: print(' -', x)
k = {x.split(' | ')[0]: x for x in n}
for x in sorted(viejas - set(n))[:12]: print(' +', k.get(x.split(' | ')[0]))
print('licencias', {v[3] for v in V.values()})
open(F, 'w', encoding='utf8', newline='\n').write('\n'.join(t[:i] + n + t[j:]))

"""Biblioteca de formas de piezas. Cada función modela UNA forma; se registra con su nombre y se
invoca desde elementos.tsv ("placa 2 4", "esc_abajo 2 4 2"...). Así ninguna forma se repite: un
elemento es sólo forma + color, y un set es sólo una lista de elementos.

Unidades LDU (1 stud = 20, placa = 8, ladrillo = 24). Y arriba, base en y=0, X = largo, centrado en X/Z.
`P` (ver hornear.py) ofrece sólidos y conectores."""
from math import cos, sin, pi, radians, sqrt

FORMAS = {}
def forma(nombre):
    def d(f): FORMAS[f.__name__] = (f, nombre); return f
    return d

R = range
def celdas(n): return [(-n * 10 + 10 + 20 * i) for i in R(n)]
def arco(cx, cy, r, a0, a1, n=12):
    return [(cx + r * cos(radians(a0 + (a1 - a0) * i / n)), cy + r * sin(radians(a0 + (a1 - a0) * i / n))) for i in R(n + 1)]
def cruz(r=6, w=1.9):
    return [(w, w), (w, r), (-w, r), (-w, w), (-r, w), (-r, -w), (-w, -w), (-w, -r), (w, -r), (w, -w), (r, -w), (r, w)]
def capsula(largo, r, n=10):  # liftarm: centros de -largo/2 a largo/2
    h = largo / 2
    return arco(h, 0, r, -90, 90, n) + arco(-h, 0, r, 90, 270, n)

# --- ayudas comunes -------------------------------------------------------------------------------
def cuerpo(p, X, Z, h, y0=0, tubos=True, pared=3.6, techo=2.6, anti=True, cx=0, cz=0):
    """Caja hueca con tubos por debajo y sus anti-studs."""
    x, z = X * 10, Z * 10
    b = p.caja(cx - x, cx + x, y0, y0 + h, cz - z, cz + z)
    b = p.restar(b, [p.caja(cx - x + pared, cx + x - pared, y0 - 1, y0 + h - techo, cz - z + pared, cz + z - pared, bis=0)])
    p.pon(b)
    if tubos and X > 1 and Z > 1:
        for i in R(X - 1):
            for j in R(Z - 1):
                p.pon(p.tubo('y', (cx - x + 20 + 20 * i, 0, cz - z + 20 + 20 * j), 8, 6, y0 + .3, y0 + h - techo + .2, 16))
    elif tubos and max(X, Z) > 1:
        for i in R(max(X, Z) - 1):
            a = -max(x, z) + 20 + 20 * i
            p.pon(p.cil('y', (cx + a, 0, cz) if X > 1 else (cx, 0, cz + a), 3.2, y0 + .3, y0 + h - techo + .2, 12))
    if anti: p.antis(X, Z, y0, cx, cz)
    p.col(cx - x, cx + x, y0, y0 + h, cz - z, cz + z)

def studs(p, X, Z, y, hueco=False, cx=0, cz=0):
    for x in celdas(X):
        for z in celdas(Z): p.stud(cx + x, y, cz + z, hueco=hueco)

def agujeros_z(p, sol, xs, y, z0, z1, r=6):
    """Agujeros Technic redondos a lo largo de Z en un sólido."""
    return p.restar(sol, [p.cil('z', (x, y, 0), r + .15, z0 - 1, z1 + 1, 24) for x in xs])

# --- placas, ladrillos, baldosas -------------------------------------------------------------------
@forma('Placa {0}×{1}')
def placa(p, X, Z): cuerpo(p, X, Z, 8); studs(p, X, Z, 8)
@forma('Ladrillo {0}×{1}')
def ladrillo(p, X, Z): cuerpo(p, X, Z, 24); studs(p, X, Z, 24)
@forma('Ladrillo bajo 1×1 stud abierto')
def ladrillo_abierto(p): cuerpo(p, 1, 1, 16); studs(p, 1, 1, 16, True)
@forma('Ladrillo alto 1×2')
def ladrillo_alto(p, h): cuerpo(p, 2, 1, h, tubos=False); studs(p, 2, 1, h, True)
@forma('Baldosa {0}×{1}')
def baldosa(p, X, Z, dec=None):
    cuerpo(p, X, Z, 8)
    if dec == 'DIAL1': _dial(p, 6, ['540', '600', '700', '800'], ['88', '92', '94', '96'], None)
    if dec == 'DIAL2': _dial(p, 4, ['1000', '1400'], ['104', '108'], 'KHZ')
    if dec == 'ROTULO':
        for dy, w in ((0, 2.6),): p.texto('LEGO', 0, 8.06, 0, 24, w, 'y', aire=1.35)
        p.trazo([(-37, -16), (37, -16), (37, 16), (-37, 16), (-37, -16)], .8, 'y', 8.06)
def _dial(p, X, a, b, extra):
    L = X * 20
    p.trazo([(-L / 2 + 3, 0), (L / 2 - 3, 0)], .8, 'y', 8.06)
    for i in R(X * 4):
        x = -L / 2 + 5 + 5 * i; h = 5 if i % 4 == 0 else 2.6
        p.trazo([(x, -1), (x, -1 - h)], .6, 'y', 8.06); p.trazo([(x, 1), (x, 1 + h)], .6, 'y', 8.06)
    for lst, z in ((a, -11.5), (b, 11.5)):
        n = len(lst) + (1 if extra else 0)
        for i, t in enumerate(lst): p.texto(t, -L / 2 + L * (i + .5) / n, 8.06, z, 6, .8, 'y')
        if extra: p.texto('AM' if z < 0 else 'FM', L / 2 - L / n / 2, 8.06, z, 7, 1, 'y')

@forma('Baldosa 1×2 rejilla')
def rejilla(p):
    p.pon(p.caja(-20, 20, 0, 5, -10, 10)); p.antis(2, 1, 0); p.col(-20, 20, 0, 8, -10, 10)
    for z in (-8.7, -3, 3, 8.7): p.pon(p.caja(-20, 20, 4, 8, z - 1.4, z + 1.4, bis=.3))
@forma('Lingote 1×2')
def lingote(p):
    s = p.loft([[(-20, 0, -10), (20, 0, -10), (20, 0, 10), (-20, 0, 10)], [(-16, 8, -6), (16, 8, -6), (16, 8, 6), (-16, 8, 6)]], bis=.5)
    p.pon(p.restar(s, [p.caja(-16.5, 16.5, -1, 4, -6.5, 6.5, bis=0)] + [p.caja(x - 3, x + 3, 7, 9, -3, 3, bis=0) for x in (-10, 10)]))
    p.antis(2, 1, 0); p.col(-18, 18, 0, 8, -8, 8)
@forma('Saltador 1×2 (1 stud)')
def saltador12(p): cuerpo(p, 2, 1, 8); p.stud(0, 8, 0, hueco=True)
@forma('Saltador 2×2 (1 stud)')
def saltador22(p): cuerpo(p, 2, 2, 8); p.stud(0, 8, 0, hueco=True)
@forma('Placa 1×{0} con 2 studs')
def placa_2studs(p, X):
    cuerpo(p, X, 1, 8)
    for x in ((-30, 30) if X == 4 else (-10, 10)): p.stud(x, 8, 0, hueco=X == 3)
@forma('Placa 4×4 con studs en un borde')
def placa_borde44(p): cuerpo(p, 4, 4, 8); studs(p, 4, 1, 8, cz=-30)
@forma('Placa 2×{0} con agujeros')
def placa_agujeros(p, X):
    x = X * 10; xs = [-x + 20 + 20 * i for i in R(X - 1)]
    b = p.restar(p.caja(-x, x, 0, 8, -20, 20), [p.caja(-x + 3.6, x - 3.6, -1, 5, -16.4, 16.4, bis=0)])
    p.pon(p.restar(b, [p.cil('y', (a, 0, 0), 6.15, -1, 9, 24) for a in xs]))
    for a in xs: p.pon(p.tubo('y', (a, 0, 0), 8, 6.15, .3, 6, 20)); p.lin('HOLE', (a, 4, 0), (0, 1, 0), 8)
    p.antis(X, 2, 0); studs(p, X, 2, 8); p.col(-x, x, 0, 8, -20, 20)

def _poligono(p, poly, h, celd, st=True, anti=True, y0=0, hueco=False):
    """Placa/ladrillo de planta arbitraria: poly en (x, z)."""
    s = p.prisma(poly, 'y', y0, y0 + h)
    s = p.restar(s, [p.prisma(p.encoger(poly, 3.6), 'y', y0 - 1, y0 + h - 2.6, bis=0)])
    p.pon(s)
    for x, z in celd:
        if anti: p.anti(x, y0, z)
        if st: p.stud(x, y0 + h, z, hueco=hueco)
ESQ2 = [(-20, -20), (20, -20), (20, 20), (0, 20), (0, 0), (-20, 0)]
@forma('Placa esquina {0}×{0}')
def placa_esquina(p, n): _esq(p, n, 8)
@forma('Ladrillo esquina 2×2')
def ladrillo_esquina(p): _esq(p, 2, 24)
def _esq(p, n, h):
    a = n * 10
    c = [(x, -a + 10) for x in celdas(n)] + [(a - 10, z) for z in celdas(n)[1:]]
    _poligono(p, [(-a, -a), (a, -a), (a, a), (a - 20, a), (a - 20, -a + 20), (-a, -a + 20)], h, c)
    p.col(-a, a, 0, h, -a, -a + 20); p.col(a - 20, a, 0, h, -a + 20, a)
@forma('Placa esquina redonda 3×3')
def placa_esq_redonda33(p):
    pl = [(-30, 30), (-30, -30), (10, -30)] + arco(-10, 10, 40, -60, 30, 12)[0:] + [(30, 30)]
    pl = [(-30, 30), (-30, -30), (0, -30)] + arco(-10, 10, 40, -75, 0, 12) + [(30, 30)]
    c = [(x, z) for x in celdas(3) for z in celdas(3) if not (x == 20 and z == -20)]
    _poligono(p, pl, 8, c); p.col(-30, 14, 0, 8, -28, 30); p.col(14, 29, 0, 8, -8, 30)
MAC = arco(-20, 20, 40, -90, 0, 16) + arco(-20, 20, 20, 0, -90, 10)
def _colmac(p, h, cx=-20, cz=20):
    for a in (-80, -62, -45, -28, -10):
        x, z = cx + 30 * cos(radians(a)), cz + 30 * sin(radians(a)); p.col(x - 6, x + 6, 0, h, z - 6, z + 6)
@forma('Baldosa curva 2×2')
def baldosa_macarron(p, dec=None):
    _poligono(p, MAC, 8, [(-10, -10), (10, 10)], st=False); _colmac(p, 8)
    if dec: p.texto(dec, 1, 8.06, -1, 9, 1.4, 'y', giro=45)
@forma('Ladrillo curvo 2×2')
def ladrillo_macarron(p): _poligono(p, MAC, 24, [(-10, -10), (10, 10)]); _colmac(p, 24)
@forma('Placa curva 3×3')
def placa_curva33(p):
    pl = [(-30, -30)] + arco(-10, 10, 40, -90, 0, 16) + [(30, 30), (10, 30)] + arco(-10, 10, 20, 0, -90, 10) + [(-30, -10)]
    _poligono(p, pl, 8, [(-20, -20), (0, -20), (20, 0), (20, 20)]); _colmac(p, 8, -10, 10)
    p.col(-30, -10, 0, 8, -30, -10); p.col(10, 30, 0, 8, 10, 30)
@forma('Placa en cuña 2×2')
def placa_cuna(p):
    _poligono(p, [(-20, -20), (0, -20), (20, 18), (20, 20), (-20, 20)], 8, [(-10, -10), (-10, 10)]); p.anti(10, 0, 10); p.col(-20, 0, 0, 8, -20, 20); p.col(0, 9, 0, 8, 0, 20)
@forma('Placa 1×{0} con riel')
def placa_riel(p, X):
    cuerpo(p, X, 1, 8); studs(p, X, 1, 8); x = X * 10
    p.pon(p.caja(-x, x, 0, 3.4, 9.5, 19, bis=.3)); p.pon(p.caja(-x, x, 5, 8, 9.5, 19, bis=.3)); p.col(-x, x, 0, 8, 10, 19)

# --- redondas ---------------------------------------------------------------------------------------
def _red11(p, hueco, st=True):
    p.pon(p.torno('y', (0, 0, 0), [(4 if hueco else 0, 5), (4 if hueco else 0, 0), (7.4, 0), (7.4, 2.8), (9.4, 2.8), (9.9, 3.3), (9.9, 7.5), (9.4, 8), (4 if hueco else 0, 8)], 24))
    p.anti(0, 0, 0); p.col(-7, 7, 0, 8, -7, 7)
    p.stud(0, 8, 0, hueco=hueco)
    if hueco: p.lin('BARHOLE', (0, 6, 0), (0, 1, 0), 12)
@forma('Placa redonda 1×1')
def redonda11(p): _red11(p, False)
@forma('Placa redonda 1×1 abierta')
def redonda11_abierta(p): _red11(p, True)
@forma('Baldosa redonda 1×1')
def baldosa_redonda11(p):
    p.pon(p.torno('y', (0, 0, 0), [(0, 5), (6, 5), (6, 0), (9.4, 0), (9.9, .5), (9.9, 7.4), (9.4, 8), (0, 8)], 28)); p.anti(0, 0, 0); p.col(-7, 7, 0, 8, -7, 7)
@forma('Baldosa redonda 1×1 con barra')
def redonda_barra(p):
    p.pon(p.torno('y', (0, 0, 0), [(0, 5), (6, 5), (6, 0), (9.4, 0), (9.9, .5), (9.9, 7.4), (9.4, 8), (4, 8), (4, 15.5), (3.5, 16), (2, 16), (2, 12), (0, 12)], 28))
    p.anti(0, 0, 0); p.lin('BAR', (0, 12, 0), (0, 1, 0), 8); p.col(-7, 7, 0, 8, -7, 7)
@forma('Placa redondeada 1×2')
def placa_redonda12(p):
    s = p.prisma(capsula(20, 9.9), 'y', 0, 8); p.pon(p.restar(s, [p.prisma(capsula(20, 6.3), 'y', -1, 5, bis=0)]))
    p.pon(p.cil('y', (0, 0, 0), 3.2, .3, 6, 12)); p.antis(2, 1, 0); studs(p, 2, 1, 8, True); p.col(-17, 17, 0, 8, -7.5, 7.5); p.col(-10, 10, 0, 8, -10, 10)
def _red22(p, h, muesca=True):
    c = [p.cil('y', (0, 0, 0), 16.4, -1, h - 2.6, 32, bis=0)]
    if muesca: c += [p.caja(-3, 3, -1, 3, -25, 25, bis=0), p.caja(-25, 25, -1, 3, -3, 3, bis=0)]
    s = p.restar(p.cil('y', (0, 0, 0), 19.9, 0, h, 40), c)
    p.antis(2, 2, 0); p.col(-14, 14, 0, h, -14, 14); p.col(-19, 19, 0, h, -5, 5); p.col(-5, 5, 0, h, -19, 19)
    return s
def _ejecentral(p, s, h):
    s = p.restar(s, [p.prisma(cruz(6.2, 2.1), 'y', -1, h + 1, bis=0)]); p.pon(s)
    t = p.restar(p.cil('y', (0, 0, 0), 8, .3, h - 2.4, 20), [p.prisma(cruz(6.2, 2.1), 'y', -1, h, bis=0)]); p.pon(t)
    p.lin('AXHOLE', (0, h / 2, 0), (0, 1, 0), h)
@forma('Placa redonda 2×2 con eje')
def placa_redonda22(p): _ejecentral(p, _red22(p, 8), 8); studs(p, 2, 2, 8)
@forma('Baldosa redonda 2×2 con agujero')
def baldosa_redonda22(p):
    s = p.restar(_red22(p, 8), [p.cil('y', (0, 0, 0), 6.1, -1, 9, 24)]); p.pon(s); p.pon(p.tubo('y', (0, 0, 0), 8, 6.1, .3, 6, 24)); p.lin('HOLE', (0, 4, 0), (0, 1, 0), 8)
@forma('Ladrillo redondo 2×2 estriado')
def ladrillo_redondo22(p):
    n = 24; pl = []
    for i in R(n * 4):
        r = 19.9 if (i % 4) in (0, 1) else 18.4; a = 2 * pi * (i + .5) / (n * 4); pl.append((r * cos(a), r * sin(a)))
    s = p.restar(p.prisma(pl, 'y', 0, 22, bis=0), [p.cil('y', (0, 0, 0), 16, -1, 20, 32, bis=0)])
    t = p.restar(p.cil('y', (0, 0, 0), 19.7, 21.9, 24, 40), [p.prisma(cruz(6.2, 2.1), 'y', 0, 30, bis=0)]); p.pon(s); p.pon(t)
    t = p.restar(p.cil('y', (0, 0, 0), 8, .3, 22, 20), [p.prisma(cruz(6.2, 2.1), 'y', -1, 24, bis=0)]); p.pon(t)
    p.lin('AXHOLE', (0, 12, 0), (0, 1, 0), 24); p.antis(2, 2, 0); studs(p, 2, 2, 24); p.col(-14, 14, 0, 24, -14, 14); p.col(-19, 19, 0, 24, -5, 5); p.col(-5, 5, 0, 24, -19, 19)
@forma('Base convexa 2×2')
def base_barco(p):
    s = p.torno('y', (0, 0, 0), [(0, 0), (6, .3), (12, 1.8), (17, 4.6), (19.9, 7.2), (19.9, 8), (0, 8)], 36)
    p.pon(s); studs(p, 2, 2, 8, True); p.antis(2, 2, 0); p.col(-13, 13, 1, 8, -13, 13)
@forma('Media baldosa redonda 1×2')
def media_baldosa(p):
    pl = [(-20, -10)] + arco(0, -10, 19.9, 180, 0, 24)[1:-1][::1] + [(20, -10)]
    s = p.restar(p.prisma(pl, 'y', 0, 8), [p.prisma(p.encoger(pl, 3.6), 'y', -1, 5, bis=0), p.caja(-3, 3, -1, 3, 5, 12, bis=0)])
    p.pon(s); p.stud(0, 8, 0, hueco=True); p.antis(2, 1, 0); p.col(-17, 17, 0, 8, -10, 0); p.col(-10, 10, 0, 8, 0, 7)
@forma('Cono 1×1')
def cono(p):
    p.pon(p.torno('y', (0, 0, 0), [(4, 24), (4, 14), (0, 14), (0, 5), (6, 5), (6, 0), (8, 0), (8, 2.4), (9.9, 2.4), (9.9, 6), (6.4, 22), (6.4, 23.6), (6, 24)], 28))
    p.anti(0, 0, 0); p.stud(0, 24, 0, hueco=True); p.lin('BARHOLE', (0, 21, 0), (0, 1, 0), 14); p.col(-6, 6, 0, 24, -6, 6)
@forma('Bombilla')
def bombilla(p):
    p.pon(p.torno('y', (0, 0, 0), [(0, 0), (3.6, 0), (4, .4), (4, 8), (7.2, 8.6), (7.2, 16), (6.6, 16.5), (6.6, 17.5), (7.2, 18), (6.6, 22), (4.6, 25), (2.2, 26.2), (0, 26.5)], 28))
    p.lin('BAR', (0, 4, 0), (0, 1, 0), 8); p.col(-5, 5, 8.5, 25, -5, 5)

# --- lateral / escuadras ----------------------------------------------------------------------------
@forma('Ladrillo 1×{0} con studs laterales')
def ladrillo_lateral(p, X):
    cuerpo(p, X, 1, 24); studs(p, X, 1, 24)
    for x in celdas(X): p.stud(x, 14, 10, eje=(0, 0, 1), hueco=True)
@forma('Ladrillo 1×1 faro')
def faro(p):
    s = p.prisma([(-10, 0), (10, 0), (10, 4), (6, 4), (6, 24), (-10, 24)], 'x', -10, 10)
    p.pon(p.restar(s, [p.caja(-6.4, 6.4, -1, 5, -6.4, 4, bis=0), p.caja(-6, 6, 8, 20, -11, -4, bis=0), p.cil('z', (0, 14, 0), 4, -6, 8, 20, bis=0)]))
    p.anti(0, 0, 0); p.anti(0, 14, -10, (0, 0, -1)); p.stud(0, 24, 0); p.stud(0, 14, 6, eje=(0, 0, 1), hueco=True)
    p.lin('BARHOLE', (0, 14, 0), (0, 0, 1), 20); p.col(-10, 10, 0, 24, -10, 6); p.col(-10, 10, 0, 4, 6, 10)
@forma('Ladrillo 1×1 con eje')
def ladrillo_eje(p):
    s = p.restar(p.caja(-10, 10, 0, 24, -10, 10), [p.caja(-6.4, 6.4, -1, 5, -6.4, 6.4, bis=0), p.prisma([(x, y + 14) for x, y in cruz(6.2, 2.1)], 'z', -11, 11, bis=0)])
    p.pon(s); p.anti(0, 0, 0); p.stud(0, 24, 0, hueco=True); p.lin('AXHOLE', (0, 14, 0), (0, 0, 1), 20); p.col(-10, 10, 0, 24, -10, 10)
@forma('Ladrillo 1×1 con asa')
def ladrillo_asa(p):
    cuerpo(p, 1, 1, 24); studs(p, 1, 1, 24); p.pon(p.caja(-3, 3, 9, 16, 9.5, 17, bis=.4)); p.pon(p.cil('y', (0, 0, 18), 4, 0, 21, 16)); p.lin('BAR', (0, 10.5, 18), (0, 1, 0), 21)
def _escuadra(p, X, W, H, arriba):
    cuerpo(p, X, 1, 8, y0=0); studs(p, X, 1, 8)
    w = W * 10; y0, y1 = (0, 20 * H) if arriba else (8 - 20 * H, 8)
    r = 3
    pl = [(-w, y0), (w, y0), (w, y1 - r)] + arco(w - r, y1 - r, r, 0, 90, 4)[1:] + arco(-w + r, y1 - r, r, 90, 180, 4) if arriba else [(-w, y0 + r)] + arco(-w + r, y0 + r, r, 180, 270, 4)[1:] + arco(w - r, y0 + r, r, 270, 360, 4) + [(w, y1), (-w, y1)]
    p.pon(p.prisma(pl, 'z', 10, 14, bis=.4)); p.col(-w, w, y0, y1, 10, 14)
    for x in celdas(W):
        for j in R(H): p.stud(x, (10 + 20 * j) if arriba else (-2 - 20 * j), 14, eje=(0, 0, 1), hueco=True)
@forma('Escuadra 1×{0} – {2}×{1} hacia arriba')
def esc_arriba(p, X, W, H): _escuadra(p, X, W, H, True)
@forma('Escuadra 1×{0} – {2}×{1} hacia abajo')
def esc_abajo(p, X, W, H): _escuadra(p, X, W, H, False)
@forma('Escuadra 1×2 – 2×2 centrada')
def esc_centrada(p):
    cuerpo(p, 2, 1, 8); studs(p, 2, 1, 8)
    s = p.restar(p.caja(-20, 20, -16, 24, -18, -10), [p.caja(-16.4, 16.4, -12.4, 20.4, -19, -12.6, bis=0)]); p.pon(s)
    p.pon(p.tubo('z', (0, 4, 0), 8, 6, -17.7, -12.4, 20))
    for x in (-10, 10):
        for y in (-6, 14): p.anti(x, y, -18, (0, 0, -1))
    p.col(-20, 20, -16, 24, -18, -10)
@forma('Placa 1×2 con escalera')
def placa_escalera(p):
    cuerpo(p, 2, 1, 8); studs(p, 2, 1, 8)
    for x in (-15, 15): p.pon(p.caja(x - 2, x + 2, -38, 1, 6, 12, bis=.4))
    for i in R(4): y = -4 - 10 * i; p.pon(p.caja(-20, 20, y - 2.4, y + 2.4, 10, 17, bis=.6))
    p.pon(p.caja(-20, 20, 0, 8, 9, 17, bis=.6)); p.col(-20, 20, -38, 8, 10, 17); p.col(-17, 17, -38, 0, 6, 10)
@forma('Bloque 2×2 con studs laterales')
def bloque_lateral(p):
    s = p.prisma([(-20, 0), (20, 0), (20, 8), (0, 8), (0, 16), (-20, 16)], 'z', -20, 20)
    p.pon(p.restar(s, [p.caja(-16.4, 16.4, -1, 5, -16.4, 16.4, bis=0)])); p.pon(p.tubo('y', (0, 0, 0), 8, 6, .3, 5.2, 16)); p.antis(2, 2, 0)
    for z in (-10, 10): p.stud(-10, 16, z); p.stud(10, 8, z); p.stud(-20, 10, z, eje=(-1, 0, 0), hueco=True)
    p.col(-20, 20, 0, 8, -20, 20); p.col(-20, 0, 8, 16, -20, 20)

# --- rampas y curvas (perfil en X-Y extruido en Z, o en Z-Y extruido en X) -----------------------------
def _perfil(p, pl, W, huecos=(), col=()):
    s = p.prisma(pl, 'z', -W * 10, W * 10)
    p.pon(p.restar(s, [p.caja(a + 3.6, b - 3.6, y - 1, y + d, -W * 10 + 3.6, W * 10 - 3.6, bis=0) for a, b, y, d in huecos]) if huecos else s)
    for x0, x1, y0, y1 in col: p.col(x0, x1, y0, y1, -W * 10, W * 10)
@forma('Rampa 45° 2×1')
def rampa45(p):
    _perfil(p, [(-20, 0), (20, 0), (20, 24), (0, 24), (-20, 4)], 1, [(-20, 20, 0, 4)], [(0, 20, 0, 24), (-20, 0, 0, 4), (-11, 0, 4, 13)]); p.antis(2, 1, 0); p.stud(10, 24, 0)
@forma('Rampa 30° 1×2')
def rampa30(p):  # sube en +X, larga en Z
    _perfil(p, [(-10, 0), (10, 0), (10, 16), (8.5, 16), (-10, 3)], 2, [(-10, 10, 0, 3)], [(-10, 10, 0, 3), (0, 10, 3, 9)]); p.antis(1, 2, 0)
@forma('Rampa 45° 2×1 recortada')
def rampa_corte(p):
    _perfil(p, [(-20, 16), (0, 16), (0, 0), (20, 0), (20, 4), (0, 24), (-20, 24)], 1, [(0, 20, 0, 3), (-20, 0, 16, 4)], [(-20, 0, 16, 24), (0, 11, 0, 13)]); p.anti(-10, 16, 0); p.anti(10, 0, 0)
@forma('Rampa invertida 2×1 recortada')
def rampa_inv_corte(p):
    _perfil(p, [(-20, 0), (0, 0), (20, 20), (20, 24), (0, 24), (0, 8), (-20, 8)], 1, [(-20, 0, 0, 4)], [(-20, 0, 0, 8), (0, 20, 20, 24), (0, 9, 11, 24)]); p.anti(-10, 0, 0); p.stud(-10, 8, 0); p.stud(10, 24, 0, hueco=True)
@forma('Rampa invertida 33° 3×1')
def rampa_inv33(p):
    _perfil(p, [(-30, 0), (-10, 0), (30, 20), (30, 24), (-30, 24)], 1, [(-30, -10, 0, 18)], [(-30, -10, 0, 24), (-10, 30, 20, 24), (-10, 10, 10, 24)]); p.anti(-20, 0, 0); p.stud(-20, 24, 0); p.stud(0, 24, 0, hueco=True); p.stud(20, 24, 0, hueco=True)
@forma('Rampa invertida 45° 2×{0}')
def rampa_inv45(p, W):
    _perfil(p, [(-20, 0), (0, 0), (20, 20), (20, 24), (-20, 24)], W, [(-20, 0, 0, 18)], [(-20, 0, 0, 24), (0, 20, 20, 24), (0, 9, 11, 24)])
    for z in celdas(W): p.anti(-10, 0, z); p.stud(-10, 24, z); p.stud(10, 24, z, hueco=True)
@forma('Curva 2×{0}')
def curva_corte(p, W):
    c = [(-20 + 40 * t, 16 - 12 * t ** 2.2) for t in [i / 12 for i in R(13)]]
    _perfil(p, [(-20, 8), (0, 8), (0, 0), (20, 0)] + c[::-1], W, [(0, 20, 0, 2), (-20, 0, 8, 4)], [(-20, 0, 8, 13), (0, 20, 0, 4), (0, 10, 4, 10)])
    for z in celdas(W): p.anti(-10, 8, z); p.anti(10, 0, z)
@forma('Curva invertida 2×{0}')
def curva_inv(p, W):
    c = [(-20 + 40 * t, 12 * t ** 2.2) for t in [i / 12 for i in R(13)]]
    _perfil(p, c + [(20, 16), (0, 16), (0, 8), (-20, 8)], W, [(-20, 0, 0, 5)], [(-20, 0, 2.6, 8), (0, 20, 12, 16), (0, 10, 6, 16)])
    for z in celdas(W): p.anti(-10, 0, z); p.stud(-10, 8, z, hueco=True); p.stud(10, 16, z, hueco=True)
@forma('Curva invertida alta 2×2')
def curva_inv_alta(p):
    c = [(20 * sin(radians(a)), 24 - 24 * cos(radians(a))) for a in R(0, 81, 8)]
    _perfil(p, c + [(20, 24), (0, 24), (0, 16), (-20, 16), (-20, 8), (0, 8)], 2, [(-20, 0, 8, 4)], [(-20, 0, 8, 16), (0, 8, 3, 24), (0, 18, 14, 24)])
    for z in (-10, 10): p.anti(-10, 8, z); p.stud(-10, 16, z); p.stud(10, 24, z, hueco=True)
@forma('Curva con plataforma 2×{0}')
def curva_plataforma(p, W):  # columna curva en -X, plataforma con studs en +X
    c = arco(0, 12, 20, 90, 180, 12)
    _perfil(p, [(-20, 0), (0, 0), (0, 16), (20, 16), (20, 24), (0, 24)] + c, W, [(-20, 0, 0, 10), (0, 20, 16, 4)], [(-20, 0, 0, 14), (-14, 0, 14, 27), (0, 20, 16, 24)])
    for z in celdas(W): p.anti(-10, 0, z); p.anti(10, 16, z); p.stud(10, 24, z)
@forma('Arco cóncavo 3×1×2')
def arco_concavo(p):
    c = [(-30 + 40 * sin(radians(a)), 48 - 40 * cos(radians(a))) for a in R(0, 91, 6)]
    _perfil(p, [(-30, 0), (30, 0), (30, 48)] + c[::-1], 1, [(-30, 30, 0, 4)], [(-30, 30, 0, 8), (10, 30, 8, 48), (0, 10, 8, 21)]); p.antis(3, 1, 0); p.stud(20, 48, 0)
@forma('Media caña 1×1')
def curva_doble11(p):
    _perfil(p, [(-10, 0), (10, 0)] + arco(0, 6, 10, 0, 180, 14), 1, [(-10, 10, 0, 4)], [(-10, 10, 0, 8), (-6, 6, 8, 14)]); p.anti(0, 0, 0)
@forma('Rampa doble 2×2')
def rampa_doble(p):
    v = [(-20, 0, -20), (14, 0, -20), (20, 0, 20), (-20, 0, 20), (-20, 4, -14), (-20, 4, 20), (4, 16, -20), (20, 7, 20), (14, 6, -20), (20, 4, 20)]
    p.pon(p.casco(v, bis=.4)); p.anti(-10, 0, -10); p.anti(-10, 0, 10); p.col(-20, 7, 0, 4, -20, 20); p.col(-6, 6, 4, 10, -14, 14)

# --- paneles -----------------------------------------------------------------------------------------
@forma('Panel 1×{0}×1')
def panel_bajo(p, X, dec=None):
    x = X * 10
    s = p.restar(p.caja(-x, x, 0, 8, -10, 10), [p.caja(-x + 3.6, x - 3.6, -1, 5, -6.4, 6.4, bis=0)]); p.pon(s)
    r = 3; z0, z1 = (-10, -6)
    p.pon(p.prisma([(-x, 4), (x, 4), (x, 24 - r)] + arco(x - r, 24 - r, r, 0, 90, 4)[1:] + arco(-x + r, 24 - r, r, 90, 180, 4), 'z', z0, z1, bis=.4))
    p.antis(X, 1, 0); p.col(-x, x, 0, 8, -10, 10); p.col(-x, x, 8, 24, z0, z1)
    if dec:  # impreso en la cara exterior (-Z)
        p.texto('AM', -10, 17, -10.06, 6, .9, '-z'); p.texto('FM', 10, 17, -10.06, 6, .9, '-z')
        p.trazo([(-10, 11), (-10, 8), (10, 8), (10, 11)], .9, '-z', -10.06)
@forma('Panel 1×{0} alto')
def panel(p, X, h):
    x = X * 10
    p.pon(p.restar(p.caja(-x, x, 0, 8, -10, 10), [p.caja(-x + 3.6, x - 3.6, -1, 5, -6.4, 6.4, bis=0)])); p.pon(p.caja(-x, x, h - 4, h, -10, 10))
    p.pon(p.caja(-x, x, 7, h - 3, 6, 10, bis=.3))
    for s in (-1, 1): p.pon(p.caja(min(s * x, s * (x - 3)), max(s * x, s * (x - 3)), 7, h - 3, 0, 6.5, bis=.3)); p.col(min(s * x, s * (x - 3)), max(s * x, s * (x - 3)), 8, h - 4, 0, 6)
    p.antis(X, 1, 0); studs(p, X, 1, h, True); p.col(-x, x, 0, 8, -10, 10); p.col(-x, x, h - 4, h, -10, 10); p.col(-x, x, 8, h - 4, 6, 10)
@forma('Panel curvo 3×2 Technic')
def panel_curvo(p):
    pl = [(20, 9), (17, 2), (10, 0), (3, 3), (0, 9), (3, 14), (-10, 17), (-20, 17), (-20, 18), (10, 18), (17, 15)]
    p.pon(p.prisma(pl, 'x', -30, 30))
    for x in (-21, 21): p.lin('AXHOLE', (x, 9, 10), (1, 0, 0), 18)
    p.lin('AXHOLE', (0, 9, 10), (0, 0, 1), 20); p.col(-30, 30, 3, 15, 4, 16); p.col(-28, 28, 13, 17, -12, 3)

# --- clips, barras y asas -------------------------------------------------------------------------------
def _clip(p, c, abre, eje='x', largo=8):
    """Pinza en C para barra (r=4). c=centro; abre=ángulo de la boca en el plano normal a `eje`."""
    a0 = abre + 42; pl = arco(0, 0, 6.6, a0, a0 + 276, 20) + arco(0, 0, 4.05, a0 + 276, a0, 20)
    i = {'x': (2, 1), 'y': (0, 2), 'z': (0, 1)}[eje]; k = {'x': 0, 'y': 1, 'z': 2}[eje]
    p.pon(p.prisma([(u + c[i[0]], v + c[i[1]]) for u, v in pl], eje, c[k] - largo / 2, c[k] + largo / 2, bis=.3))
    p.lin('BARHOLE', c, tuple(1 if j == k else 0 for j in R(3)), largo)
@forma('Placa 1×2 con clip')
def placa_clip(p): cuerpo(p, 2, 1, 8); p.stud(-10, 8, 0); _clip(p, (10, 14.4, 0), 90, 'z', 8); p.col(5, 15, 8, 12, -4, 4)
@forma('Baldosa 1×1 con clip')
def baldosa_clip(p): cuerpo(p, 1, 1, 8); _clip(p, (0, 14.4, 0), 90, 'z', 8); p.col(-5, 5, 8, 11, -4, 4)
@forma('Baldosa 2×3 con 2 clips')
def baldosa_clips(p):
    cuerpo(p, 3, 2, 8)
    for z in (-10, 10): _clip(p, (-40, 6, z), 180, 'z', 8)
@forma('Portabarra con clip')
def porta_clip(p):
    s = p.restar(p.cil('y', (0, 0, 0), 7.6, 0, 20, 6), [p.cil('y', (0, 0, 0), 4.05, -1, 16, 20, bis=0)]); p.pon(s); _clip(p, (0, 26.4, 0), 90, 'z', 8)
    p.lin('BARHOLE', (0, 8, 0), (0, 1, 0), 16); p.col(-6, 6, 0, 21, -6, 6)
def _barra(p, eje, c, a, b, r=4): p.pon(p.cil(eje, c, r, a, b, 18))
@forma('Barra {0}L')
def barra(p, n): _barra(p, 'x', (0, 4, 0), -n * 10, n * 10); p.lin('BAR', (0, 4, 0), (1, 0, 0), n * 20)
@forma('Barra {0}L con tope')
def barra_tope(p, n): _barra(p, 'x', (0, 6, 0), -n * 10, n * 10); p.pon(p.cil('x', (0, 6, 0), 6, -2.5, 2.5, 20)); p.lin('BAR', (0, 6, 0), (1, 0, 0), n * 20)
@forma('Placa 1×2 con asa')
def placa_asa(p):
    cuerpo(p, 2, 1, 8); studs(p, 2, 1, 8); _barra(p, 'x', (0, 4, 20), -18, 18)
    for x in (-17, 17): p.pon(p.caja(x - 3, x + 3, 0, 8, 8, 25, bis=1.2)); p.col(x - 3, x + 3, 0, 8, 10, 24)
    p.lin('BAR', (0, 4, 20), (1, 0, 0), 28)
@forma('Placa 1×1 con asa redonda')
def placa_asa_redonda(p):
    p.pon(p.restar(p.prisma([(-4, -9.8), (10, -9.8)] + arco(10, 0, 9.8, -90, 90, 10)[1:-1] + [(10, 9.8), (-4, 9.8)], 'y', 0, 8), [p.cil('y', (10, 0, 0), 6.2, -1, 4.5, 20, bis=0)]))
    for z in (-7.6, 7.6): p.pon(p.cil('z', (-10, 4, 0), 4.6, z - 2.2, z + 2.2, 18)); p.pon(p.caja(-10, 0, .4, 7.6, z - 2.2, z + 2.2, bis=.3))
    _barra(p, 'z', (-10, 4, 0), -8, 8); p.lin('BAR', (-10, 4, 0), (0, 0, 1), 12); p.anti(10, 0, 0); p.stud(10, 8, 0); p.col(0, 18, 0, 8, -8, 8)
@forma('Placa 1×4 con barra')
def placa_barra(p):
    cuerpo(p, 4, 1, 8); studs(p, 4, 1, 8); p.pon(p.caja(-3.4, 3.4, 1, 7, 9, 15, bis=1)); _barra(p, 'y', (0, 0, 20), -16, 5); p.lin('BAR', (0, -7, 20), (0, 1, 0), 18)
@forma('Antena, tramo')
def tubo_antena(p):
    p.pon(p.torno('y', (0, 0, 0), [(0, 0), (3.6, 0), (4, .5), (4, 8), (6.4, 8), (6.8, 8.6), (6.8, 39.4), (6.4, 40), (4.05, 40), (4.05, 30), (0, 30)], 24))
    p.lin('BAR', (0, 4, 0), (0, 1, 0), 8); p.lin('BARHOLE', (0, 35, 0), (0, 1, 0), 10); p.col(-5, 5, 8, 40, -5, 5)
@forma('Antena, punta')
def antena(p):
    p.pon(p.torno('x', (0, 6, 0), [(4, x) for x in R(-60, 61, 6)] + [(6, -44), (6, -36)], 20)); p.lin('BAR', (-52, 6, 0), (1, 0, 0), 16); p.lin('BAR', (12, 6, 0), (1, 0, 0), 96)
@forma('Varita')
def varita(p):
    p.pon(p.torno('y', (0, 0, 0), [(0, 0), (3.4, 0), (4, .6), (4, 6), (5, 7), (5, 11), (3.6, 12), (2.2, 44), (1.6, 45), (0, 45)], 18)); p.lin('BAR', (0, 3.5, 0), (0, 1, 0), 7); p.lin('BAR', (0, 28, 0), (0, 1, 0), 32)
@forma('Aleta de buceo')
def aleta(p):
    pl = arco(-10, 0, 9, 90, 270, 12) + [(4, -7), (20, -12), (22, -5), (18, 0), (22, 5), (20, 12), (4, 7)]
    p.pon(p.restar(p.prisma(pl, 'y', 0, 5, bis=.5), [p.cil('y', (-10, 0, 0), 4.05, -1, 9, 20, bis=0)])); p.stud(-10, 5, 0, hueco=True); p.anti(-10, 0, 0)
    for z in (-6, 0, 6): p.pon(p.loft([[(4, 4, z * .5 - 1), (20, 4, z * 1.4 - 1), (20, 4, z * 1.4 + 1), (4, 4, z * .5 + 1)], [(6, 6.4, z * .5 - .5), (18, 6, z * 1.4 - .5), (18, 6, z * 1.4 + .5), (6, 6.4, z * .5 + .5)]]))
    p.lin('BARHOLE', (-10, 4, 0), (0, 1, 0), 9); p.col(-16, 18, 0, 5, -6, 6)
@forma('Patín')
def patin(p):
    p.pon(p.caja(-8, 8, 2.5, 8, -5, 5)); p.pon(p.cil('y', (0, 0, 0), 7.5, 2.5, 8, 20)); p.stud(0, 8, 0)
    for x in (-9, 9):
        p.pon(p.caja(x - 1.5, x + 1.5, 2.5, 5, -8, 8, bis=.3))
        for z in (-8, 8): p.pon(p.cil('z', (x, 3.4, 0), 3.4, z - 2, z + 2, 16))
    p.anti(0, 2.5, 0); p.col(-8, 8, 2, 8, -7, 7)
@forma('Goma elástica')
def goma(p, n=2): p.pon(p.torno('y', (0, 0, 0), [(10 * n + 1.6 * cos(2 * pi * i / 10), 1.6 + 1.6 * sin(2 * pi * i / 10)) for i in R(10)], 48))

# --- Technic -------------------------------------------------------------------------------------------
@forma('Ladrillo Technic 1×{0}')
def ladrillo_technic(p, X):
    x = X * 10; xs = [-x + 20 + 20 * i for i in R(X - 1)]
    b = p.restar(p.caja(-x, x, 0, 24, -10, 10), [p.caja(-x + 3.6, x - 3.6, -1, 21, -6.4, 6.4, bis=0)]); b = agujeros_z(p, b, xs, 14, -10, 10); p.pon(b)
    for a in xs: p.pon(p.tubo('z', (a, 14, 0), 7.6, 6.15, -9.4, 9.4, 24)); p.lin('HOLE', (a, 14, 0), (0, 0, 1), 20)
    p.antis(X, 1, 0); studs(p, X, 1, 24, True); p.col(-x, x, 0, 24, -10, 10)
@forma('Ladrillo Technic 1×2 con placa')
def ladrillo_technic_placa(p):
    b = p.restar(p.caja(-20, 20, 0, 24, 0, 20), [p.caja(-16.4, 16.4, -1, 21, 3.6, 16.4, bis=0)]); p.pon(p.restar(b, [p.cil('z', (0, 14, 0), 6.15, -1, 21, 24)]))
    p.pon(p.tubo('z', (0, 14, 0), 7.6, 6.15, .6, 19.4, 24)); p.lin('HOLE', (0, 14, 10), (0, 0, 1), 20)
    s = p.restar(p.caja(-20, 20, 8, 16, -20, .5), [p.caja(-16.4, 16.4, 7, 13, -16.4, 0, bis=0), p.cil('z', (0, 14, 0), 6.6, -21, 1, 24)]); p.pon(s)
    p.antis(2, 1, 0, 0, 10); p.antis(2, 1, 8, 0, -10); studs(p, 2, 1, 24, True, 0, 10); studs(p, 2, 1, 16, False, 0, -10); p.col(-20, 20, 0, 24, 0, 20); p.col(-20, -7, 8, 16, -20, 0); p.col(7, 20, 8, 16, -20, 0)
@forma('Placa 1×2 con agujero arriba')
def placa_pin_arriba(p):
    cuerpo(p, 2, 1, 8); p.stud(-10, 8, 0); pl = [(1, 7.5), (19, 7.5)] + arco(10, 14, 9.5, 0, 180, 16)
    p.pon(agujeros_z(p, p.prisma(pl, 'z', -10, 10), [10], 14, -10, 10)); p.lin('HOLE', (10, 14, 0), (0, 0, 1), 20); p.col(2, 18, 8, 22.5, -10, 10)
@forma('Placa 1×2 con agujero abajo')
def placa_pin_abajo(p):
    pl = [(1, 1)] + arco(10, -2, 9, 180, 360, 16) + [(19, 1)]
    s = p.restar(p.caja(-20, 20, 0, 8, -10, 10), [p.caja(-16.4, 0, -1, 5, -6.4, 6.4, bis=0), p.cil('z', (10, -2, 0), 6.15, -11, 11, 24)])
    p.pon(s); p.pon(agujeros_z(p, p.prisma(pl, 'z', -10, 10), [10], -2, -10, 10)); studs(p, 2, 1, 8, True); p.anti(-10, 0, 0); p.lin('HOLE', (10, -2, 0), (0, 0, 1), 20); p.col(-20, 20, 0, 8, -10, 10); p.col(2, 18, -11, 0, -10, 10)
@forma('Ladrillo 2×2 tuerca de sinfín')
def tuerca(p):
    s = p.restar(p.caja(-20, 20, 0, 40, -20, 20), [p.cil('z', (0, 20, 0), 15, -21, 21, 32), p.caja(-16, 16, -1, 4, -16, 16, bis=0)]); p.pon(s)
    p.pon(p.loft([[(-4, 34, -19), (4, 34, -19), (9, 33, 19), (1, 35, 19)], [(-2, 30, -18), (1, 30, -18), (6, 29, 18), (3, 30, 18)]])); p.lin('SCREWHOLE', (0, 22, 0), (0, 0, 1), 40)
    p.antis(2, 2, 0); studs(p, 2, 2, 40, True); p.col(-20, 20, 0, 5, -20, 20); p.col(-20, 20, 35, 40, -20, 20); p.col(-20, -15, 0, 40, -20, 20); p.col(15, 20, 0, 40, -20, 20)
@forma('Sinfín largo')
def sinfin(p):
    an = []
    for i in R(61):
        x = -60 + 2 * i; a = 2 * pi * i / 60 * 1.5; an.append([(x, 14 + r * cos(b + a), r * sin(b + a)) for b, r in [(2 * pi * k / 36, 9.2 + 4.8 * max(0, cos(3 * 2 * pi * k / 36)) ** .7) for k in R(36)]])
    s = p.loft(an); p.pon(p.restar(s, [p.prisma([(a, b + 14) for a, b in cruz(6.2, 2.1)], 'x', -61, 61, bis=0)])); p.lin('AXHOLE', (0, 14, 0), (1, 0, 0), 120); p.lin('SCREW', (0, 14, 0), (1, 0, 0), 120)
def _eje(p, a, b, y=6, cx=0): p.pon(p.prisma([(u + cx, v + y) for u, v in cruz(5.9, 1.9)], 'x', a, b, bis=.35)); p.lin('AXLE', ((a + b) / 2, y, 0), (1, 0, 0), b - a)
def _pin(p, a, b, y=8, tapa=None):
    """Tramo de pin r=6 de x=a a x=b (tapa: lado libre -1/1)."""
    s = p.torno('x', (0, y, 0), [(3.6, a), (5.6, a), (5.9, a + .5), (5.9, b - .5), (5.6, b), (3.6, b)], 24)
    x0, x1 = (a - 1, a + 8) if tapa == -1 else (b - 8, b + 1)
    p.pon(p.restar(s, [p.caja(x0, x1, y - .9, y + .9, -8, 8, bis=0)])); a, b = round(a / 10) * 10, round(b / 10) * 10; p.lin('PIN', ((a + b) / 2, y, 0), (1, 0, 0), b - a)
def _aro(p, x, y=8, r=7.8, w=2.4): p.pon(p.cil('x', (0, y, 0), r, x - w / 2, x + w / 2, 24))
@forma('Eje {0}L')
def eje(p, n):
    _eje(p, -n * 10, n * 10)
@forma('Eje {0}L con tope central')
def eje_centro(p, n): _eje(p, -n * 10, n * 10); p.pon(p.cil('x', (0, 6, 0), 5.9, -10, 10, 20))
@forma('Eje {0}L con tope')
def eje_tope(p, n): _eje(p, -n * 10, n * 10); p.pon(p.torno('x', (0, 6, 0), [(0, -n * 10 - 3), (6.4, -n * 10 - 3), (7, -n * 10 - 2.4), (7, -n * 10), (0, -n * 10)], 24))
@forma('Pin Technic 2L')
def pin2(p): _pin(p, -20, -.5, tapa=-1); _pin(p, .5, 20, tapa=1); _aro(p, 0); p.pon(p.cil('x', (0, 8, 0), 5.5, -3, 3, 20))
@forma('Pin Technic 3L')
def pin3(p): _pin(p, -30, -10.5, tapa=-1); _pin(p, -9.5, 30, tapa=1); _aro(p, -10); p.pon(p.cil('x', (0, 8, 0), 5.5, -13, -7, 20))
@forma('Eje-pin')
def pin_eje(p): _eje(p, -20, 0, 8); _pin(p, .5, 20, tapa=1); _aro(p, 0)
@forma('Eje 2L con pin')
def eje3_pin(p): _eje(p, -30, 10, 8); _pin(p, 10.5, 30, tapa=1); _aro(p, 10)
def _bola(p, x, y): p.pon(p.esfera((x, y, 0), 8)); p.col(x - 5, x + 5, y - 5, y + 5, -5, 5)
@forma('Pin con bola')
def pin_bola(p): _pin(p, -20, -.5, tapa=-1); _aro(p, 0); p.pon(p.cil('x', (0, 8, 0), 4, 0, 6, 16)); _bola(p, 11, 8); p.lin('HINGE', (11, 8, 0), (1, 0, 0), 8)
@forma('Eje con bola')
def eje_bola(p): _eje(p, -20, 0, 8); _aro(p, 0); p.pon(p.cil('x', (0, 8, 0), 4, 0, 6, 16)); _bola(p, 11, 8); p.lin('HINGE', (11, 8, 0), (1, 0, 0), 8)
@forma('Pin con agujero perpendicular')
def pin_agujero(p):
    _pin(p, -20, -.5, 10, tapa=-1); p.pon(p.caja(-1, 3, 4, 16, -6, 6, bis=1)); p.pon(agujeros_z(p, p.cil('z', (10, 10, 0), 9, -10, 10, 28), [10], 10, -10, 10)); p.lin('HOLE', (10, 10, 0), (0, 0, 1), 20); p.col(3, 17, 3, 17, -10, 10)
def _viga(p, pts_eje, pts_pin, contorno, t, y):
    s = p.prisma([(a, b + y) for a, b in contorno], 'z', -t / 2, t / 2)
    c = [p.cil('z', (x, yy + y, 0), 6.15, -t, t, 24) for x, yy in pts_pin] + [p.prisma([(a + x, b + y + yy) for a, b in cruz(6.2, 2.1)], 'z', -t, t, bis=0) for x, yy in pts_eje]
    p.pon(p.restar(s, c))
    for x, yy in pts_pin: p.lin('HOLE', (x, y + yy, 0), (0, 0, 1), t); p.col(x - 8, x + 8, y + yy - 8, y + yy + 8, -t / 2, t / 2)
    for x, yy in pts_eje: p.lin('AXHOLE', (x, y + yy, 0), (0, 0, 1), t); p.col(x - 8, x + 8, y + yy - 8, y + yy + 8, -t / 2, t / 2)
@forma('Viga fina 1×2 de ejes')
def viga_fina_ejes(p, n): _viga(p, [(-10, 0), (10, 0)], [], capsula(20, 9), 10, 9)
@forma('Viga fina 1×4')
def viga_fina_4(p): _viga(p, [(-30, 0), (30, 0)], [(-10, 0), (10, 0)], capsula(60, 9), 10, 9)
@forma('Viga 1×2 eje y pin')
def viga_eje_pin(p): _viga(p, [(-10, 0)], [(10, 0)], capsula(20, 9), 20, 9)
@forma('Viga en L 3×5')
def viga_L(p):
    c = arco(-40, 0, 9, 90, 270, 10) + arco(40, 0, 9, 270, 360, 8) + arco(40, 40, 9, 0, 180, 10) + [(31, 9)]
    _viga(p, [], [(x, 0) for x in (-40, -20, 0, 20, 40)] + [(40, 20), (40, 40)], c, 20, 9)
@forma('Conector doble de ejes')
def conector_doble(p):
    c = arco(10, 0, 9, -115, 115, 12) + [(0, 6.4)] + arco(-10, 0, 9, 65, 295, 12) + [(0, -6.4)]; _viga(p, [(-10, 0), (10, 0)], [], c, 20, 9)
    for x in (-10, 10): p.lin('BARHOLE', (x, 9, 0), (0, 0, 1), 20)  # es de goma: también traga una barra (Game Boy, p. 53)
@forma('Doble agujero con barra')
def agujeros_barra(p):
    y = 24; p.pon(p.prisma([(a + 10, b + y) for a, b in capsula(20, 9)], 'z', -10, 10)); q = sqrt(.5)
    for x in (0, 20): p.lin('HOLE', (x, y, 0), (0, 0, 1), 20); p.col(x - 7, x + 7, y - 7, y + 7, -10, 10)
    p.pon(p.loft([[(k * q + 4 * cos(t) * q, y + k * q - 4 * cos(t) * q, 4 * sin(t)) for t in [i * pi / 4 for i in R(8)]] for k in (-9, -30)])); p.lin('BAR', (-20 * q, y - 20 * q, 0), (q, q, 0), 19)
@forma('Conector de ejes {0}L')
def conector_eje(p, n):
    h = n * 10
    if n == 2: pl = arco(0, 9, 9, 0, 360, 8)[:-1]; s = p.prisma(pl, 'x', -h, h)
    else: s = p.prisma([((9 if i % 2 else 7.9) * cos(2 * pi * i / 16), 9 + (9 if i % 2 else 7.9) * sin(2 * pi * i / 16)) for i in R(16)], 'x', -h, h, bis=.3)
    p.pon(p.restar(s, [p.prisma([(a, b + 9) for a, b in cruz(6.2, 2.1)], 'x', -h - 1, h + 1, bis=0)])); p.lin('AXHOLE', (0, 9, 0), (1, 0, 0), n * 20); p.lin('TUBE', (0, 9, 0), (1, 0, 0), n * 20); p.col(-h, h, 2.8, 15.2, -6.2, 6.2)
@forma('Anillo de embrague')
def anillo_embrague(p):
    p.pon(p.torno('y', (0, 0, 0), [(r, y) for r in (9.6, 18) for y in R(0, 57, 7)], 36)); p.lin('TUBEHOLE', (0, 28, 0), (0, 1, 0), 56); p.col(-12.5, 12.5, 0, 56, -12.5, 12.5)
@forma('Casquillo')
def casquillo(p): _casq(p, 20)
@forma('Medio casquillo')
def medio_casquillo(p): _casq(p, 10)
def _casq(p, L):
    h = L / 2; s = p.torno('x', (0, 9, 0), [(0, -h), (8.6, -h), (9, -h + .5), (9, -h + 3), (7, -h + 3.4), (7, h - 3.4), (9, h - 3), (9, h - .5), (8.6, h), (0, h)], 28)
    p.pon(p.restar(s, [p.prisma([(a, b + 9) for a, b in cruz(6.2, 2.1)], 'x', -h - 1, h + 1, bis=0)])); p.lin('AXHOLE', (0, 9, 0), (1, 0, 0), L); p.col(-h, h, 2.8, 15.2, -6.2, 6.2)
def _dientes(n, re, ri, ancho=.42):
    pl = []
    for i in R(n):
        a = 2 * pi * i / n; d = pi / n
        for f, r in ((-1 + .12, ri), (-ancho - .12, ri), (-ancho * .55, re), (ancho * .55, re), (ancho + .12, ri)): pl.append((r * cos(a + d * f), r * sin(a + d * f)))
    return pl
@forma('Engranaje {0} dientes')
def engranaje(p, n):
    re = {8: 12.5, 12: 17.6, 16: 22.4, 20: 27.6}[n]; ri = re - 5; t = 20; y = re
    red = n == 16; cen = [p.cil('z', (0, y, 0), 6.15, -11, 11, 24)] if red else [p.prisma([(a, b + y) for a, b in cruz(6.2, 2.1)], 'z', -11, 11, bis=0)]
    pl = [(a, b + y) for a, b in _dientes(n, re, ri)]
    if n > 8:
        q = lambda k, z: [(a * k, y + (b - y) * k, z) for a, b in pl]
        s = p.loft([q(.9, -t / 2), q(1, -t / 2 + 2), q(1, t / 2 - 2), q(.9, t / 2)])
    else: s = p.prisma(pl, 'z', -t / 2, t / 2, bis=.3)
    if n == 20: cen += [p.cil('z', (15 * cos(k * pi / 2 + pi / 4), y + 15 * sin(k * pi / 2 + pi / 4), 0), 4, -11, 11, 20) for k in R(4)]
    if red: cen += [p.tubo('z', (0, y, 0), 14, 9, 2, 11, 28)]
    p.pon(p.restar(s, cen)); p.lin('HOLE' if red else 'AXHOLE', (0, y, 0), (0, 0, 1), t); c = ri * .7; p.col(-c, c, y - c, y + c, -t / 2, t / 2)
@forma('Engranaje cónico 12 dientes')
def engranaje_conico(p):
    y = 15.6; q = lambda re, ri, z: [(a, b + y, z) for a, b in _dientes(12, re, ri)]
    s = p.loft([q(11, 9, -4), q(12.5, 9.5, -1), q(15.6, 12, 4)]); p.pon(p.restar(s, [p.prisma([(a, b + y) for a, b in cruz(6.2, 2.1)], 'z', -5, 6, bis=0)])); p.lin('AXHOLE', (0, y, 0), (0, 0, 1), 8); p.col(-7, 7, y - 7, y + 7, -4, 4)
@forma('Disco 3×3')
def disco(p):
    y = 30; s = p.torno('z', (0, y, 0), [(0, -4), (9, -4), (9, -1.5), (29.4, -1.5), (29.9, -1), (29.9, 2), (29.4, 2.5), (9, 2.5), (9, 4), (0, 4)], 56)
    p.pon(p.restar(s, [p.prisma([(a, b + y) for a, b in cruz(6.2, 2.1)], 'z', -6, 6, bis=0)])); p.lin('AXHOLE', (0, y, 0), (0, 0, 1), 8); p.col(-21, 21, y - 21, y + 21, -1.5, 2.5); p.col(-28, 28, y - 9, y + 9, -1.5, 2.5); p.col(-9, 9, y - 28, y + 28, -1.5, 2.5)
@forma('Rótula con eje')
def rotula(p):
    p.pon(p.restar(p.esfera((0, 12.6, 0), 12.6), [p.prisma([(a, b + 12.6) for a, b in cruz(6.2, 2.1)], 'z', -14, 14, bis=0), p.caja(-14, 14, -2, 28, 10, 14, bis=0), p.caja(-14, 14, -2, 28, -14, -10, bis=0)])); p.lin('AXHOLE', (0, 12.6, 0), (0, 0, 1), 20); p.col(-7, 7, 5.6, 19.6, -7, 7)
@forma('Cubo con 3 ejes')
def cubo_3ejes(p):
    y = 18; s = p.restar(p.cil('z', (0, y, 0), 9, -10, 10, 24), [p.prisma([(a, b + y) for a, b in cruz(6.2, 2.1)], 'z', -11, 11, bis=0)]); p.pon(s); p.lin('AXHOLE', (0, y, 0), (0, 0, 1), 20); p.col(-6.5, 6.5, y - 6.5, y + 6.5, -10, 10)
    for a in (90, 210, 330):
        c, d = cos(radians(a)), sin(radians(a)); an = lambda r: [(c * r - d * u, y + d * r + c * u, v) for u, v in cruz(5.9, 1.9)]
        p.pon(p.loft([an(7.5), an(30)])); p.lin('AXLE', (c * 20, y + d * 20, 0), (c, d, 0), 20)
@forma('Leva oval')
def leva_oval(p):
    y = 19; pl = [(29 * cos(a), y + 19 * sin(a)) for a in [2 * pi * i / 40 for i in R(40)]]; p.pon(p.prisma(pl, 'z', -5, 5))
    for x in (-20, -10, 0, 20): p.lin('AXHOLE', (x, y, 0), (0, 0, 1), 10)
    p.col(-21, 21, 9, 29, -5, 5); p.col(-11, 11, 3, 35, -5, 5)
@forma('Leva de cambio')
def leva_naranja(p):
    y = 23; s = p.restar(p.cil('z', (0, y, 0), 19, -10, 10, 40), [p.prisma([(a, b + y) for a, b in cruz(6.2, 2.1)], 'z', -11, 11, bis=0)] + [p.cil('z', (12 * cos(k), y + 12 * sin(k), 0), 4, 4, 11, 16, bis=0) for k in (.8, 2.4, 3.9, 5.5)]); p.pon(s); p.lin('AXHOLE', (0, y, 0), (0, 0, 1), 20)
    an = []
    for i in R(41):
        a = 2 * pi * i / 40 * .98; z = -4 + 8 * sin(a) * abs(sin(a)); c, d = cos(a), sin(a); an.append([(c * 18, y + d * 18, z - 4), (c * 23, y + d * 23, z - 2), (c * 23, y + d * 23, z + 2), (c * 18, y + d * 18, z + 4)])
    p.pon(p.loft(an)); p.col(-13, 13, y - 13, y + 13, -10, 10)
@forma('Bisagra con pin')
def bisagra_macho(p):
    y = 9; _pin(p, 10.5, 30, y, tapa=1); s = p.torno('x', (0, y, 0), [(0, -14)] + [(8.8 if (i // 2) % 2 == 0 else 7.2, -12 + i * 2.6) for i in R(10)] + [(0, 11)], 24); p.pon(s)
    p.pon(p.restar(p.prisma([(-14, y - 6), (-14, y + 6)] + arco(-24, y, 6.5, 90, 270, 12), 'z', -3.6, 3.6), [p.cil('z', (-24, y, 0), 2.2, -5, 5, 14, bis=0)])); p.lin('HINGE', (-24, y, 0), (0, 0, 1), 7.2); p.col(-12, 10, 3, 15, -6, 6)
@forma('Bisagra con eje')
def bisagra_hembra(p):
    y = 9; s = p.torno('x', (0, y, 0), [(0, -9)] + [(8.8 if (i // 2) % 2 == 0 else 7.2, -8 + i * 2.8) for i in R(11)] + [(0, 20.5)], 24); p.pon(p.restar(s, [p.prisma([(a, b + y) for a, b in cruz(6.2, 2.1)], 'x', -4, 22, bis=0), p.cil('x', (0, y, 0), 4.05, 6, 22, 20)]))
    for z in (-6, 6): p.pon(p.restar(p.prisma([(-8, y - 6.5), (-8, y + 6.5)] + arco(-14, y, 6.5, 90, 270, 12), 'z', z - 2.2, z + 2.2), [p.cil('z', (-14, y, 0), 2.2, z - 4, z + 4, 14, bis=0)]))
    p.lin('AXHOLE', (9, y, 0), (1, 0, 0), 22); p.lin('BARHOLE', (13, y, 0), (1, 0, 0), 14); p.lin('HINGEHOLE', (-14, y, 0), (0, 0, 1), 7.6); p.col(-7, 20, 3, 15, -6, 6)

# --- especiales -------------------------------------------------------------------------------------------
@forma('Ladrillo tronco 1×2')
def ladrillo_tronco(p):
    pl = arco(10, 0, 10, -78, 78, 12) + [(1.4, 7.6), (-1.4, 7.6)] + arco(-10, 0, 10, 102, 258, 12) + [(-1.4, -7.6), (1.4, -7.6)]
    p.pon(p.restar(p.prisma(pl, 'y', 0, 24), [p.caja(-16, 16, -1, 21, -5.6, 5.6, bis=0)])); p.antis(2, 1, 0); studs(p, 2, 1, 24); p.col(-19, 19, 0, 24, -8, 8)
@forma('Ladrillo de sonido 4×4')
def ladrillo_sonido(p):
    b = p.restar(p.caja(-40, 40, 0, 40, -40, 40), [p.caja(-36, 36, -1, 5, -36, 36, bis=0)]); p.pon(b); p.antis(4, 4, 0); p.col(-40, 40, 0, 40, -40, 40)
    for x in celdas(4):
        for z in celdas(4): p.stud(x, 40, z, hueco=(x > 0) != (z < 0))
    for x in (-20, 0, 20):
        for z in (-20, 0, 20): p.pon(p.tubo('y', (x, 0, z), 8, 6, .3, 5.2, 16))
    f = [(-40.3, .2), (40.3, .2), (40.3, 12), (24, 12), (14, 24), (-14, 24), (-24, 12), (-40.3, 12)]
    p.pon(p.prisma(f, 'z', 39.7, 40.5, bis=0), 2)
    for a, b, c, d in ((-40.5, -39.7, -40.3, 40.3), (39.7, 40.5, -40.3, 40.3), (-40.3, 40.3, -40.5, -39.7)): p.pon(p.caja(a, b, .2, 12, c, d, bis=0), 2)
    p.pon(p.cil('z', (0, 22, 0), 9, 40, 41, 32), 3); p.trazo([(-3, 17), (5, 22), (-3, 27), (-3, 17)], 1.3, 'z', 41.06)
@forma('Separador de piezas')
def separador(p):
    p.pon(p.loft([[(x, y, z) for x, y, z in ((x, a, -20), (x, a, 20), (x, b, 20), (x, b, -20))] for x, a, b in ((-85, 0, 24), (-60, 3, 24), (-20, 28, 40), (85, 76, 83))]))
    p.lin('AXLE', (-45, 36, 0), (0, 1, 0), 16)
    for z in (-10, 10): p.stud(-75, 24, z)
    p.col(-84, -62, 14, 23, -19, 19); p.col(-60, -30, 12, 24, -19, 19); p.col(-20, 20, 32, 40, -19, 19); p.col(20, 80, 60, 66, -19, 19)

# ==================== formas del set 72046 (pegar al final de formas.py) ====================
# Marco de casi todas: ejes de LDraw con Y arriba (orientación 0 en ldraw.tsv), base en y=0, centradas en X/Z.
# Materiales de impreso nuevos (el shader sólo conoce 1..3): 4 azul, 5 magenta, 6 relieve (color de la pieza oscurecido),
# 7 rojo, 8 oliva claro, 9 oliva medio, 10 oliva oscuro, 11 oliva casi negro.
AZUL, MAGENTA, RELIEVE, ROJO, OL1, OL2, OL3, OL4 = range(4, 12)
_o = [(.2, 0), (0, .2), (0, .8), (.2, 1), (.6, 1), (.8, .8), (.8, .2), (.6, 0), (.2, 0)]
ROTULOS = {  # trazos en caja 0..0,8 x 0..1
 'A': [[(0, 0), (.4, 1), (.8, 0)], [(.16, .36), (.64, .36)]], 'B': [[(0, 0), (0, 1), (.55, 1), (.7, .85), (.7, .65), (.55, .52), (0, .52)], [(.55, .52), (.78, .38), (.78, .15), (.6, 0), (0, 0)]],
 'C': [[(.8, .8), (.6, 1), (.2, 1), (0, .8), (0, .2), (.2, 0), (.6, 0), (.8, .2)]], 'D': [[(0, 0), (0, 1), (.5, 1), (.8, .75), (.8, .25), (.5, 0), (0, 0)]], 'E': [[(.75, 1), (0, 1), (0, 0), (.75, 0)], [(0, .5), (.6, .5)]],
 'F': [[(.75, 1), (0, 1), (0, 0)], [(0, .5), (.6, .5)]], 'G': [[(.8, .8), (.6, 1), (.2, 1), (0, .8), (0, .2), (.2, 0), (.6, 0), (.8, .2), (.8, .48), (.45, .48)]], 'H': [[(0, 0), (0, 1)], [(.75, 0), (.75, 1)], [(0, .5), (.75, .5)]],
 'I': [[(.4, 0), (.4, 1)]], 'L': [[(0, 1), (0, 0), (.7, 0)]], 'M': [[(0, 0), (0, 1), (.4, .4), (.8, 1), (.8, 0)]], 'N': [[(0, 0), (0, 1), (.75, 0), (.75, 1)]], 'O': [_o], 'P': [[(0, 0), (0, 1), (.6, 1), (.78, .85), (.78, .6), (.6, .45), (0, .45)]],
 'R': [[(0, 0), (0, 1), (.6, 1), (.78, .85), (.78, .6), (.6, .48), (0, .48)], [(.4, .48), (.8, 0)]], 'S': [[(.78, .82), (.6, 1), (.18, 1), (0, .82), (0, .65), (.18, .52), (.6, .48), (.78, .35), (.78, .18), (.6, 0), (.18, 0), (0, .18)]],
 'T': [[(0, 1), (.8, 1)], [(.4, 1), (.4, 0)]], 'U': [[(0, 1), (0, .2), (.2, 0), (.6, 0), (.8, .2), (.8, 1)]], 'V': [[(0, 1), (.4, 0), (.8, 1)]], 'W': [[(0, 1), (.2, 0), (.4, .7), (.6, 0), (.8, 1)]], 'X': [[(0, 0), (.8, 1)], [(0, 1), (.8, 0)]], 'Y': [[(0, 1), (.4, .5), (.8, 1)], [(.4, .5), (.4, 0)]],
 'n': [[(0, 0), (0, .7)], [(0, .5), (.2, .7), (.5, .7), (.7, .5), (.7, 0)]], 'i': [[(.4, 0), (.4, .68)], [(.4, .9), (.4, 1)]], 't': [[(.4, 1), (.4, .1), (.65, 0)], [(.12, .7), (.7, .7)]], 'e': [[(.02, .37), (.7, .37), (.7, .55), (.5, .7), (.2, .7), (0, .5), (0, .2), (.2, 0), (.65, .05)]],
 'd': [[(.7, 0), (.7, 1)], [(.7, .5), (.5, .7), (.2, .7), (0, .5), (0, .2), (.2, 0), (.5, 0), (.7, .2)]], 'o': [[(.2, 0), (0, .2), (0, .5), (.2, .7), (.5, .7), (.7, .5), (.7, .2), (.5, 0), (.2, 0)]],
 '0': [_o], '1': [[(.2, .8), (.45, 1), (.45, 0)]], '2': [[(0, .8), (.2, 1), (.6, 1), (.78, .8), (.78, .6), (0, 0), (.8, 0)]], '4': [[(.6, 0), (.6, 1), (0, .3), (.8, .3)]], '8': [[(.2, .52), (.02, .7), (.02, .85), (.2, 1), (.6, 1), (.78, .85), (.78, .7), (.6, .52), (.2, .52), (0, .35), (0, .15), (.2, 0), (.6, 0), (.8, .15), (.8, .35), (.6, .52)]],
 '5': [[(.75, 1), (.05, 1), (0, .55), (.55, .6), (.8, .42), (.8, .18), (.6, 0), (.2, 0), (0, .15)]], '9': [[(.8, .55), (.6, .42), (.2, .42), (0, .6), (0, .82), (.2, 1), (.6, 1), (.8, .8), (.8, .3), (.55, 0), (.2, 0)]], '3': [[(0, 1), (.75, 1), (.35, .6), (.6, .55), (.8, .35), (.8, .15), (.6, 0), (.2, 0), (0, .15)]], '.': [[(.35, 0), (.45, 0)]], '-': [[(.2, .5), (.6, .5)]], '<': [[(.6, .1), (.15, .5), (.6, .9), (.6, .1)]], '>': [[(.2, .1), (.65, .5), (.2, .9), (.2, .1)]]}
def _rotulo(p, t, x, v, a, largo, alto, w, plano, mat, giro=0):
    """Texto a trazos centrado en (x, v) que ocupa `largo`; plano 'y' (v=z, arriba=-Z) o 'z' (v=y)."""
    paso = largo / (len(t) - .2) if len(t) > 1 else alto * .75; r = radians(giro)
    for i, ch in enumerate(t):
        for tr in ROTULOS.get(ch, []):
            q = []
            for u, h in tr:
                lx, ly = -largo / 2 + (i + u) * paso if len(t) > 1 else (u - .4) * paso, (h - .5) * alto
                if plano == 'y': ly = -ly
                q.append((x + lx * cos(r) - ly * sin(r), v + lx * sin(r) + ly * cos(r)))
            p.trazo(q, w, plano, a, mat)
def _rect(p, x0, x1, z0, z1, y, mat):  # rectángulo lleno en la cara superior
    w = min(x1 - x0, z1 - z0); m = (z0 + z1) / 2; k = (x0 + x1) / 2
    p.trazo([(x0 + w / 2, m), (x1 - w / 2 + .001, m)] if x1 - x0 >= z1 - z0 else [(k, z0 + w / 2), (k, z1 - w / 2)], w, 'y', y, mat)
def _arcoabierto(x0, x1, z0, z1, r):  # marco abierto por delante (+Z)
    return [(x0, z1)] + arco(x0 + r, z0 + r, r, 180, 270, 5) + arco(x1 - r, z0 + r, r, 270, 360, 5) + [(x1, z1)]
def _capsula_y(p, x0, x1, z0, z1, w, mat, y=8.06):
    r = (z1 - z0) / 2; m = (z0 + z1) / 2; pl = arco(x1 - r, m, r, -90, 90, 10) + arco(x0 + r, m, r, 90, 270, 10); p.trazo(pl + pl[:1], w, 'y', y, mat)

def _imp_nintendo(p): _rotulo(p, 'Nintendo', -28, 1.6, 8.06, 47, 9, 1.7, 'y', AZUL); _rotulo(p, 'GAME BOY', 25, 0, 8.06, 54, 12, 2, 'y', AZUL)
def _imp_cartucho(p):
    _capsula_y(p, -46, 46, -13, 13, .7, RELIEVE); _rotulo(p, 'Nintendo', -20, .9, 8.06, 32, 6, .8, 'y', RELIEVE); _rotulo(p, 'GAME BOY', 17, 0, 8.06, 38, 8, .9, 'y', RELIEVE)
    for s in (-1, 1):
        for i in R(5): z = -15 + 7.5 * i; p.trazo([(s * (56 - 4), z), (s * (50 - 4 * (abs(z) < 5) * 0 - 1), z)], .7, 'y', 8.06, RELIEVE)
def _imp_phones(p):
    _capsula_y(p, -15, 25, 1, 11, .6, RELIEVE); _rotulo(p, 'PHONES', 8, 6, 8.06, 26, 5, .6, 'y', RELIEVE); p.trazo(arco(-10, 6.5, 2.4, 160, 380, 8), .6, 'y', 8.06, RELIEVE)
    for x in (4, 9, 14, 19): p.trazo([(x, 11.6), (x, 18.5)], .8, 'y', 8.06, RELIEVE)
def _imp_ext(p): p.trazo(_arcoabierto(-28, 28, -3, 9.4, 3), .6, 'y', 8.06, RELIEVE); _rotulo(p, 'EXT.CONNECTOR', 0, 3.4, 8.06, 46, 5, .6, 'y', RELIEVE)
def _imp_contrast(p): p.trazo(_arcoabierto(-18, 22, -2, 9.4, 3), .6, 'y', 8.06, RELIEVE); _rotulo(p, 'CONTRAST', 2, 4, 8.06, 31, 5, .6, 'y', RELIEVE)
def _imp_vol(p):
    p.trazo(_arcoabierto(38, 74, -2, 9.4, 3), .6, 'y', 8.06, RELIEVE); _rotulo(p, 'VOL.', 49, 4, 8.06, 16, 5, .6, 'y', RELIEVE)
    for i in R(5): p.trazo([(60 + 2 * i, 6.5), (60 + 2 * i, 6 - 1.1 * i)], 1.6, 'y', 8.06, RELIEVE)
def _imp_offon(p):
    _capsula_y(p, -74, -30, -1, 9, .6, RELIEVE); _rotulo(p, '<OFF-ON>', -52, 4, 8.06, 36, 5, .6, 'y', RELIEVE)
    for x in (-68, -64, -60, -56): p.trazo([(x, -7.5), (x, -2)], .8, 'y', 8.06, RELIEVE)
def _imp_dot(p): p.trazo([(-54, -1.6), (-10, -1.6)], 1.2, 'y', 8.06, MAGENTA); p.trazo([(-54, 1.8), (-10, 1.8)], 1.2, 'y', 8.06, AZUL); _rotulo(p, 'DOT MATRIX WITH STEREO', 25, 0, 8.06, 62, 4.6, .6, 'y', 3)
def _imp_sound(p): p.trazo([(-3, -1.6), (25, -1.6)], 1.2, 'y', 8.06, MAGENTA); p.trazo([(-3, 1.8), (25, 1.8)], 1.2, 'y', 8.06, AZUL); _rotulo(p, 'SOUND', -16, 0, 8.06, 18, 4.6, .6, 'y', 3)
def _imp_tapa(p):
    _rect(p, -37, 33, -47, -33, 8.05, RELIEVE); _rotulo(p, 'G19890421', -2, -40, 8.09, 62, 9.5, 1.2, 'y', AZUL)
    p.trazo([(-55, -24), (49, -24), (49, 25), (-55, 25), (-55, -24)], .7, 'y', 8.06, RELIEVE); p.trazo(_arcoabierto(-20, 16, 25, 50, 5), 1, 'y', 8.07, RELIEVE); _rect(p, -14, 10, 36, 41, 8.06, 2); p.trazo([(-20, 50), (16, 50)], 1, 'y', 8.07, RELIEVE)
IMPRESOS = {'NINTENDO': _imp_nintendo, 'CARTUCHO': _imp_cartucho, 'PHONES': _imp_phones, 'EXT': _imp_ext, 'CONTRAST': _imp_contrast, 'VOL': _imp_vol, 'OFFON': _imp_offon, 'DOT': _imp_dot, 'SOUND': _imp_sound, 'TAPA': _imp_tapa}
_baldosa_lisa, _ladrillo_liso = baldosa, ladrillo
@forma('Baldosa {0}×{1}')
def baldosa(p, X, Z, dec=None):
    _baldosa_lisa(p, X, Z, dec)
    if dec in IMPRESOS: IMPRESOS[dec](p)
@forma('Ladrillo {0}×{1}')
def ladrillo(p, X, Z, dec=None):
    _ladrillo_liso(p, X, Z)
    if dec == 'A': _rotulo(p, 'A', -5.6, 10.5, 10.06, 0, 5.4, 1.1, 'z', AZUL, 28)
    if dec == 'BATTERY':
        for i in R(-2, 3): h = sqrt(max(0, 3 ** 2 - (i * 1.2) ** 2)); p.trazo([(-h + .6 + 1, 12 + 1.2 * i), (h - .6 + 1.01, 12 + 1.2 * i)], 1.25, 'z', 10.06, ROJO)
        _rotulo(p, 'BATTERY', 0, 3.4, 10.06, 15, 3.2, .5, 'z', 3)

@forma('Placa redonda 1×1 con barra')
def redonda_barra_lado(p):
    p.pon(p.cil('y', (0, 0, 0), 9.9, 0, 8, 28)); p.anti(0, 0, 0); p.stud(0, 8, 0, hueco=True); _barra(p, 'x', (0, 4, 0), 9, 30); p.lin('BAR', (21, 4, 0), (1, 0, 0), 18); p.col(-7, 7, 0, 8, -7, 7); p.col(10, 29, 1, 7, -3, 3)
@forma('Placa 1×2 con clip en el extremo')
def placa_clip_lado(p):  # clip en +X, eje vertical
    cuerpo(p, 2, 1, 8); studs(p, 2, 1, 8); p.pon(p.caja(19, 25, .5, 7, -4, 4)); p.pon(p.tubo('z', (30, 4, 0), 5.4, 4, -4, 4, 16)); p.lin('BARHOLE', (30, 4, 0), (0, 0, 1), 8); p.col(20, 25, 1, 7, -4, 4)
@forma('Placa 1×1 con clip horizontal')
def placa11_clip_lado(p):
    cuerpo(p, 1, 1, 8); studs(p, 1, 1, 8); p.pon(p.caja(-4, 4, .5, 7, 9, 15)); p.pon(p.tubo('x', (0, 4, 20), 5.4, 4, -4, 4, 16)); p.lin('BARHOLE', (0, 4, 20), (1, 0, 0), 8); p.col(-4, 4, 1, 7, 10, 15)
@forma('Placa 1×2 con clip horizontal')
def placa12_clip_lado(p):
    cuerpo(p, 2, 1, 8); studs(p, 2, 1, 8); p.pon(p.caja(-4, 4, .5, 7, 9, 15)); p.pon(p.tubo('x', (0, 4, 20), 5.4, 4, -4, 4, 16)); p.lin('BARHOLE', (0, 4, 20), (1, 0, 0), 8); p.col(-4, 4, 1, 7, 10, 15)
@forma('Ladrillo bajo 1×1 semirredondo con stud lateral')
def ladrillo_medio_lateral(p):
    p.pon(p.prisma([(10, 0), (10, 10), (-10, 10), (-10, 0)] + arco(0, 0, 10, 180, 360, 14)[1:-1], 'y', 0, 16)); p.anti(0, 0, 0); p.stud(0, 16, 0); p.stud(0, 10, 10, eje=(0, 0, 1), hueco=True); p.col(-10, 10, 0, 16, 0, 10); p.col(-7, 7, 0, 16, -7, 0)
@forma('Baldosa 2×2 con 2 studs')
def baldosa_2studs22(p): cuerpo(p, 2, 2, 8); studs(p, 2, 1, 8, cz=-10)
@forma('Ladrillo 1×1×1⅔ con 2 studs laterales')
def ladrillo_lateral_alto(p):
    cuerpo(p, 1, 1, 40); studs(p, 1, 1, 40)
    for y in (10, 30): p.stud(0, y, 10, eje=(0, 0, 1), hueco=True)
@forma('Placa redondeada 1×{0}')
def placa_redonda1(p, X):
    L = X * 20 - 20; s = p.prisma(capsula(L, 9.9), 'y', 0, 8); p.pon(p.restar(s, [p.prisma(capsula(L, 6.3), 'y', -1, 5, bis=0)]))
    for x in celdas(X): p.stud(x, 8, 0, hueco=X == 3 or abs(x) == X * 10 - 10)
    p.antis(X, 1, 0); p.col(-X * 10 + 3, X * 10 - 3, 0, 8, -7.5, 7.5); p.col(-X * 10 + 10, X * 10 - 10, 0, 8, -10, 10)
@forma('Baldosa cuarto de círculo 1×1')
def baldosa_cuarto(p):  # esquina recta en (-X,-Z)
    p.pon(p.prisma([(-10, -10)] + arco(-10, -10, 20, 0, 90, 12), 'y', 0, 8)); p.anti(0, 0, 0); p.col(-10, 4, 0, 8, -10, 4)
@forma('Placa 1×2 con bisagra de 2 dedos')
def placa_bisagra2(p):
    cuerpo(p, 2, 1, 8); studs(p, 2, 1, 8)
    for z in (-6.2, 6.2): p.pon(p.cil('z', (26, 6, 0), 8, z - 3, z + 3, 16)); p.col(20, 32, 1, 8, z - 2.4, z + 2.4)
    p.lin('HINGEHOLE', (26, 6, 0), (0, 0, 1), 7.6)
@forma('Placa 3×4 con bisagra doble')
def placa_bisagra34(p):  # bisagra en -Z
    cuerpo(p, 4, 3, 8, cz=10); studs(p, 4, 3, 8, cz=10)
    for x in (-20, 20):
        for d in (-6.2, 6.2): p.pon(p.cil('x', (0, 6, -26), 8, x + d - 3, x + d + 3, 16)); p.col(x + d - 2.4, x + d + 2.4, 1, 8, -32, -20)
        p.lin('HINGEHOLE', (x, 6, -26), (1, 0, 0), 7.6)
@forma('Placa 2×3 con hueco 1×1')
def placa_hueco23(p):
    c = [(-20, -10), (0, -10), (20, -10), (20, 10), (-20, 10)]
    _poligono(p, [(-30, -20), (30, -20), (30, 20), (10, 20), (10, 0), (-10, 0), (-10, 20), (-30, 20)], 8, c); p.col(-30, 30, 0, 8, -20, 0); p.col(-30, -10, 0, 8, 0, 20); p.col(10, 30, 0, 8, 0, 20)
@forma('Placa esquina 2×2 redondeada')
def placa_esquina_redonda22(p):  # celda vacía en (+X,-Z); curva en (-X,+Z)
    pl = [(-20, -20), (0, -20), (0, 0), (20, 0), (20, 20)] + arco(0, 0, 20, 90, 180, 10)
    _poligono(p, pl, 8, [(-10, -10), (10, 10)]); p.anti(-10, 0, 10); p.col(-20, 0, 0, 8, -20, 0); p.col(0, 20, 0, 8, 0, 20); p.col(-13, 0, 0, 8, 0, 13)
@forma('Ladrillo curvo 1×2')
def ladrillo_curvo12(p):  # curva hacia +Z
    c = arco(0, 0, 1, 90, 0, 10); pl = [(-10, 0), (-10, 24)] + [(-10 + 20 * x, 6 + 18 * y) for x, y in c[1:]] + [(10, 0)]
    p.pon(p.loft([[(x, y, z) for z, y in pl] for x in (-20, 20)])); p.antis(2, 1, 0); p.col(-20, 20, 0, 12, -10, 10); p.col(-20, 20, 12, 22, -10, 0)
@forma('Curva baja con plataforma 2×{0}')
def curva_plataforma_baja(p, W):  # columna curva en +Z, plataforma con studs en -Z
    x = W * 10; pl = [(0, 0), (0, 8), (-20, 8), (-20, 16), (0, 16), (0, 24)] + [(20 * sin(radians(a)), 6 + 18 * cos(radians(a))) for a in R(9, 91, 9)] + [(20, 0)]
    p.pon(p.loft([[(a, y, z) for z, y in pl] for a in (-x, x)]))
    for a in celdas(W): p.anti(a, 0, 10); p.anti(a, 8, -10); p.stud(a, 16, -10)
    p.col(-x, x, 0, 12, 0, 20); p.col(-x, x, 12, 21, 0, 10); p.col(-x, x, 8, 16, -20, 0)
@forma('Curva baja con plataforma, esquina 2×2')
def curva_plataforma_esquina(p):  # stud en (+X,-Z); curva hacia -X y +Z
    p.pon(p.casco([(-20, 0, -20), (-20, 6, -20), (0, 0, -20), (0, 24, -20), (0, 24, 0), (20, 24, 0), (20, 0, 0), (20, 0, 20), (20, 6, 20), (-20, 0, 20), (-20, 6, 20), (-10, 19, -20), (20, 19, 10), (-10, 19, 10)]))
    p.pon(p.caja(0, 20, 8, 16, -20, 0)); p.stud(10, 16, -10); p.anti(10, 8, -10); p.anti(-10, 0, -10); p.anti(-10, 0, 10); p.anti(10, 0, 10)
    p.col(-20, 0, 0, 6, -20, 20); p.col(0, 20, 0, 6, 0, 20); p.col(-10, 0, 6, 18, -20, 9); p.col(0, 20, 6, 18, 0, 10); p.col(0, 20, 8, 16, -20, 0)
@forma('Arco curvo 1×2×1⅔')
def arco_curvo12(p):  # pie en +Z, voladizo en -Z
    pl = [(-20, 24), (0, 24), (0, 0), (20, 0), (20, 8)] + [(-20 + 40 * cos(radians(a)), 8 + 32 * sin(radians(a))) for a in R(9, 91, 9)]
    p.pon(p.loft([[(a, y, z) for z, y in pl] for a in (-10, 10)])); p.anti(0, 0, 10); p.anti(0, 24, -10); p.col(-10, 10, 0, 21, 0, 15); p.col(-10, 10, 24, 36, -20, 0)
@forma('Ladrillo esquina curva 2×2')
def esquina_curva22(p):  # centro de la curva en (-X,-Z)
    an = []
    for i in R(11):
        a = radians(9 * i); c, s = cos(a), sin(a); an.append([(-20 + r * c, y, -20 + r * s) for r, y in ((20, 0), (40, 0), (40, 6), (38, 13), (33, 19), (27, 22.7), (20, 24))])
    p.pon(p.loft(an)); p.anti(10, 0, -10); p.anti(-10, 0, 10)
    for a in (12, 32, 58, 78): x, z = -20 + 30 * cos(radians(a)), -20 + 30 * sin(radians(a)); p.col(x - 5, x + 5, 0, 14, z - 5, z + 5)
@forma('Ladrillo redondo 1×1')
def ladrillo_redondo11(p): p.pon(p.torno('y', (0, 0, 0), [(4, 24), (4, 4), (6, 4), (6, 0), (8, 0), (8, 4), (9.9, 4), (9.9, 24)], 28)); p.anti(0, 0, 0); p.stud(0, 24, 0, hueco=True); p.col(-7, 7, 0, 24, -7, 7)
@forma('Baldosa redonda 2×2 con stud')
def saltador_redondo22(p): p.pon(_red22(p, 8)); p.stud(0, 8, 0, hueco=True)
@forma('Baldosa redonda 2×2')
def baldosa_redonda22_lisa(p, dec=None):
    p.pon(_red22(p, 8))
    if dec == 'MONEDA':
        for r in (15.5, 10.5): p.trazo(arco(0, 0, r, 0, 360, 36), .6, 'y', 8.06, RELIEVE)
        p.trazo([(-2.6, -6), (2.6, -6), (2.6, 6), (-2.6, 6), (-2.6, -6)], .6, 'y', 8.06, RELIEVE)
@forma('Baldosa esquina 2×2')
def baldosa_esquina(p): _poligono(p, [(-20, -20), (0, -20), (0, 0), (20, 0), (20, 20), (-20, 20)], 8, [(-10, -10), (-10, 10), (10, 10)], st=False); p.col(-20, 0, 0, 8, -20, 20); p.col(0, 20, 0, 8, 0, 20)
@forma('Ladrillo Technic 1×2 con 2 agujeros')
def ladrillo_technic12_2(p):
    b = p.restar(p.caja(-20, 20, 0, 24, -10, 10), [p.caja(-16.4, 16.4, -1, 21, -6.4, 6.4, bis=0)]); p.pon(agujeros_z(p, b, (-10, 10), 14, -10, 10))
    for x in (-10, 10): p.pon(p.tubo('z', (x, 14, 0), 7.6, 6.15, -9.4, 9.4, 24)); p.lin('HOLE', (x, 14, 0), (0, 0, 1), 20)
    p.antis(2, 1, 0); studs(p, 2, 1, 24, True); p.col(-20, 20, 0, 24, -10, 10)
@forma('Ladrillo Technic 1×1')
def ladrillo_technic11(p): p.pon(agujeros_z(p, p.caja(-10, 10, 0, 24, -10, 10), (0,), 14, -10, 10)); p.lin('HOLE', (0, 14, 0), (0, 0, 1), 20); p.anti(0, 0, 0); p.stud(0, 24, 0, hueco=True); p.col(-10, 10, 0, 24, -10, 10)
@forma('Ladrillo 1×1×5')
def ladrillo_columna(p): cuerpo(p, 1, 1, 120); studs(p, 1, 1, 120)
@forma('Baldosa 2×2 con pin')
def baldosa_pin22(p): cuerpo(p, 2, 2, 8); p.pon(p.cil('y', (0, 0, 0), 6, 8, 28, 20)); p.lin('PIN', (0, 18, 0), (0, 1, 0), 20); p.col(-4, 4, 8, 27, -4, 4)
@forma('Rampa 75° 2×2×3')
def rampa75(p):  # studs en -Z, baja hacia +Z
    pl = [(-20, 0), (20, 0), (20, 4), (0, 72), (-20, 72)]; p.pon(p.loft([[(x, y, z) for z, y in pl] for x in (-20, 20)])); studs(p, 2, 1, 72, cz=-10); p.antis(2, 2, 0)
    p.col(-20, 20, 0, 72, -20, 0); p.col(-20, 20, 0, 28, 0, 12); p.col(-20, 20, 28, 50, 0, 6); p.col(-20, 20, 0, 4, 12, 20)
@forma('Placa 3×3 en cruz')
def placa_cruz(p):
    _poligono(p, [(-30, -10), (-10, -10), (-10, -30), (10, -30), (10, -10), (30, -10), (30, 10), (10, 10), (10, 30), (-10, 30), (-10, 10), (-30, 10)], 8, [(0, 0), (-20, 0), (20, 0), (0, -20), (0, 20)]); p.col(-30, 30, 0, 8, -10, 10); p.col(-10, 10, 0, 8, -30, -10); p.col(-10, 10, 0, 8, 10, 30)
@forma('Ladrillo 1×4 con ranura')
def ladrillo_ranura(p):  # ranura en la cara +Z
    s = p.prisma([(-10, 0), (10, 0), (10, 7), (2, 7), (2, 17), (10, 17), (10, 24), (-10, 24)], 'x', -40, 40); p.pon(s); p.antis(4, 1, 0); studs(p, 4, 1, 24); p.col(-40, 40, 0, 7, -10, 10); p.col(-40, 40, 7, 17, -10, 0); p.col(-40, 40, 17, 24, -10, 10)
@forma('Rampa 45° 2×8')
def rampa45_8(p):  # studs en -Z
    pl = [(-20, 0), (20, 0), (20, 4), (0, 24), (-20, 24)]; p.pon(p.loft([[(x, y, z) for z, y in pl] for x in (-80, 80)])); studs(p, 8, 1, 24, cz=-10); p.antis(8, 2, 0); p.col(-80, 80, 0, 24, -20, 0); p.col(-80, 80, 0, 13, 0, 11); p.col(-80, 80, 0, 4, 11, 20)
def _marco(p, X, Z):
    x, z = X * 10, Z * 10; s = p.restar(p.caja(-x, x, 0, 8, -z, z), [p.caja(-x + 20, x - 20, -1, 9, -z + 20, z - 20, bis=0)]); p.pon(s)
    for a in celdas(X):
        for b in celdas(Z):
            if abs(a) > x - 20 or abs(b) > z - 20: p.anti(a, 0, b); p.stud(a, 8, b)
    p.col(-x, x, 0, 8, -z, -z + 20); p.col(-x, x, 0, 8, z - 20, z); p.col(-x, -x + 20, 0, 8, -z + 20, z - 20); p.col(x - 20, x, 0, 8, -z + 20, z - 20)
@forma('Placa 4×4 marco')
def placa_marco44(p): _marco(p, 4, 4)
@forma('Placa 2×6 con 2 esquinas redondas')
def placa_punta26(p):  # esquinas redondas en +Z
    pl = [(-60, -20), (60, -20)] + arco(20, -20, 40, 0, 90, 12)[1:] + arco(-20, -20, 40, 90, 180, 12)[:-1]
    _poligono(p, pl, 8, [(x, -10) for x in celdas(6)] + [(x, 10) for x in celdas(6)[1:-1]]); p.anti(-50, 0, 10); p.anti(50, 0, 10); p.col(-58, 58, 0, 8, -20, -8); p.col(-46, 46, 0, 8, -8, 10); p.col(-30, 30, 0, 8, 10, 18)
@forma('Placa 2×6×⅔ con 4 studs laterales')
def placa_lateral26(p):
    p.pon(p.caja(-60, 60, 0, 8, -20, 20)); p.pon(p.caja(-40, 40, 8, 16, 0, 20)); p.antis(6, 2, 0)
    for x in celdas(6):
        p.stud(x, 8, -10); p.stud(x, 16 if abs(x) < 40 else 8, 10)
        if abs(x) < 40: p.stud(x, 10, 20, eje=(0, 0, 1), hueco=True)
    p.col(-60, 60, 0, 8, -20, 20); p.col(-40, 40, 8, 16, 0, 20)
@forma('Placa 4×6 con studs en 3 bordes')
def placa_borde46(p):
    cuerpo(p, 6, 4, 8); studs(p, 4, 1, 8, cz=-30)
    for x in (-50, 50): studs(p, 1, 4, 8, cx=x)
@forma('Arco 1×3')
def arco13(p):
    s = p.restar(p.caja(-30, 30, 0, 24, -10, 10), [p.cil('z', (0, 0, 0), 10, -11, 11, 32)]); p.pon(s); studs(p, 3, 1, 24); p.anti(-20, 0, 0); p.anti(20, 0, 0); p.col(-30, -10, 0, 24, -10, 10); p.col(10, 30, 0, 24, -10, 10); p.col(-10, 10, 13, 24, -10, 10)
@forma('Rampa 18° 2×1')
def rampa18(p, dec=None):  # sube hacia +X; impreso en la cara +Z
    _perfil(p, [(-20, 0), (20, 0), (20, 15), (18, 16), (10, 15), (-20, 3)], 1, (), [(-20, 20, 0, 3), (0, 20, 3, 10)]); p.antis(2, 1, 0)
    if dec: _rotulo(p, dec, 5, 7, 10.06, 24, 5.6, 1.1, 'z', AZUL, 20)
@forma('Cristal 1×6×6')
def cristal66(p): p.pon(p.caja(-56, 56, 0, 133.5, -2, 2)); p.col(-55, 55, 1, 132, -2, 2); p._c('VIDRIO', (0, 0, 0), (0, -1, 0), 4)
@forma('Marco de ventana 1×6×6')
def marco_ventana66(p):
    p.pon(p.caja(-60, 60, 0, 8, -10, 10)); p.pon(p.caja(-60, 60, 138, 144, -10, 10)); p.antis(6, 1, 0); studs(p, 6, 1, 144, True); p.col(-60, 60, 0, 5, -10, 10); p.col(-60, 60, 139, 144, -10, 10); p._c('RANURA', (0, 5, 1), (0, 1, 0), 4)
    for x in (-58, 58): p.pon(p.caja(x - 2, x + 2, 8, 138, -10, 10)); p.col(x - 2, x + 2, 5, 139, -8, 8)
@forma('Placa 1×2 con pin de rueda')
def placa_pin_rueda(p): cuerpo(p, 2, 1, 8); studs(p, 2, 1, 8); p.pon(p.cil('z', (0, 4, 0), 4, 10, 24, 16)); p.pon(p.cil('z', (0, 4, 0), 6, 9, 11, 16)); p.lin('AXLE', (0, 4, 18), (0, 0, 1), 10); p.col(-3, 3, 2, 7, 11, 13)
@forma('Neumático liso')
def neumatico(p, aro=0): p.pon(p.torno('z', (0, 18, 0), [(10.5, -5.5), (18, -5.5), (18, 5.5), (10.5, 5.5)], 32)); [p.col(a, b, c, d, -5, 5) for a, b, c, d in ((-17, -11, 12, 24), (11, 17, 12, 24), (-6, 6, 1, 7), (-6, 6, 29, 35))]; aro and p.lin('TUBEHOLE', (0, 18, 0), (0, 0, 1), 11)
@forma('Escuadra 2×1 – 2×1 centrada')
def esc_panel(p):  # placa con studs tumbada en X y panel vertical en el extremo +X
    cuerpo(p, 2, 1, 8, cx=-4); studs(p, 2, 1, 8, cx=-4); p.pon(p.caja(16, 24, -16, 24, -10, 10)); p.col(16, 24, -16, 24, -10, 10)
    for y in (-6, 14): p.anti(24, y, 0, (1, 0, 0))

# --- sin pieza LDraw (modelo propio, `blender` en ldraw.tsv) ---
@forma('Disco 1,5×1,5 con stud')
def disco15(p): p.pon(p.torno('y', (0, 0, 0), [(0, 3), (6, 3), (6, 0), (9.5, 0), (9.5, 3), (13.6, 3.6), (14.2, 4.4), (14.2, 7.4), (13.6, 8), (0, 8)], 36)); p.anti(0, 0, 0); p.stud(0, 8, 0, hueco=True); p.col(-6.5, 6.5, 0, 3, -6.5, 6.5); p.col(-10, 10, 3, 8, -10, 10)
@forma('Botón redondo')
def boton(p): p.pon(p.torno('y', (0, 0, 0), [(0, 9), (6, 9), (6, 0), (9, 0), (9, 8), (14.5, 8), (14.5, 0), (17, 0), (17, 11), (16.4, 13.3), (14.5, 15), (11, 15.8), (0, 16)], 40)); p.anti(0, 0, 0); p.col(-7, 7, 0, 15, -7, 7); p.col(-12, 12, 9, 15, -12, 12); p.col(-16, 16, 9, 13, -5, 5); p.col(-5, 5, 9, 13, -16, 16)
def _alt(x, z): d = max(0, sqrt((x + 40) ** 2 + (z + 40) ** 2) - 76); return 24 - 14 * (d / 24) ** 2
@forma('Rejilla de altavoz 4×4')
def altavoz(p):  # esquina redonda en (+X,+Z)
    def borde(k):
        pl = [(-40, -40)] + [(-40 + 8 * i, -40) for i in R(1, 10)] + [(40, -40)] + [(40, -40 + 7 * i) for i in R(1, 6)] + arco(-2, -2, 42, 0, 90, 16) + [(-5 - 7 * i, 40) for i in R(0, 5)] + [(-40, 40)] + [(-40, 40 - 8 * i) for i in R(1, 10)]
        return [((x + .001) * k, (z + .001) * k) for x, z in pl]
    an = [[(x, 0, z) for x, z in borde(.9985)]] + [[(x, _alt(x, z), z) for x, z in borde(k)] for k in (.9985, .9, .78, .6, .4, .2, .02)]
    hu = p.prisma([(-36.4, -36.4), (36.4, -36.4), (36.4, 0)] + arco(-2, -2, 38.4, 5, 85, 12) + [(0, 36.4), (-36.4, 36.4)], 'y', -1, 8, bis=0)
    ra = []
    for i in R(6):
        x, z = 16.5 - 10.4 * i, -24 + 5.7 * i; d = (.465, .885); n = (-.885, .465); w = 1.1; L = 36
        ra.append(p.prisma([(x + n[0] * w, z + n[1] * w), (x - n[0] * w, z - n[1] * w), (x + d[0] * L - n[0] * w, z + d[1] * L - n[1] * w), (x + d[0] * L + n[0] * w, z + d[1] * L + n[1] * w)], 'y', 12.5, 30, bis=0))
    p.pon(p.restar(p.loft(an), [hu, p.caja(-41, 20, -1, 8, -41, -36, bis=0), p.caja(-41, -36, -1, 8, -41, 20, bis=0)] + ra))
    for x in celdas(3):  # agarre inferior de la placa 3×3 redonda
        for z in celdas(3):
            if not (x == 20 and z == 20): p.anti(x - 10, 8, z - 10); p.pon(p.tubo('y', (x - 10, 0, z - 10), 8, 6, 5, 8.2, 16)) if (x + z) % 40 == 20 else None
    p.anti(30, 0, -30); p.anti(-30, 0, 30); _rotulo(p, 'B', -19, -33, 24.06, 0, 6, 1.1, 'y', AZUL, 62)
    p.col(-40, 30, 9, 14, -40, 30); p.col(-40, 20, 14, 22, -40, 20); p.col(37, 40, 0, 9, -40, 0); p.col(-40, 0, 0, 9, 37, 40)
@forma('Pantalla {0}')
def pantalla(p, dec):  # lámina con impreso; la imagen es una simplificación
    pl = arco(63, 63, 6, 0, 90, 5) + arco(-63, 63, 6, 90, 180, 5) + arco(-63, -63, 6, 180, 270, 5) + arco(63, -63, 6, 270, 360, 5); p.pon(p.prisma(pl, 'y', 0, 1.5, bis=.2)); p.col(-67, 67, 0, 1.5, -67, 67)
    y = 1.56; q = lambda x0, x1, z0, z1, m, n=1: _rect(p, x0, x1, z0, z1, y + .04 * n, m); q(-56, 56, -58, 42, OL1, 0)
    _rotulo(p, '2025 THE LEGO GROUP', -10, 58, y, 60, 3, .4, 'y', 1); _rotulo(p, 'Nintendo', 45, 58, y, 22, 3, .4, 'y', 1)
    if dec == 'NINTENDO': _rotulo(p, 'Nintendo', 0, -8, y + .04, 66, 11, 2.2, 'y', OL4); p.trazo([(-30, -44), (30, -44)], .5, 'y', y + .04, OL3); p.trazo([(-30, -40), (30, -40)], .5, 'y', y + .04, OL3)
    if dec == 'MARIO':
        _rotulo(p, 'MARIO-01', -30, -54, y + .04, 44, 4, .9, 'y', OL4); _rotulo(p, 'WORLD TIME', 25, -54, y + .04, 56, 4, .9, 'y', OL4); _rotulo(p, '2300  0-33', -26, -48, y + .04, 50, 4, .9, 'y', OL4); _rotulo(p, '1-1  299', 30, -48, y + .04, 42, 4, .9, 'y', OL4)
        q(-56, 56, -43, -36, OL3); q(-56, 56, -36, -32, OL2); q(-56, 56, 32, 42, OL3); q(-56, 56, 28, 32, OL4); q(36, 56, 6, 28, OL2); q(34, 56, 3, 6, OL4)  # marcador, suelo y colina
        q(-48, -34, 16, 28, OL3); q(-50, -32, 13, 17, OL4)  # tubería
        for i in R(5): q(-6 - 2.2 * i, 6 + 2.2 * i, -20 + 5 * i, -16.6 + 5 * i, OL4)  # pirámide
        p.trazo([(-8, 2), (-22, 28)], .7, 'y', y + .04, OL4); p.trazo([(9, 2), (34, 10)], .7, 'y', y + .04, OL4); p.trazo([(-24, 6), (-24, 28)], 1, 'y', y + .04, OL4); p.trazo([(-30, 4), (-18, 8)], 1, 'y', y + .04, OL4)
        for i in R(3):
            for j in R(3): q(2 + 7 * i, 8 + 7 * i, 7 + 7 * j, 13 + 7 * j, OL4); q(3.6 + 7 * i, 6.4 + 7 * i, 8.6 + 7 * j, 11.4 + 7 * j, OL2, 2)
        q(14, 34, -26, -23, OL3); q(18, 30, -29, -26, OL3); q(-14, -8, 22, 28, OL4); q(27, 32, 22, 28, OL4)  # nube y personajes
    if dec == 'ZELDA':
        q(-56, 56, -58, -14, OL3)
        for i, h in enumerate((8, 11, 9, 6, 7, 10, 16, 24, 30, 27, 20, 26, 34, 38)): q(-56 + 8 * i, -48 + 8 * i, -8 - h, -4, OL1, 2)  # nubes
        for i, h in enumerate((14, 17, 15, 11, 7, 4, 3, 3, 3, 5, 9, 14, 18, 16)): q(-56 + 8 * i, -48 + 8 * i, -6 - h, 4, OL4, 3)  # árboles
        q(-56, 56, 2, 14, OL3, 4); q(-56, 56, 14, 42, OL2, 4); q(-56, 56, 36, 42, OL1, 5)
        for i in R(4): p.trazo([(-54 + 9 * k, 17 + 6 * i + (k % 2) * 2) for k in R(13)], .8, 'y', y + .22, OL1 if i % 2 else OL3)
        for x, z in ((-34, 27), (-4, 24), (4, 22), (30, 27)): q(x - 5, x + 5, z - 3, z + 4, OL4, 6); q(x - 2.5, x + 2.5, z - 7, z - 3, OL4, 6)

# --- Ferrari 488 Pista (42235) y Luffy (40799): piezas sin equivalente en LDraw, medidas sobre el manual a escala y sobre sus parientes de LDraw ---
def _nudo(p, x, y, z, eje, largo, dy=0):  # extremo redondo con agujero de pin (o dos apilados a 20)
    pl = [(u + (0 if eje == 'z' else 0), v) for v, u in capsula(dy, 9)] if dy else arco(0, 0, 9, 0, 337.5, 15); c = {'x': (z, y), 'z': (x, y)}[eje]; a, b = {'x': x, 'z': z}[eje] - largo / 2, {'x': x, 'z': z}[eje] + largo / 2
    m = y + dy / 2; hu = [p.cil(eje, (x, y + d, z), 6.1, a - 1, b + 1, 24, 0) for d in ((0, 20) if dy else (0,))]
    p.pon(p.restar(p.prisma([(c[0] + u, m + v) for u, v in pl], eje, a + .1, b - .1, .3), hu)); ax = (1, 0, 0) if eje == 'x' else (0, 0, 1)
    for d in ((0, 20) if dy else (0,)): p.lin('HOLE', (x, y + d, z), ax, largo)
    if eje == 'x': p.col(a, b, y - 8, y + 8 + dy, z - 8, z + 8)
    else: p.col(x - 8, x + 8, y - 8, y + 8 + dy, a, b)
def _panel39(p, s):  # como el 5427 (3×9×2), con los nudos en el borde x = 20·s en vez de centrados
    h = lambda z: 38 - 13.2 * (z / 66) ** 2; an = []
    for i in R(25):
        z = -78 + 6.5 * i; y = h(z); g = min(5, 5 if abs(z) < 70 else 3.4)
        an.append([(-29.9, y - g, z), (29.9, y - g, z), (29.9, y - 1, z), (28.6, y, z), (-28.6, y, z), (-29.9, y - 1, z)])
    hu = [p.caja(20 * s - 10.2, 20 * s + 10.2, -5, 60, *(sorted((k * 70, k * 95))), bis=0) for k in (-1, 1)]
    p.pon(p.restar(p.loft(an, .3), hu))
    for k in (-1, 1):
        _nudo(p, 20 * s, 9, 80 * k, 'x', 20); a, b = sorted((20 * s - 9.8, 20 * s + 9.8)); z0, z1 = 80 * k, 66 * k
        p.pon(p.loft([[(x, 13, z0 - 6 * k), (x, 17.8, z0 - 2 * k), (x, h(z1), z1), (x, h(z1) - 5, z1)] for x in (a, b)], .2))
    for i in R(7): z = -60 + 20 * i; y0, y1 = sorted((h(z - 9), h(z + 9))); p.col(-29, 29, min(y0, y1) - 3.5, h(max(0, abs(z) - 9)) - .5, z - 10, z + 10)
@forma('Panel curvo 3×9×2 n.º 57')
def panel_57(p): _panel39(p, -1)
@forma('Panel curvo 3×9×2 n.º 56')
def panel_56(p): _panel39(p, 1)
@forma('Aleta de rueda 3×9 n.º 45')
def aleta_45(p):  # z = largo; +X = lado del carril; arriba dos agujeros en X, abajo dos parejas de agujeros a lo largo
    ar = lambda z: 59 + 24 * sqrt(max(0, 1 - (z / 104) ** 2)) - 11; ab = lambda z: 2 + 56 * sqrt(max(0, 1 - (z / 76) ** 2)); an = []
    for i in R(31):
        z = -84 + 5.6 * i; t = ar(z); b = min(ab(z), t - 16); m = (t + b) / 2 + 5
        an.append([(-29.8, t, z), (-29.8, t - 4.6, z), (-6, t - 6, z), (11, m - 4, z), (15.5, b, z), (19.8, b, z), (17.4, m, z), (8, t - 5, z), (-6, t - .8, z)])
    hu = [p.caja(-31, -9.6, 20, 200, *sorted((69.8 * k, 100 * k)), bis=0) for k in (-1, 1)] + [p.caja(-.2, 21, -5, 39.5, *sorted((69.8 * k, 100 * k)), bis=0) for k in (-1, 1)]
    p.pon(p.restar(p.loft(an), hu))
    for k in (-1, 1): _nudo(p, -20, 49, 80 * k, 'x', 20); _nudo(p, 10, 9, 80 * k, 'z', 20, 20)
    for i in R(7): z = -60 + 20 * i; t = min(ar(z - 9), ar(z + 9)); b = max(ab(z - 9), ab(z + 9)); p.col(-29, 6, t - 5, t - .5, z - 10, z + 10); p.col(12, 18, min(b, t - 14), max(t - 12, b + 4), z - 10, z + 10)
@forma('Asiento curvo 3×5')
def asiento(p):  # respaldo inclinado y banqueta; nudo de pin en cada extremo
    ej = [(-42, 13), (-34, 24), (-25, 41), (-19, 50), (-9, 54), (8, 54), (24, 51.5), (36, 46), (42, 41)]; an = []
    for i, (z, y) in enumerate(ej):
        a, b = ej[max(0, i - 1)], ej[min(len(ej) - 1, i + 1)]; dz, dy = b[0] - a[0], b[1] - a[1]; l = sqrt(dz * dz + dy * dy); nz, ny = -dy / l * 5, dz / l * 5
        an.append([(-29.9, y, z), (29.9, y, z), (29.9, y + ny * .8, z + nz * .8), (28.7, y + ny, z + nz), (-28.7, y + ny, z + nz), (-29.9, y + ny * .8, z + nz * .8)])
    hu = [p.caja(-40, -10.2, -5, 27, -60, -30, bis=0), p.caja(10.2, 40, -5, 27, -60, -30, bis=0), p.cil('x', (0, 9, -40), 8.8, -40, 40, 24, 0), p.cil('x', (0, 39, 40), 8.8, -40, 40, 24, 0)]
    p.pon(p.restar(p.loft(an), hu)); _nudo(p, 0, 9, -40, 'x', 20); _nudo(p, 0, 39, 40, 'x', 20)
    p.col(-29, 29, 29, 39, -35, -27); p.col(-29, 29, 39, 50, -28, -20); p.col(-29, 29, 50, 57, -20, 26); p.col(-29, 29, 50, 54, 26, 36)
@forma('Panel curvo 5×2×1 con 3 agujeros')
def panel_curvo5(p):
    q = [(20, 9), (17, 2), (10, 0), (3, 3), (0, 9), (3, 14), (-10, 25), (-14, 31), (-12, 34), (0, 32), (12, 24), (18, 15)]
    s = p.prisma(q, 'x', -49.9, 49.9, .3); hu = [p.prisma([(10 + u, 9 + v) for u, v in cruz(6.2, 2.1)], 'x', *sorted((x, x - 21 * (1 if x > 0 else -1))), bis=0) for x in (-51, 51)]
    c = p.prisma([(u, 9 + v) for u, v in capsula(40, 9)], 'z', .5, 19.9, .3); ag = lambda: [p.cil('z', (x, 9, 0), 6.1, -30, 40, 24, 0) for x in (-20, 0, 20)]
    p.pon(p.restar(s, hu + [p.prisma([(u, 9 + v) for u, v in capsula(40, 9.2)], 'z', -40, 60, 0)])); p.pon(p.restar(c, ag()))
    p.pon(p.prisma([(1, 13), (-10, 25), (-14, 31), (-12, 34), (0, 32), (12, 24), (17, 18.2), (3, 18.2)], 'x', -29, 29, .2))
    for x in (-40, 40): p.lin('AXHOLE', (x, 9, 10), (1, 0, 0), 20)
    for x in (-20, 0, 20): p.lin('HOLE', (x, 9, 10), (0, 0, 1), 20)
    p.col(-49, 49, 2, 17, 2, 18); p.col(-49, 49, 20, 30, -9, 8)
@forma('Horquilla 3×3 con 5 agujeros')
def horquilla33(p):  # brazos hacia -X con dos agujeros cada uno; agujero central en el puente
    pl = [(-20, 9 + 20)] ; b = lambda s: [(29, 0), (29, s * 12), (14, s * 29.9), (-20, s * 29.9)]
    s = p.prisma([(29.9, -12), (29.9, 12), (13, 29.9)] + [(-20 - 9 * sin(radians(a)), 20.9 + 9 * cos(radians(a))) for a in R(0, 91, 15)][:0] + [(-20, 29.9), (-29, 29.9), (-29, 10.1), (10.1, 10.1), (10.1, -10.1), (-29, -10.1), (-29, -29.9), (-20, -29.9), (13, -29.9)], 'y', 0, 18, 0)
    re = [p.restar(p.caja(-31, -20, -1, 19, -31, 31, bis=0), [p.cil('z', (-20, 9, 0), 9, -32, 32, 32, 0)])]
    p.pon(p.restar(s, re + [p.cil('z', (x, 9, 0), 6.1, -40, 40, 24, 0) for x in (-20, 0)] + [p.cil('x', (0, 9, 0), 6.1, 0, 40, 24, 0)]))
    for z in (-20, 20):
        for x in (-20, 0): p.lin('HOLE', (x, 9, z), (0, 0, 1), 20)
        p.col(-28, 12, 1, 17, z - 9, z + 9)
    p.lin('HOLE', (20, 9, 0), (1, 0, 0), 20); p.col(11, 29, 1, 17, -20, 20)
@forma('Disco excéntrico')
def leva_disco(p):  # eje a 5 del centro del disco
    cz = p.prisma([(u, 20 + v) for u, v in cruz(6.2, 2.1)], 'z', -20, 20, bis=0)
    b = p.torno('z', (0, 25, 0), [(0, -4), (22, -4), (25, -3), (25, 3), (22, 4), (0, 4)], 48); p.pon(p.restar(b, [cz]))
    cz = p.prisma([(u, 20 + v) for u, v in cruz(6.2, 2.1)], 'z', -20, 20, bis=0); p.pon(p.restar(p.cil('z', (0, 20, 0), 9, -9.8, 9.8, 28), [cz]))
    p.pon(p.tubo('z', (0, 25, 0), 18, 16.4, -5, 5, 40)); p.lin('AXHOLE', (0, 20, 0), (0, 0, 1), 20); p.col(-15, 15, 10, 40, -3.4, 3.4); p.col(-7, 7, 13, 27, -10, 10)
@forma('Pistón 2L')
def piston(p):  # resbala por los agujeros de pin; cabeza estriada en -X y horquilla en +X
    s = p.torno('x', (0, 6, 0), [(0, -20), (4.6, -20), (5.9, -18.6), (5.9, -15.4), (5.1, -15), (5.1, -14), (5.9, -13.6), (5.9, -10.4), (5.1, -10), (5.1, -9), (5.9, -8.6), (5.9, 19), (5.2, 20), (0, 20)], 28)
    p.pon(p.restar(s, [p.caja(5, 22, -1, 13, -1.7, 1.7, bis=0)])); p.lin('PIN', (0, 6, 0), (1, 0, 0), 40)
@forma('Placa redonda 1×1 con ala')
def placa_redonda_ala(p):
    p.pon(p.torno('y', (0, 0, 0), [(0, 5), (6, 5), (6, 0), (12.6, 0), (13.3, .7), (13.3, 3.3), (12.6, 4), (10, 4.6), (9.9, 7.6), (9.5, 8), (0, 8)], 40)); p.anti(0, 0, 0); p.stud(0, 8, 0, hueco=True); p.col(-9.4, 9.4, 0, 3.6, -9.4, 9.4); p.col(-7, 7, 0, 8, -7, 7)
@forma('Eje 4,5L con tope')
def eje_tope_45(p):  # tope a 1L del extremo
    for a, b in ((-45, -25), (-25, 45)): _eje(p, a, b)
    p.pon(p.cil('x', (0, 6, 0), 7.2, -25, -22, 24)); p.pon(p.cil('x', (0, 6, 0), 5.9, -22, -12, 20))
def _imp_ojo(p): p.trazo([(-4.4, -1.5), (-1.2, -1.5)], 4.4, 'y', 8.06, 3); p.trazo([(-2.8, -3.4), (-2.8, .4)], 3.4, 'y', 8.07, 3); p.trazo([(3.9, 3), (4.7, 3)], 2.6, 'y', 8.06, 3)
def _imp_cicatriz(p): p.trazo([(24, -4), (29, 1), (31, 6)], 1.1, 'y', 8.06, RELIEVE); p.trazo([(25, 3), (30, -2)], .8, 'y', 8.07, RELIEVE); p.trazo([(28, 6), (33, 2)], .8, 'y', 8.07, RELIEVE)
def _imp_chaleco(p):  # escote en -Z, tres botones y el borde del fajín
    for i in R(12): w = 17 * (1 - i / 12); p.trazo([(-w, -18.6 + 1.7 * i), (w + .01, -18.6 + 1.7 * i)], 1.9, 'y', 8.06, 12)
    p.trazo([(-18, -19.5), (0, 2), (18, -19.5)], .9, 'y', 8.09, 1); p.trazo([(0, 2), (0, 15)], .7, 'y', 8.09, 1)
    for z in (5, 9, 13): p.trazo([(3, z), (3.6, z)], 2.2, 'y', 8.09, 13)
    p.trazo([(-39, 17.6), (39, 17.6)], 2.6, 'y', 8.07, 4)
IMPRESOS.update(OJO=_imp_ojo, CICATRIZ=_imp_cicatriz, CHALECO=_imp_chaleco); _redonda_lisa = baldosa_redonda11
@forma('Baldosa redonda 1×1')
def baldosa_redonda11(p, dec=None):
    _redonda_lisa(p)
    if dec: IMPRESOS[dec](p)

# ==================== formas de los sets 11389 y 71438 ====================
@forma('Soporte redondo 1×1 con 4 barras')
def soporte_4barras(p):  # barra abajo, cuerpo redondo con stud hueco y cuatro barras hacia arriba
    _barra(p, 'y', (0, 0, 0), 0, 21); p.pon(p.torno('y', (0, 0, 0), [(4.05, 20), (8, 20), (9.9, 23), (9.9, 32), (4.05, 32)], 28)); p.stud(0, 32, 0, hueco=True); p.lin('BAR', (0, 10, 0), (0, 1, 0), 20); p.col(-7, 7, 20, 32, -7, 7)
    for x in (-8.6, 8.6):
        for z in (-8.6, 8.6): _barra(p, 'y', (x, 0, z), 24, 64); p.lin('BAR', (x, 52, z), (0, 1, 0), 24); p.col(x - 2.6, x + 2.6, 24, 40, z - 2.6, z + 2.6)
@forma('Ladrillo bajo 1×2 con horquilla de ejes')
def ladrillo_horquilla(p):  # 2 studs detrás y dos brazos hacia +Z con agujero en cruz
    b = p.restar(p.caja(-20, 20, 0, 16, -25, -5), [p.caja(-16.4, 16.4, -1, 13, -21.4, -8.6, bis=0)]); p.pon(b); p.antis(2, 1, 0, cz=-15); studs(p, 2, 1, 16, True, cz=-15); p.col(-20, 20, 0, 16, -25, -5)
    for x in (-15, 15):
        s = p.loft([[(k, y, z) for y, z in [(16, -6), (0, -6)] + [(8 - 8 * cos(radians(a)), 17 + 8 * sin(radians(a))) for a in R(0, 181, 15)]] for k in (x - 5, x + 5)], .5)
        p.pon(p.restar(s, [p.loft([[(k, 8 + v, 17 + u) for u, v in cruz(6.2, 2.1)] for k in (x - 7, x + 7)])])); p.lin('AXHOLE', (x, 8, 17), (1, 0, 0), 10); p.col(x - 5, x + 5, 0, 16, -5, 24.5)
@forma('Tubo de eje {0}L')
def tubo_eje(p, n):
    L = n * 10; s = p.torno('x', (0, 9, 0), [(0, -L), (7.6, -L), (7.6, -L + 26), (8.9, -L + 29), (8.9, L - 1), (8.2, L), (0, L)], 32)
    p.pon(p.restar(s, [p.prisma([(a, b + 9) for a, b in cruz(6.2, 2.1)], 'x', -L - 1, L + 1, bis=0)])); p.lin('AXHOLE', (0, 9, 0), (1, 0, 0), 2 * L); p.col(-L, L, 1.5, 16.5, -7.5, 7.5)
@forma('Placa redonda 2×2 con rueda')
def placa_redonda_rueda(p):  # por debajo, el cubo donde se mete el neumático
    p.pon(p.cil('y', (0, 0, 0), 19.9, 12, 20, 40)); studs(p, 2, 2, 20, True); p.pon(p.torno('y', (0, 0, 0), [(0, 0), (10.6, 0), (11.2, .8), (10.4, 1.6), (10.4, 10.4), (11.4, 12.2), (0, 12.2)], 32)); p.lin('TUBE', (0, 6, 0), (0, 1, 0), 11)
    p.col(-14, 14, 12, 20, -14, 14); p.col(-19, 19, 12, 20, -5, 5); p.col(-5, 5, 12, 20, -19, 19); p.col(-7, 7, 0, 12, -7, 7)
@forma('Ladrillo bajo 2×2 estriado')
def placa_rayada22(p):
    an = []
    for i in R(5): an += [(19.9, .2 + 3.2 * i), (19.9, 2.4 + 3.2 * i), (18.9, 2.7 + 3.2 * i), (18.9, 3.1 + 3.2 * i)]
    p.pon(p.restar(p.loft([[(-r, y, -r), (r, y, -r), (r, y, r), (-r, y, r)] for r, y in an[:-2] + [(19.9, 16)]]), [p.caja(-15.5, 15.5, -1, 13.2, -15.5, 15.5, bis=0)])); p.pon(p.tubo('y', (0, 0, 0), 8, 6, .5, 13.4, 20)); p.antis(2, 2, 0); studs(p, 2, 2, 16); p.col(-20, 20, 0, 16, -20, 20)
@forma('Ladrillo redondeado 1×2 con 2 barras')
def ladrillo_redondo12(p):  # dos placas redondeadas unidas por dos barras verticales donde se cogen los clips
    p.pon(p.restar(p.prisma(capsula(20, 9.9), 'y', 0, 7), [p.prisma(capsula(20, 6.3), 'y', -1, 5, bis=0)])); p.pon(p.prisma(capsula(20, 9.9), 'y', 17, 24)); p.pon(p.cil('y', (0, 0, 0), 3.2, .3, 6, 12))
    for x in (-10, 10): _barra(p, 'y', (x, 0, 0), 6, 18); p.lin('BAR', (x, 12, 0), (0, 1, 0), 10)
    p.antis(2, 1, 0); studs(p, 2, 1, 24, True)
    for a, b in ((0, 7), (17, 24)): p.col(-17, 17, a, b, -7.5, 7.5); p.col(-10, 10, a, b, -10, 10)
@forma('Panel en cuña 3×5 con 2 clips')
def ventana_mapa(p):  # lámina en el plano XY; los clips, a 3 studs, abrazan una barra vertical en x=-41
    pl = [(-33, 18), (-33, 82), (-19, 99.5), (49, 69), (49, 31), (-19, .5)]; p.pon(p.prisma(pl, 'z', -2, 2)); p.col(-31, -2, 12, 88, -2, 2); p.col(-2, 24, 12, 88, -2, 2); p.col(24, 48, 26, 74, -2, 2)
    for y in (20, 80): p.pon(p.restar(p.cil('y', (-41, 0, 0), 6.2, y - 4, y + 4, 24), [p.cil('y', (-41, 0, 0), 4, y - 5, y + 5, 20, bis=0), p.caja(-49, -43, y - 5, y + 5, -2.9, 2.9, bis=0)])); p.pon(p.caja(-36, -31, y - 4, y + 4, -2, 2)); p.lin('BARHOLE', (-41, y, 0), (0, 1, 0), 8)
    import random; z = random.Random(4); T = lambda q, w, m: p.trazo(q, w, 'z', 2.06, m)
    for x0, x1, y0, y1, m in ((-26, -8, 78, 90, 13), (-5, 12, 66, 84, 2), (15, 32, 60, 74, 2), (-28, -10, 56, 74, 2), (-28, -14, 30, 52, 1), (-28, -20, 16, 27, 13), (-16, 0, 12, 27, 2), (-10, 2, 32, 62, 2), (5, 11, 20, 60, 13), (15, 30, 38, 56, 2), (34, 45, 36, 62, 2)):
        for i in R(5):
            v = y0 + 1.5 + (y1 - y0 - 3) * (i + .5) / 5; a, b = sorted((z.uniform(x0, (x0 + x1) / 2), z.uniform((x0 + x1) / 2, x1))); T([(a, v), (b, v)], (y1 - y0) / 6 if m == 13 else 1.5, m)
        T([(x0, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0)], .7, m)
@forma('Aro 15×15 con 6 agujeros')
def aro15(p):  # dos agujeros en cruz enfrentados y cuatro redondos, a 14 studs de diámetro
    s = p.torno('y', (0, 0, 0), [(130.2, 0), (149.8, 0), (149.8, 20), (146.5, 20), (146.5, 16.5), (133.5, 16.5), (133.5, 20), (130.2, 20)], 96)
    for i in R(6):
        a = radians(60 * i); c = (140 * cos(a), 0, 140 * sin(a)); p.pon(p.torno('y', c, [(6.15, 16), (8, 16), (8, 20), (6.15, 20)], 24)); u = (cos(a), sin(a))
        s = p.restar(s, [p.cil('y', c, 6.15, -1, 21, 24, bis=0)] if i % 3 else [p.loft([[(c[0] + q * u[0] - v * u[1], y, c[2] + q * u[1] + v * u[0]) for q, v in cruz(6.2, 2.1)] for y in (-1, 21)])])
        p.lin('HOLE' if i % 3 else 'AXHOLE', (c[0], 10, c[2]), (0, 1, 0), 20)
    p.pon(s)
    for i in R(60): a = radians(6 * i); x, z = 140 * cos(a), 140 * sin(a); p.col(x - 7.2, x + 7.2, 0, 20, z - 7.2, z + 7.2)
@forma('Garra segmentada con clip')
def garra_clip(p):  # clip abajo, tres tramos que se curvan hacia +X
    an = [(-5, 3, 8), (-4, 12, 7.6), (1, 24, 6.8), (8, 34, 5.8), (12, 44, 4.2), (12.5, 50, 2.4)]
    for (x, y, r), (u, v, q) in zip(an, an[1:]): p.pon(p.casco([(a + k * w, b - .25 * k * w, z * e) for a, b, w, e in ((x, y, r, 5), (u, v, q, 5 if q > 3 else 3)) for k in (-1, 1) for z in (-1, 1)], .5))
    p.pon(p.restar(p.cil('z', (-7, -3, 0), 7, -5, 5, 24), [p.cil('z', (-7, -3, 0), 4, -6, 6, 20, bis=0), p.caja(-16, -7, -5.8, -.2, -6, 6, bis=0)])); p.lin('BARHOLE', (-7, -3, 0), (0, 0, 1), 10); p.col(-10, 4, 5, 22, -4.5, 4.5); p.col(0, 14, 22, 48, -4.5, 4.5)

def _disco(p, x, z, r, y, mat, plano='y'):  # círculo lleno a base de tiras
    n = max(4, int(r / .7))
    for i in R(n): v = -r + 2 * r * (i + .5) / n; h = sqrt(max(r * r - v * v, .01)); w = 2 * r / n + .05; a = max(h - w / 2, .05); p.trazo([(x - a, z + v), (x + a, z + v)], w, plano, y, mat)
def _imp_rojo1(p): _disco(p, -1, 0, 5.4, 8.05, ROJO); _disco(p, -1, 0, 2.4, 8.09, 1); _disco(p, 6.6, 0, 1.2, 8.06, 13)
def _imp_cuadro(p): _rect(p, -5.4, 5.4, -5.4, 5.4, 8.05, 2); p.trazo([(-6.2, -6.2), (6.2, -6.2), (6.2, 6.2), (-6.2, 6.2), (-6.2, -6.2)], 1.5, 'y', 8.07, 13)
def _imp_aro(p): p.trazo(arco(0, 0, 10.4, 0, 360, 40), 4, 'y', 8.06, 13)
def _imp_rayas(p):
    _rect(p, -17, 17, -17, 17, 8.05, 3)
    for i in R(5):
        x = -13.5 + 5.6 * i; p.trazo([(x, -13.5), (x, 13.5 if i < 3 else 5)], 1.5, 'y', 8.08, ROJO); p.trazo([(x + 2, -13.5), (x + 2, 13.5 if i < 3 else 5)], 1.1, 'y', 8.08, AZUL)
    _disco(p, 10, 11, 4.6, 8.08, RELIEVE); p.trazo([(7.4, 11), (12.6, 11)], .9, 'y', 8.11, 3)
def _imp_hailmary(p):
    _rotulo(p, 'THE HAIL MARY', -19, -10, 8.06, 68, 8, 1.3, 'y', 3)
    for i, (a, b) in enumerate(((22, 14), (20, 24), (26, 20))): z = -1 + 5.4 * i; p.trazo([(-53, z), (-53 + a, z)], 1.3, 'y', 8.06, 3); p.trazo([(-25, z), (-25 + b, z)], 1.3, 'y', 8.06, 3)
    p.trazo(arco(38, 0, 13, 0, 360, 32), 1.2, 'y', 8.06, 13); p.trazo(arco(38, 0, 11, 20, 160, 12), 2.2, 'y', 8.07, ROJO); p.trazo([(30, 8), (46, -8)], 2.4, 'y', 8.09, 3); p.trazo([(33, -5), (43, 5)], 1.4, 'y', 8.09, 3)
def _imp_franjas(p):  # plano z, se enrolla en el cilindro
    L = 29
    for y, w, m in ((39, 1.6, 13), (17.5, 1, 13), (14.6, 4.6, 1), (11.8, 1, 13)): p.trazo([(-L, y), (L, y)], w, 'z', .05 + w * .01, m)
    p.trazo(arco(0, 28, 6, 0, 360, 24), .9, 'z', .06, RELIEVE); p.trazo([(-3, 28), (3, 28)], .9, 'z', .06, RELIEVE)
def _imp_marcas(p):
    for i in R(7): p.trazo([(10, 24 + 1.9 * i), (14.5, 24 + 1.9 * i)], 1.1, 'z', .06, 2)
    p.trazo([(2, 26), (2, 37)], 1, 'z', .06, 2); p.trazo([(2, 25), (2, 29)], 2.2, 'z', .07, 2); p.trazo([(12, 12), (12.5, 12)], 2, 'z', .06, 2)
def _imp_punto(p): _disco(p, 0, 0, 3.6, 8.05, RELIEVE); _disco(p, 0, 0, 2.9, 8.08, 2)
def _imp_grace(p):
    for s in (-1, 1): _disco(p, 4.7 * s, 13.2, 1.5, .05, 1, 'z'); p.trazo([(3 * s, 16.3), (6.6 * s, 16.1)], 1, 'z', .05, 12)
    p.trazo([(-3.4, 8), (-1.6, 7), (1.4, 7), (3.6, 8.4)], .8, 'z', .05, 12); p.trazo([(-1.4, 4.6), (1.4, 4.6)], .6, 'z', .05, 12)
def _imp_roca(p):
    import random; z = random.Random(7)
    for i in R(26): a = z.uniform(0, 2 * pi); r = z.uniform(9, 17); u = a + z.uniform(.15, .4); p.trazo([(r * cos(a), r * sin(a)), ((r + 1) * cos(u), (r + 1) * sin(u))], z.uniform(.8, 1.8), 'y', 7.6 - .38 * (r - 9), (RELIEVE, 12, RELIEVE, OL1)[i % 4])
def _imp_traje(p):  # frente del torso: cinturón, cremallera, tirantes y bolsillos
    z = .06; p.trazo([(-15, 9), (15, 9)], 3, 'z', z, 2); p.trazo([(0, 11), (0, 37)], .9, 'z', z, RELIEVE); p.trazo([(-3, 9), (3, 9)], 3.6, 'z', z + .03, 1)
    for s in (-1, 1):
        p.trazo([(s * 4, 36.5), (s * 9, 30), (s * 9, 24)], 1.4, 'z', z, 2); p.trazo([(s * 4.5, 24), (s * 11.5, 24), (s * 11.5, 17), (s * 4.5, 17), (s * 4.5, 24)], .8, 'z', z, RELIEVE); p.trazo([(s * 5.5, 21.6), (s * 10.5, 21.6)], 1.2, 'z', z, 2)
def _imp_piernas(p):
    for s in (-1, 1):
        for y in (29, 20): p.trazo([(s * 2, y), (s * 18, y)], 1.8, 'z', 10.07, 2)
        p.trazo([(s * 6, 27), (s * 14, 27), (s * 14, 22.5), (s * 6, 22.5), (s * 6, 27)], .7, 'z', 10.07, RELIEVE)
IMPRESOS.update(TRAJE=_imp_traje, PIERNAS=_imp_piernas, ROJO1=_imp_rojo1, CUADRO=_imp_cuadro, ARO=_imp_aro, RAYAS=_imp_rayas, HAILMARY=_imp_hailmary, FRANJAS=_imp_franjas, MARCAS=_imp_marcas, PUNTO=_imp_punto, GRACE=_imp_grace, ROCA=_imp_roca)
_redonda22_lisa = baldosa_redonda22_lisa
@forma('Baldosa redonda 2×2')
def baldosa_redonda22_lisa(p, dec=None):
    _redonda22_lisa(p, dec)
    if dec in IMPRESOS: IMPRESOS[dec](p)

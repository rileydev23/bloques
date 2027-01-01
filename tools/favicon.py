"""Dibuja el icono de la web (un ladrillo rojo de 2x2 sobre amarillo):  python -I tools/favicon.py web"""
import pathlib, sys
from PIL import Image, ImageDraw
def icono(n, redondo=True, k=8):
    N = n * k; u = N / 64; im = Image.new('RGBA', (N, N), (0, 0, 0, 0) if redondo else (255, 205, 15, 255)); d = ImageDraw.Draw(im)
    if redondo: d.rounded_rectangle((0, 0, N - 1, N - 1), 14 * u, fill=(255, 205, 15))
    X, Y, H = 24, 12, 17; cx, cy = 32, 26  # medio ancho, medio fondo y alto del ladrillo; centro de la cara de arriba
    P = lambda a, b, z=0: ((cx + (a - b) * X / 2) * u, (cy + (a + b) * Y / 2 - z) * u)  # a, b en -1..1
    d.polygon([P(-1, 1), P(1, 1), P(1, 1, -H), P(-1, 1, -H)], fill=(196, 20, 24)); d.polygon([P(1, -1), P(1, 1), P(1, 1, -H), P(1, -1, -H)], fill=(150, 12, 18))
    d.polygon([P(-1, -1), P(1, -1), P(1, 1), P(-1, 1)], fill=(232, 38, 38)); rx, ry, h = 7.4, 3.9, 4.6
    for a, b in ((-.5, -.5), (.5, -.5), (-.5, .5), (.5, .5)):
        x, y = P(a, b); e = lambda z, c: d.ellipse((x - rx * u, y - (ry + z) * u, x + rx * u, y + (ry - z) * u), fill=c)
        e(0, (176, 16, 22)); d.rectangle((x - rx * u, y - h * u, x + rx * u, y), fill=(176, 16, 22)); e(h, (255, 84, 78))
    return im.resize((n, n), Image.LANCZOS)
if __name__ == '__main__':
    D = pathlib.Path(sys.argv[1]); t = [icono(n) for n in (64, 48, 32, 16)]; t[0].save(D / 'favicon.ico', sizes=[i.size for i in t], append_images=t[1:]); icono(180, False).convert('RGB').save(D / 'icono.png', optimize=True)

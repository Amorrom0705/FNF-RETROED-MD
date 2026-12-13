#!/usr/bin/env python3
"""Genera los PNG indexados (16 colores, índice 0 = transparente) en res/gfx/.
Personajes ORIGINALES (no son personajes de FNF). Requiere Pillow: python3 tools/make_sprites.py"""
from PIL import Image, ImageDraw

def pal_img(w, h, colors):
    im = Image.new('P', (w, h), 0)
    flat = []
    for c in colors + [(0, 0, 0)] * (16 - len(colors)): flat += list(c)
    im.putpalette(flat + [0] * (768 - len(flat)))
    return im

# ---------- flechas: filas = carril (L,D,U,R); columnas = nota / receptor / pulsado ----------
AC = [(255, 0, 255), (194, 75, 153), (0, 255, 255), (18, 250, 5), (249, 57, 63),
      (255, 255, 255), (30, 20, 40), (130, 130, 150), (60, 60, 80)]
# idx: 1 morado 2 cian 3 verde 4 rojo 5 blanco 6 contorno 7 gris 8 gris oscuro
def arrow_poly(d, ox, oy):
    # flecha hacia la IZQUIERDA en caja 24x24; luego se rota
    return [(ox+2, oy+12), (ox+12, oy+2), (ox+12, oy+8), (ox+22, oy+8),
            (ox+22, oy+16), (ox+12, oy+16), (ox+12, oy+22)]
def rotated_arrow(lane, mode):
    S = 24
    t = Image.new('P', (S, S), 0); t.putpalette(pal_img(1, 1, AC).getpalette())
    d = ImageDraw.Draw(t)
    pts = arrow_poly(d, 0, 0)
    if mode == 0: fill, line = lane + 1, 6        # nota: relleno de color
    elif mode == 1: fill, line = 0, 7             # receptor: hueco gris
    else: fill, line = 8, lane + 1                # pulsado: oscuro con borde de color
    if fill: d.polygon(pts, fill=fill)
    d.line(pts + [pts[0]], fill=line, width=2)
    if mode == 0:  # brillo
        d.line([(6, 12), (12, 6)], fill=5, width=1)
    rot = {0: 0, 1: 90, 2: 270, 3: 180}[lane]   # L, D, U, R
    return t.rotate(rot) if rot else t
arrows = pal_img(72, 96, AC)
for lane in range(4):
    for m in range(3):
        arrows.paste(rotated_arrow(lane, m), (m * 24, lane * 24))
arrows.save('res/gfx/arrows.png')

# ---------- personajes 32x32, 3 frames: idle / canta / fallo ----------
def rect(d, x0, y0, x1, y1, c): d.rectangle([x0, y0, x1, y1], fill=c)

def hero(frame):  # chaval de pelo verde con auriculares
    C = [(255, 0, 255), (40, 30, 50), (255, 205, 160), (60, 200, 90), (70, 70, 90),
         (60, 110, 200), (230, 230, 230), (230, 80, 80), (40, 40, 140), (110, 200, 255)]
    im = pal_img(32, 32, C); d = ImageDraw.Draw(im)
    rect(d, 11, 25, 14, 30, 8); rect(d, 17, 25, 20, 30, 8)           # piernas
    rect(d, 9, 17, 22, 25, 5)                                         # camiseta
    if frame == 1: rect(d, 22, 8, 24, 18, 2); rect(d, 22, 5, 25, 8, 2) # brazo arriba
    else: rect(d, 7, 18, 9, 24, 2); rect(d, 22, 18, 24, 24, 2)
    rect(d, 9, 6, 22, 16, 2)                                          # cabeza
    rect(d, 8, 3, 23, 8, 3); rect(d, 7, 6, 9, 11, 3)                  # pelo
    rect(d, 7, 8, 9, 13, 4); rect(d, 22, 8, 24, 13, 4); rect(d, 9, 2, 22, 3, 4)  # auriculares
    if frame == 2:
        for x in (12, 18): d.line([(x, 9), (x + 2, 11)], fill=1); d.line([(x, 11), (x + 2, 9)], fill=1)
        rect(d, 13, 14, 18, 14, 1); rect(d, 22, 12, 23, 14, 9)      # mueca + gota
    else:
        rect(d, 12, 10, 13, 11, 1); rect(d, 18, 10, 19, 11, 1)
        if frame == 1: rect(d, 14, 13, 17, 15, 1); rect(d, 15, 14, 16, 14, 7)
        else: rect(d, 14, 14, 17, 14, 1)
    return im

def rival(frame):  # robot gris con antena
    C = [(255, 0, 255), (30, 30, 40), (160, 165, 180), (110, 115, 130), (255, 220, 60),
         (230, 60, 60), (70, 200, 220), (220, 225, 235)]
    im = pal_img(32, 32, C); d = ImageDraw.Draw(im)
    rect(d, 11, 26, 14, 30, 3); rect(d, 17, 26, 20, 30, 3)
    rect(d, 9, 17, 22, 26, 3); rect(d, 13, 19, 18, 23, 6)             # torso + panel
    if frame == 1: rect(d, 5, 6, 8, 18, 2); rect(d, 23, 6, 26, 18, 2) # brazos arriba
    else: rect(d, 6, 18, 8, 25, 2); rect(d, 23, 18, 25, 25, 2)
    rect(d, 15, 1, 16, 4, 3); rect(d, 14, 0, 17, 2, 5)                # antena
    rect(d, 8, 4, 23, 16, 2); rect(d, 8, 4, 23, 4, 7)                 # cabeza
    ey = 8 if frame != 2 else 9
    rect(d, 11, ey, 14, ey + 3, 4); rect(d, 17, ey, 20, ey + 3, 4)   # ojos
    if frame == 1: rect(d, 12, 12, 19, 15, 1); rect(d, 13, 12, 18, 12, 7)   # boca abierta
    elif frame == 2: d.line([(12, 14), (15, 12), (19, 14)], fill=1)          # sonrisa
    else:
        rect(d, 12, 13, 19, 13, 1)
        for x in (13, 15, 17): rect(d, x, 13, x, 14, 1)
    return im

for name, fn in (('hero', hero), ('rival', rival)):
    sheet = pal_img(96, 32, [(255, 0, 255)])
    for f in range(3):
        fr = fn(f)
        sheet.putpalette(fr.getpalette())
        sheet.paste(fr, (f * 32, 0))
    sheet.save('res/gfx/%s.png' % name)
print('ok')

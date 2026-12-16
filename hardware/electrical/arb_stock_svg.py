"""Stock ARB CKMTA12 wiring (IJKP-24 kit) as an electrical schematic: what stays, where our VT goes in, what is cut.
Source: ARB CKMTA12 installation guide (looms 180414 / 180415, two relay blocks, 2 x 40 A maxi), IJKP-24 instructions,
owner's photos 16.12.2026. ARB: "Plug the sealed connector to the compressor connector"; relays inside the compressor,
pressure switch on its manifold (PUR in, YEL out to the relays). The compressor plug X1 has 3 pins (PUR, RED, BLK); the pigtail carries PUR + BLK.
IJKP-24 step 3-A: only PUR goes to the AUX switch. 16.12.2026: BLK of X1 = ground out of the compressor (coil minus runs in the thin BLK of loom
180414), used as the deflate valve ground; RED = +12 V of the motors (owners' measurements, not in the ARB guide), blanked. To be confirmed with a
meter before wiring. python3 arb_stock_svg.py -> arb_stock_wiring.svg / .png"""
import cairosvg
W, H = 1500, 900
o = []
def ln(x1, y1, x2, y2, c='#111', w=2, d=''):
    o.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{c}" stroke-width="{w}" {f"stroke-dasharray=\"{d}\"" if d else ""}/>')
def pl(pts, c='#111', w=2, d=''):
    o.append(f'<polyline points="{" ".join(f"{x},{y}" for x, y in pts)}" fill="none" stroke="{c}" stroke-width="{w}" {f"stroke-dasharray=\"{d}\"" if d else ""}/>')
def tx(x, y, s, size=15, a='start', c='#111', b=False):
    s = s.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')
    o.append(f'<text x="{x}" y="{y}" font-family="DejaVu Sans" font-size="{size}" text-anchor="{a}" fill="{c}" {"font-weight=\"bold\"" if b else ""}>{s}</text>')
def rect(x, y, w, h, c='#111', f='none', d='', sw=2):
    o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{f}" stroke="{c}" stroke-width="{sw}" {f"stroke-dasharray=\"{d}\"" if d else ""}/>')
def dot(x, y, c='#111'): o.append(f'<circle cx="{x}" cy="{y}" r="5" fill="{c}"/>')
def gnd(x, y, c='#111'):
    ln(x, y, x, y + 14, c); [ln(x - k, y + 14 + i * 6, x + k, y + 14 + i * 6, c) for i, k in enumerate((14, 9, 4))]
def fuse(x, y, name):   # horizontal, x..x+60
    ln(x, y, x + 12, y); rect(x + 12, y - 9, 36, 18); ln(x + 12, y, x + 48, y, w=1); ln(x + 48, y, x + 60, y); tx(x + 30, y - 16, name, 14, 'middle')
def motor(x, y, name):  # circle centre x,y r 26
    o.append(f'<circle cx="{x}" cy="{y}" r="26" fill="none" stroke="#111" stroke-width="2"/>'); tx(x, y + 6, 'M', 20, 'middle', b=True); tx(x + 34, y + 6, name, 14)
def coil(x, y, name):   # vertical box x-14..x+14, y..y+40
    rect(x - 16, y, 32, 40); ln(x - 16, y + 40, x + 16, y); tx(x - 24, y + 26, name, 14, 'end')
def contact_no(x, y, name):  # horizontal NO contact x..x+70
    ln(x, y, x + 20, y); ln(x + 20, y, x + 50, y - 16); ln(x + 50, y, x + 70, y); tx(x + 35, y + 24, name, 14, 'middle')
RED, PUR, YEL, GRN, GRAY, CUT = '#d32f2f', '#7b3fbf', '#e0a800', '#2e7d32', '#9e9e9e', '#d32f2f'
o.append(f'<rect width="{W}" height="{H}" fill="white"/>')
tx(30, 40, 'ARB CKMTA12 (комплект IJKP-24): штатная проводка и наш вход', 22, b=True)
tx(30, 64, 'Сплошное: ставим. Серый пунктир: выбрасываем. Красный ✕: рез. Фиолетовый жирный: наш VT. Пунктирная рамка: внутри компрессора, не трогаем.', 15, c='#444')
# compressor boundary
rect(560, 90, 900, 560, '#555', d='10 6', sw=1.5); tx(580, 116, 'Компрессор ARB CKMTA12 (реле и реле давления внутри, под крышкой)', 15, b=True, c='#333')
# ---------- power loom: battery, fuses -> relays -> motors ----------
bx, by = 90, 200
ln(bx, by - 30, bx, by - 12); ln(bx - 22, by - 12, bx + 22, by - 12, w=3); ln(bx - 12, by - 4, bx + 12, by - 4, w=5); ln(bx, by - 4, bx, by + 30)
tx(bx - 32, by - 8, 'G1', 16, 'end', b=True); tx(bx + 30, by - 20, '+', 18); tx(bx + 24, by + 24, 'АКБ 12 В', 14); gnd(bx, by + 30)
ln(bx, by - 30, 200, by - 30, RED, 4); dot(200, by - 30, RED)
tx(250, 112, 'Силовой жгут 180414: ставим целиком', 14, b=True)
for i, yy in enumerate((170, 330)):
    pl([(200, by - 30), (200, yy), (240, yy)], RED, 4)
    fuse(240, yy, f'F{i+1} 40 A maxi')
    ln(300, yy, 700, yy, RED, 4); tx(330, yy - 8, 'RED 10 AWG', 13, c=RED)
    contact_no(700, yy, f'K{i+1} 30-87')
    ln(770, yy, 900, yy, RED, 3, '10 5'); tx(790, yy - 8, 'RED-WHT', 13, c=RED)
    motor(940, yy, f'M{i+1}')
    ln(940, yy + 26, 940, yy + 56, '#111', 3)
pl([(940, 226), (1120, 226)], '#111', 3); pl([(940, 386), (1120, 386), (1120, 226)], '#111', 3)
ln(1120, 226, 1400, 226, '#111', 3); tx(1150, 216, 'BLK-WHT 8 AWG', 13); gnd(1400, 226)
tx(1130, 258, 'масса моторов: шпилька у крыла', 13, c='#444')
# relays coils K1, K2 inside, pressure switch S1 inside
for i, cx in enumerate((1150, 1260)):
    coil(cx, 470, f'K{i+1}'); tx(cx + 20, 466, '85', 12); tx(cx + 20, 522, '86', 12)
    ln(cx, 470, cx, 440, '#111', 2); ln(cx, 510, cx, 560, '#111', 2)
ln(1150, 440, 1260, 440, '#111', 2); dot(1150, 440)
ln(1150, 560, 1260, 560, '#111', 2); dot(1150, 560); dot(1260, 560)
ln(1260, 560, 1400, 560, '#111', 2); gnd(1400, 560); tx(1440, 622, 'BLK тонкий (жгут 180414) → шпилька у крыла', 13, 'end', c='#444')
px, py = 860, 440
ln(px, py, px + 20, py); ln(px + 20, py, px + 54, py - 4); ln(px + 54, py - 10, px + 54, py + 2); ln(px + 54, py, px + 74, py)
rect(px + 14, py - 50, 46, 26, sw=1.5); tx(px + 37, py - 32, 'P', 15, 'middle', b=True); ln(px + 37, py - 24, px + 37, py - 6, '#111', 1, '3 3')
tx(px + 37, py + 28, 'S1 реле давления', 14, 'middle'); tx(px + 37, py + 46, 'размык. 150 psi, замык. 135', 13, 'middle', c='#444')
tx(px + 37, py + 64, 'на коллекторе компрессора', 13, 'middle', c='#444')
ln(px + 74, py, 1150, py, YEL, 2.5); tx(px + 110, py - 8, 'YEL', 13, c=YEL, b=True)
# compressor control plug X1 (sealed 2P) at the boundary x=560
rect(540, 420, 40, 170, '#111', '#eee', sw=2); tx(560, 412, 'X1', 15, 'middle', b=True)
tx(530, 612, 'разъём 3 гнезда,', 13, 'end'); tx(530, 628, 'в хвосте PUR + BLK', 13, 'end')
ln(580, py, px, py, PUR, 3); tx(640, py - 8, 'PUR', 13, c=PUR, b=True)
pl([(580, 560), (1150, 560)], '#111', 2); tx(640, 552, 'BLK (масса из компрессора)', 13)
ln(580, 500, 700, 500, RED, 2, '8 5'); tx(590, 492, 'RED: +12 В, заглушить', 13, c=RED)
# our side
ln(250, py, 540, py, PUR, 5); tx(330, py - 10, 'PUR: наш сигнал', 14, c=PUR, b=True)
rect(30, py - 60, 220, 120, c=PUR, sw=2.5); tx(140, py - 34, 'Наш VT (+12 В)', 17, 'middle', c=PUR, b=True)
tx(140, py - 10, 'K2 плата -A2 → -V1', 14, 'middle'); tx(140, py + 12, 'AUX2 → -V2', 14, 'middle'); tx(140, py + 34, 'катоды вместе', 13, 'middle', c='#444')
ln(250, 560, 540, 560, '#111', 3); tx(290, 552, 'BLK: масса клапана', 14, b=True)
rect(30, 530, 220, 60, sw=2); tx(140, 555, 'Y1 клапан спуска', 15, 'middle', b=True); tx(140, 576, '+12 В: OG от -X8:2', 13, 'middle', c='#444')
# cut point on the control pigtail
for cx in (470,):
    ln(cx - 12, 400, cx + 12, 600, '#fff', 0)
tx(330, 670, '✕ рез жгута 180415: оставить хвост 15-20 см у X1 (PUR + BLK)', 14, 'middle', c=CUT, b=True)
ln(458, 470, 482, 530, CUT, 4); ln(482, 470, 458, 530, CUT, 4)
# thrown away
rect(30, 690, 1430, 180, GRAY, d='8 6', sw=1.5)
tx(46, 716, 'Выбрасываем (жгут кнопок 180415 целиком, кроме хвоста у X1):', 15, c='#555', b=True)
tx(46, 744, 'кнопки ARB (компрессор, блокировки), RED-YEL ← ACC с диодом, BLU-WHT подсветка с диодом', 14, c='#555')
tx(46, 768, 'белые 4P (оба куска жгута и корпус из пакета), голые клеммы YEL и PUR', 14, c='#555')
tx(46, 792, 'ветка YEL/GRN + BLK на соленоиды Air Locker (2 × белый 1P): у Rubicon блокировки электрические', 14, c='#555')
tx(46, 828, 'Замеры до подключения (силовой жгут подключён): BLK X1 ↔ минус АКБ ≈ 0 Ом; RED ↔ BLK ≈ 12,6 В; без силового: PUR ↔ BLK ≈ 40-45 Ом.', 14, b=True)
tx(46, 850, 'Роль BLK и RED: по замерам владельцев и ответу ARB по телефону (форумы), в инструкции ARB не описано. Если BLK не звонится на минус: BLK на шпильку, как раньше.', 14)
svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">' + ''.join(o) + '</svg>'
open('arb_stock_wiring.svg', 'w').write(svg)
cairosvg.svg2png(bytestring=svg.encode(), write_to='arb_stock_wiring.png', output_width=W)

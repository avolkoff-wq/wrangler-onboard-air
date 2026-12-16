"""Stock ARB CKMTA12 wiring (IJKP-24 kit) as an electrical schematic: what stays, where our VT goes in, what is cut.
Source: ARB CKMTA12 installation guide (looms 180414 / 180415, two relay blocks, 2 x 40 A maxi), IJKP-24 instructions,
owner's photos 16.12.2026 (pressure switch 2P: PUR + BLK). python3 arb_stock_svg.py -> arb_stock_wiring.svg / .png"""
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
RED, PUR, YEL, GRN, BW, GRAY, CUT = '#d32f2f', '#7b3fbf', '#e0a800', '#2e7d32', '#1e88e5', '#9e9e9e', '#d32f2f'
o.append(f'<rect width="{W}" height="{H}" fill="white"/>')
tx(30, 40, 'Штатная проводка ARB CKMTA12 (комплект IJKP-24) и наш вход', 22, b=True)
tx(30, 64, 'Чёрное и цветное сплошное: ставим. Серый пунктир: не ставим. Красный ✕: резать. Фиолетовый жирный: наш VT.', 15, c='#444')
# ---------- power: battery + two fuses, two relay blocks, two motors ----------
bx, by = 90, 170
ln(bx, by - 30, bx, by - 12); ln(bx - 22, by - 12, bx + 22, by - 12, w=3); ln(bx - 12, by - 4, bx + 12, by - 4, w=5); ln(bx, by - 4, bx, by + 30)
tx(bx - 32, by - 8, 'G1', 16, 'end', b=True); tx(bx + 30, by - 20, '+', 18); tx(bx + 24, by + 24, 'АКБ 12 В', 14); gnd(bx, by + 30)
ln(bx, by - 30, 200, by - 30, RED, 4); dot(200, by - 30, RED)
for i, yy in enumerate((140, 330)):
    pl([(200, by - 30), (200, yy), (240, yy)], RED, 4)
    fuse(240, yy, f'F{i+1} 40 A maxi')
    ln(300, yy, 420, yy, RED, 4); tx(330, yy - 8, 'RED 10 AWG', 13, c=RED)
    contact_no(420, yy, f'K{i+1} 30-87')
    ln(490, yy, 640, yy, RED, 3, '10 5'); tx(520, yy - 8, 'RED-WHT', 13, c=RED)
    motor(680, yy, f'M{i+1}')
    ln(680, yy + 26, 680, yy + 60, '#111', 3); tx(688, yy + 50, 'BLK-WHT 8 AWG', 13); gnd(680, yy + 60)
tx(760, 240, 'масса моторов: шпилька у крыла', 13, c='#444'); tx(760, 258, '(IJKP-24: до АКБ не дотянется)', 13, c='#444')
# relay coils K1, K2 (85 top, 86 bottom to ground)
for i, cx in enumerate((900, 1000)):
    coil(cx, 520, f'K{i+1}'); tx(cx + 20, 515, '85', 12); tx(cx + 20, 572, '86', 12)
    ln(cx, 560, cx, 600, '#111', 2); gnd(cx, 600)
    ln(cx, 520, cx, 480, '#111', 2)
ln(900, 480, 1000, 480, '#111', 2); dot(900, 480); dot(1000, 480)
for x in (455,):
    pass
# mechanical link coil -> contacts
tx(1040, 500, 'K1, K2: реле в силовом жгуте ARB, по одному на мотор;', 13, c='#444'); tx(1040, 518, 'катушка K1 включает контакт K1 30-87, K2 то же', 13, c='#444')
# ---------- control: our VT -> PUR -> pressure switch -> coils ----------
px, py = 620, 480   # pressure switch NC, horizontal at y=py
ln(px, py, px + 20, py); ln(px + 20, py, px + 54, py - 4); ln(px + 54, py - 10, px + 54, py + 2); ln(px + 54, py, px + 74, py)
rect(px + 14, py - 50, 46, 26, sw=1.5); tx(px + 37, py - 32, 'P', 15, 'middle', b=True); ln(px + 37, py - 24, px + 37, py - 6, '#111', 1, '3 3')
tx(px + 37, py + 30, 'S1 реле давления', 14, 'middle'); tx(px + 37, py + 48, 'размык. 150 psi, замык. 135', 13, 'middle', c='#444')
tx(px + 37, py + 66, 'чёрный разъём 2P', 13, 'middle', c='#444')
ln(px + 74, py, 900, py, '#111', 2); tx(px + 110, py - 8, 'BLK (по фото; у ARB YEL) → 85', 13)
# our VT
ln(250, py, px, py, PUR, 5); tx(420, py - 10, 'PUR, голая клемма', 14, c=PUR, b=True)
rect(40, py - 60, 200, 120, c=PUR, sw=2.5); tx(140, py - 34, 'Наш VT', 17, 'middle', c=PUR, b=True)
tx(140, py - 10, 'K2 плата -A2 → -V1', 14, 'middle'); tx(140, py + 12, 'AUX2 → -V2', 14, 'middle'); tx(140, py + 34, 'катоды вместе', 13, 'middle', c='#444')
ln(240, py, 250, py, PUR, 5); dot(250, py, PUR)
# ---------- not installed: switch loom, 4P, lockers ----------
sy = 700
rect(30, sy - 40, 560, 180, GRAY, d='8 6', sw=1.5); tx(46, sy - 16, 'Жгут кнопок SWITCH 180415: не ставим, целиком в запас', 14, c='#666', b=True)
tx(46, sy + 12, 'RED-YEL ← ACC (8 A), через диод → кнопка компрессора', 13, c='#666')
tx(46, sy + 32, 'BLU-WHT ← подсветка панели, через диод', 13, c='#666')
tx(46, sy + 52, 'кнопка компрессора → PUR → белый 4P → (к S1)', 13, c='#666')
tx(46, sy + 72, 'кнопки блокировок → YEL, GRN → белый 4P → соленоиды', 13, c='#666')
tx(46, sy + 98, 'белый 4P из пакета: не собираем', 13, c='#666')
pl([(420, sy - 40), (420, py + 4)], GRAY, 2, '8 6'); tx(428, 600, 'было: кнопка → PUR', 13, c='#666')
# locker branch with cut
lx = 700
rect(1040, sy - 10, 380, 90, GRAY, d='8 6', sw=1.5); tx(1056, sy + 14, 'Y1, Y2 соленоиды Air Locker (белые 1P)', 14, c='#666', b=True)
tx(1056, sy + 38, 'у Rubicon блокировки электрические', 13, c='#666'); tx(1056, sy + 58, 'не нужны', 13, c='#666')
ln(590, sy + 20, 1040, sy + 20, YEL, 3); ln(590, sy + 44, 1040, sy + 44, GRN, 3)
tx(640, sy + 14, 'YEL', 13, c=YEL, b=True); tx(640, sy + 64, 'GRN (+ BLK массы соленоидов)', 13, c=GRN, b=True)
for cx in (960,):
    ln(cx - 14, sy + 6, cx + 14, sy + 58, CUT, 4); ln(cx + 14, sy + 6, cx - 14, sy + 58, CUT, 4)
tx(960, sy + 96, 'РЕЗ: ветку к соленоидам', 14, 'middle', c=CUT, b=True); tx(960, sy + 114, '3-5 см от развилки, каждый провод', 13, 'middle', c=CUT)
tx(960, sy + 130, 'в клеевую термоусадку', 13, 'middle', c=CUT)
# note
tx(1040, 600, 'До реза прозвонить (< 1 Ом):', 14, b=True)
tx(1040, 620, '1) голый PUR ↔ PUR в разъёме S1', 13); tx(1040, 638, '2) BLK из разъёма S1 ↔ катушка K1/K2 85', 13)
tx(1040, 656, '3) BLK из S1 не уходит в ветку соленоидов', 13)
svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">' + ''.join(o) + '</svg>'
open('arb_stock_wiring.svg', 'w').write(svg)
cairosvg.svg2png(bytestring=svg.encode(), write_to='arb_stock_wiring.png', output_width=W)

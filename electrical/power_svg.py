"""Power and signal schematic for Wrangler Air: where each wire goes and the three soldered splices.
Imported by draw_box.py (section "Питание и пайки"). Plain SVG, sizes in px."""

RED, BLK, ORG, BLU, YEL, WHT, GRY = "#d42020", "#202020", "#ff8c0d", "#2766e6", "#e8b90f", "#bbbbbb", "#8a929c"


def line(pts, col, w=3, dash=""):
    q = " ".join(f"{x},{y}" for x, y in pts)
    d = f' stroke-dasharray="{dash}"' if dash else ""
    return f'<polyline points="{q}" fill="none" stroke="{col}" stroke-width="{w}" stroke-linejoin="round"{d}/>'


def block(x, y, w, h, title, sub="", fill="#eef1f4"):
    s = f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="{fill}" stroke="#7a828c"/>'
    s += f'<text x="{x + w / 2}" y="{y + 20}" class="bt">{title}</text>'
    if sub:
        s += f'<text x="{x + w / 2}" y="{y + 37}" class="bs">{sub}</text>'
    return s


def pin(x, y, label, anchor="start", dx=6):
    return f'<circle cx="{x}" cy="{y}" r="4" fill="#fff" stroke="#333"/><text x="{x + (dx if anchor == "start" else -dx)}" y="{y + 4}" class="pl" text-anchor="{anchor}">{label}</text>'


def splice(x, y, name, dx=10, dy=-10):
    return (f'<circle cx="{x}" cy="{y}" r="7" fill="#111" stroke="#fff" stroke-width="2"/>'
            f'<text x="{x + dx}" y="{y + dy}" class="sp">{name}</text>')


def diode(x, y, direction):
    """Diode symbol centred at x, y. direction: 'left' or 'down' = the way current flows (towards the bar)."""
    if direction == "left":
        return (f'<polygon points="{x + 9},{y - 8} {x + 9},{y + 8} {x - 5},{y}" fill="#fff" stroke="#111" stroke-width="2"/>'
                f'<line x1="{x - 6}" y1="{y - 9}" x2="{x - 6}" y2="{y + 9}" stroke="#111" stroke-width="3"/>')
    if direction == "up":
        return (f'<polygon points="{x - 8},{y + 9} {x + 8},{y + 9} {x},{y - 5}" fill="#fff" stroke="#111" stroke-width="2"/>'
                f'<line x1="{x - 9}" y1="{y - 6}" x2="{x + 9}" y2="{y - 6}" stroke="#111" stroke-width="3"/>')
    return (f'<polygon points="{x - 8},{y - 9} {x + 8},{y - 9} {x},{y + 5}" fill="#fff" stroke="#111" stroke-width="2"/>'
            f'<line x1="{x - 9}" y1="{y + 6}" x2="{x + 9}" y2="{y + 6}" stroke="#111" stroke-width="3"/>')


def gnd(x, y):
    return (f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y + 10}" stroke="#111" stroke-width="2"/>'
            f'<line x1="{x - 12}" y1="{y + 10}" x2="{x + 12}" y2="{y + 10}" stroke="#111" stroke-width="2"/>'
            f'<line x1="{x - 7}" y1="{y + 15}" x2="{x + 7}" y2="{y + 15}" stroke="#111" stroke-width="2"/>'
            f'<line x1="{x - 3}" y1="{y + 20}" x2="{x + 3}" y2="{y + 20}" stroke="#111" stroke-width="2"/>')


def grove(pts, colors, gap=4.5):
    """Four-wire Grove ribbon along an L-shaped path (vertical then horizontal or vice versa), drawn wire by wire."""
    out = []
    for i, c in enumerate(colors):
        off = (i - (len(colors) - 1) / 2) * gap
        q = []
        for k, (x, y) in enumerate(pts):
            nb = [pts[j] for j in (k - 1, k + 1) if 0 <= j < len(pts)]
            vert = any(abs(n[0] - x) < 1e-6 for n in nb)      # a vertical segment touches this point: shift in x
            hor = any(abs(n[1] - y) < 1e-6 for n in nb)       # a horizontal one: shift in y
            q.append((x + (off if vert else 0), y + (off if hor else 0)))
        out.append(line(q, c, 2.5))
    return "".join(out)


def power_svg():
    o = ['<svg viewBox="0 0 1000 640" style="color:var(--fg);max-width:980px;margin:0 auto;background:#fff;border-radius:8px">',
         '<style>.bt{font:700 14px var(--f);text-anchor:middle;fill:#1d232b}.bs{font:12px var(--f);text-anchor:middle;fill:#5d6672}'
         '.pl{font:600 12px var(--f);fill:#1d232b}.sp{font:700 13px var(--f);fill:#c0392b}.wl{font:12px var(--f);fill:#38404a}.hd{font:700 13px var(--f);fill:#5d6672}</style>']
    # zones
    o.append('<rect x="250" y="30" width="520" height="560" rx="12" fill="#f6f7f9" stroke="#5d6672" stroke-width="2" stroke-dasharray="8 6"/>')
    o.append('<text x="510" y="22" class="hd" text-anchor="middle">КОРОБКА 1591C</text>')
    o.append('<text x="125" y="22" class="hd" text-anchor="middle">МАШИНА</text><text x="890" y="22" class="hd" text-anchor="middle">ДАТЧИК ДАВЛЕНИЯ</text>')
    o.append('<rect x="244" y="70" width="12" height="440" rx="4" fill="#fff" stroke="#e3612a" stroke-width="2"/>'
             '<text x="250" y="530" class="wl" text-anchor="middle">паз</text>')
    # car side
    o.append(block(20, 70, 140, 50, "AUX1", "+12 В, выключатель"))
    o.append(block(20, 160, 140, 50, "AUX2", "+12 В, обход"))
    o.append(block(20, 280, 120, 130, "K2", "реле"))
    o.append(pin(140, 320, "86", "end")); o.append(pin(140, 380, "85", "end"))
    o.append('<text x="30" y="400" class="wl">30/87 компрессор</text>')
    o.append(block(20, 470, 140, 50, "Масса", "кузов"))
    # DinMeter, relay, ADC
    o.append(block(560, 60, 190, 150, "DinMeter", "внутри 12 В → 5 В на Grove"))
    o.append(pin(560, 110, "+ 12 В")); o.append(pin(560, 150, "−"))
    o.append(pin(610, 210, "PORT.B", "start", 8)); o.append(pin(700, 210, "PORT.A", "start", 8))
    o.append(block(360, 300, 160, 110, "Mini Relay", "на PORT.B, G2"))
    o.append(pin(360, 360, "COM")); o.append(pin(360, 395, "NO"))
    o.append(block(600, 330, 150, 100, "ADC v1.1", "на PORT.A, I²C"))
    o.append(pin(630, 430, "GND", "end", 8)); o.append(pin(690, 430, "IN", "start", 8))
    o.append(block(820, 380, 150, 160, "Датчик", "питание 5 В"))
    o.append(pin(820, 440, "+5 В", "start", 8)); o.append(pin(820, 480, "SIG", "start", 8)); o.append(pin(820, 520, "GND", "start", 8))
    # Grove cables
    o.append(grove([(610, 214), (610, 265), (450, 265), (450, 300)], (BLK, RED, YEL, WHT)))
    o.append('<text x="470" y="255" class="wl">Grove 10 см</text>')
    o.append(grove([(700, 214), (700, 326)], (WHT, YEL, BLK, RED)))
    o.append('<text x="712" y="300" class="wl">Grove 10 см</text>')
    # +12 V: AUX1 -> S1 -> DinMeter + and relay COM
    S1 = (310, 95)
    o.append(line([(160, 95), S1], RED, 5))
    o.append('<text x="166" y="86" class="wl">1.5 красный</text>')
    o.append(line([S1, (500, 95), (500, 110), (556, 110)], ORG, 3))
    o.append('<text x="400" y="88" class="wl">0.25 оранжевый</text>')
    o.append(line([S1, (310, 360), (356, 360)], RED, 5))
    o.append('<text x="316" y="250" class="wl" transform="rotate(90 316 250)">FLRY 1.5</text>')
    o.append(splice(*S1, "S1", -4, -14))
    # GND: car -> S2 -> DinMeter -
    S2 = (290, 495)
    o.append(line([(160, 495), S2], BLK, 5))
    o.append('<text x="166" y="486" class="wl">1.5 чёрный</text>')
    o.append(line([S2, (290, 555), (540, 555), (540, 150), (556, 150)], BLU, 3))
    o.append('<text x="548" y="545" class="wl" transform="rotate(-90 548 545)">0.25 синий</text>')
    o.append(splice(*S2, "S2", 10, 22))
    # relay NO -> slot -> D1 -> K2 86; AUX2 -> D2 -> K2 86; D3 across the coil; 85 to ground
    o.append(line([(356, 395), (335, 395), (335, 455), (215, 455), (215, 320), (144, 320)], RED, 5))
    o.append('<text x="262" y="472" class="wl">1.5 красный «K2»</text>')
    o.append(diode(215, 410, "up"))
    o.append('<text x="224" y="414" class="pl">D1</text>')
    o.append(line([(160, 185), (190, 185), (190, 320)], RED, 3))
    o.append(diode(190, 260, "down"))
    o.append('<text x="168" y="264" class="pl" text-anchor="end">D2</text>')
    o.append('<circle cx="190" cy="320" r="4" fill="#111"/><circle cx="215" cy="320" r="0" fill="#111"/>')
    o.append(line([(165, 320), (165, 380)], "#111", 2))
    o.append(diode(165, 350, "up"))
    o.append('<text x="172" y="356" class="pl">D3</text><circle cx="165" cy="320" r="3.5" fill="#111"/><circle cx="165" cy="380" r="3.5" fill="#111"/>')
    o.append(line([(144, 380), (165, 380), (165, 420)], BLK, 3)); o.append(gnd(165, 420))
    o.append('<text x="20" y="560" class="wl">D1, D2: диоды MINI в колодках</text><text x="20" y="577" class="wl">D3: 1N4007 на катушке K2</text>')
    # sensor: red into PORT.A Grove red wire (S3), yellow -> IN, black -> ADC GND
    S3 = (700 + 4.5 * 1.5, 255)
    o.append(line([(816, 440), (790, 440), (790, 255), (S3[0] + 4, 255)], RED, 3))
    o.append(splice(*S3, "S3", 10, -10))
    o.append(line([(816, 480), (690, 480), (690, 434)], YEL, 3))
    o.append(line([(816, 520), (630, 520), (630, 434)], BLK, 3))
    o.append('<text x="820" y="565" class="wl">3 × 0.25 в термоусадке,</text><text x="820" y="582" class="wl">в коробку через паз</text>')
    o.append("</svg>")
    return "".join(o)


if __name__ == "__main__":
    open("/tmp/power.html", "w").write('<meta charset="utf-8"><body style="margin:0;--f:Inter,system-ui,sans-serif">' + power_svg())


def fuse(x, y, label):
    return (f'<rect x="{x - 14}" y="{y - 7}" width="28" height="14" rx="3" fill="#fff" stroke="#111" stroke-width="2"/>'
            f'<line x1="{x - 14}" y1="{y}" x2="{x + 14}" y2="{y}" stroke="#111" stroke-width="1.5"/>'
            f'<text x="{x}" y="{y - 13}" class="pl" text-anchor="middle">{label}</text>')


def power_svg_nosolder():
    """Power and signal wiring as built: every car wire enters through the one 14 x 8 mm slot.
    +12 V split after F1 with a solder-seal Y splice, ground straight to the DinMeter, one solder joint for the sensor 5 V."""
    o = ['<svg viewBox="0 0 1000 720" style="color:var(--fg);max-width:1000px;margin:0 auto;background:#fff;border-radius:8px">',
         '<style>.bt{font:700 14px var(--f);text-anchor:middle;fill:#1d232b}.bs{font:12px var(--f);text-anchor:middle;fill:#5d6672}'
         '.pl{font:600 12px var(--f);fill:#1d232b}.sp{font:700 13px var(--f);fill:#1b7f3b}.wl{font:12px var(--f);fill:#38404a}.hd{font:700 13px var(--f);fill:#5d6672}</style>']
    o.append('<rect x="260" y="30" width="540" height="620" rx="12" fill="#f6f7f9" stroke="#5d6672" stroke-width="2" stroke-dasharray="8 6"/>')
    o.append('<text x="530" y="22" class="hd" text-anchor="middle">КОРОБКА 1591C</text><text x="120" y="22" class="hd" text-anchor="middle">МАШИНА</text>')
    # car side, top to bottom: AUX1, ground, AUX2, ARB, sensor
    o.append(block(10, 60, 130, 50, "AUX1", "+12 В, выключатель"))
    o.append(block(10, 130, 130, 50, "Масса", "кузов"))
    o.append(block(10, 210, 130, 50, "AUX2", "+12 В, обход"))
    o.append(block(10, 290, 130, 130, "ARB CKMTA12", ""))
    o.append(pin(140, 330, "фиол.", "end"))
    o.append('<text x="18" y="362" class="wl">→ реле давления</text><text x="18" y="379" class="wl">→ 2 реле 40 А внутри</text><text x="18" y="396" class="wl">→ масса</text>')
    o.append(block(10, 575, 150, 95, "Датчик", "питание 5 В"))
    o.append(pin(160, 600, "+5 В", "end", 8)); o.append(pin(160, 625, "GND", "end", 8)); o.append(pin(160, 650, "SIG", "end", 8))
    # modules
    o.append(block(560, 60, 190, 150, "DinMeter", "внутри 12 В → 5 В на Grove"))
    o.append(pin(560, 110, "+ 12 В")); o.append(pin(560, 150, "−"))
    o.append(pin(610, 210, "PORT.B", "start", 8)); o.append(pin(700, 210, "PORT.A", "start", 8))
    o.append(block(360, 300, 160, 110, "Mini Relay", "на PORT.B, G2"))
    o.append(pin(360, 360, "COM")); o.append(pin(360, 395, "NO"))
    o.append(block(620, 340, 150, 90, "ADC v1.1", "на PORT.A, I²C"))
    o.append(pin(660, 430, "GND", "end", 8)); o.append(pin(730, 430, "IN", "start", 8))
    o.append(grove([(610, 214), (610, 265), (450, 265), (450, 300)], (BLK, RED, YEL, WHT)))
    o.append('<text x="470" y="255" class="wl">Grove 10 см</text>')
    o.append(grove([(700, 214), (700, 340)], (RED, BLK, YEL, WHT)))
    o.append('<text x="712" y="320" class="wl">Grove 10 см</text>')
    # every car wire passes the one slot, top to bottom in this order
    Y = {"din": 536, "com": 542, "k2": 548, "gnd": 554, "s5": 560, "ss": 566, "sg": 572}
    SX = 268
    # AUX1 -> F1 -> Y splice -> two reds
    o.append(line([(140, 85), (200, 85)], RED, 4)); o.append(fuse(168, 85, "F1 3 А"))
    o.append(line([(200, 85), (240, 85), (240, Y["din"]), (SX, Y["din"])], RED, 3.5))
    o.append(line([(200, 85), (234, 85), (234, Y["com"]), (SX, Y["com"])], RED, 3.5))
    o.append('<rect x="196" y="76" width="48" height="18" rx="5" fill="#ffffffdd" stroke="#c0392b" stroke-width="2"/><text x="220" y="70" class="sp" text-anchor="middle">Y</text>')
    # ground
    o.append(line([(140, 155), (222, 155), (222, Y["gnd"]), (SX, Y["gnd"])], BLK, 3))
    # AUX2 -> D2 and relay NO -> D1, both to the ARB purple wire
    # the two diode lines merge in a Y (solder-seal connector) into one wire to the ARB purple wire
    M = (200, 330)
    o.append(line([(140, 235), (190, 235), (190, 300), M], RED, 3)); o.append(diode(190, 270, "down"))
    o.append('<text x="176" y="274" class="pl" text-anchor="end">D2</text>')
    o.append(line([(SX, Y["k2"]), (228, Y["k2"]), (228, 362), M], RED, 3.5)); o.append(diode(228, 460, "up"))
    o.append('<text x="214" y="464" class="pl" text-anchor="end">D1</text>')
    o.append(line([M, (144, 330)], RED, 3.5))
    o.append('<rect x="188" y="321" width="24" height="18" rx="5" fill="#ffffffdd" stroke="#c0392b" stroke-width="2"/><text x="200" y="356" class="sp" text-anchor="middle">Y</text>')
    # sensor, 3 x 0.25 in one heat-shrink sleeve
    o.append(line([(164, 600), (236, 600), (236, Y["s5"]), (SX, Y["s5"])], RED, 2))
    o.append(line([(164, 625), (242, 625), (242, Y["ss"]), (SX, Y["ss"])], BLK, 2))
    o.append(line([(164, 650), (248, 650), (248, Y["sg"]), (SX, Y["sg"])], YEL, 2))
    o.append('<text x="168" y="690" class="wl">3 × 0.25 в термоусадке</text>')
    # the slot, about to scale with the wires: 14 x 8 mm, 7 wires
    o.append('<rect x="252" y="529" width="16" height="50" rx="8" fill="#ffffff55" stroke="#e3612a" stroke-width="2.5"/>')
    o.append('<text x="276" y="600" class="pl">паз 14 × 8 мм</text><text x="276" y="615" class="wl">все провода из машины</text>')
    # inside, fan out
    o.append(line([(SX, Y["din"]), (290, Y["din"]), (290, 110), (556, 110)], RED, 3.5))
    o.append('<text x="300" y="104" class="wl">0.75 красный на «+»</text>')
    o.append(line([(SX, Y["com"]), (310, Y["com"]), (310, 360), (356, 360)], RED, 3.5))
    o.append(line([(SX, Y["k2"]), (330, Y["k2"]), (330, 395), (356, 395)], RED, 3.5))
    o.append('<text x="345" y="480" class="wl" transform="rotate(-90 345 480)">NO → ARB</text>')
    o.append(line([(SX, Y["gnd"]), (545, Y["gnd"]), (545, 150), (556, 150)], BLK, 3))
    o.append('<text x="420" y="548" class="wl">0.25 чёрный в «−»</text>')
    S3x = 700 - 4.5 * 1.5
    o.append(line([(SX, Y["s5"]), (580, Y["s5"]), (580, 285), (S3x, 285)], RED, 2))
    o.append(splice(S3x, 285, "пайка", -58, -8))
    o.append(line([(SX, Y["ss"]), (660, Y["ss"]), (660, 434)], BLK, 2))
    o.append(line([(SX, Y["sg"]), (730, Y["sg"]), (730, 434)], YEL, 2))
    o.append('<text x="300" y="690" class="wl">F1: MINI 3 А в держателе TC-Mini FK1 · D1, D2: диоды MINI в таких же держателях</text>'
             '<text x="300" y="707" class="wl">Y и выводы держателей: термоусадочные соединители с припоем</text>')
    o.append("</svg>")
    return "".join(o)


if __name__ == "__main__" and True:
    open("/tmp/power2.html", "w").write('<meta charset="utf-8"><body style="margin:0;--f:Inter,system-ui,sans-serif">' + power_svg_nosolder())


def power_svg_iec():
    """Circuit diagram in IEC 60617 / IEC 61082 style: black orthogonal wiring on a 10 px grid, signal flow left to right,
    designators (-F1, -K1, -A1 ...), wire colour codes per IEC 60757 (RD, BK, YE, VT) with cross-section, junction dots,
    multi-conductor cables drawn as one line with a stroke and the conductor count, the box entry as terminal strip -X1."""
    W = 2
    o = ['<svg viewBox="0 0 1000 680" style="color:var(--fg);max-width:1000px;margin:0 auto;background:#fff;border-radius:8px">',
         '<style>.d{font:700 12px var(--f);fill:#111}.n{font:12px var(--f);fill:#333}.c{font:11px var(--f);fill:#555}'
         '.w{stroke:#111;stroke-width:2;fill:none;stroke-linejoin:miter}.b{fill:#fff;stroke:#111;stroke-width:1.5}'
         '.box{fill:none;stroke:#111;stroke-width:1.2;stroke-dasharray:10 4 2 4}.t{fill:#fff;stroke:#111;stroke-width:1.5}</style>']

    CC = {"RD": "#d42020", "BK": "#111111", "YE": "#e0a800", "VT": "#7b2cbf", "WH": "#a7adb4", "OG": "#ff7a00", "BU": "#1f5fd6"}

    def L(*pts, c="BK", w=2.5):
        o.append(f'<polyline fill="none" stroke="{CC[c]}" stroke-width="{w}" stroke-linejoin="miter" points="' + " ".join(f"{x},{y}" for x, y in pts) + '"/>')

    def grove4(pts, order=("BK", "RD", "YE", "WH")):
        """Grove cable: four conductors side by side, in their real colours."""
        for i, c in enumerate(order):
            off = (i - 1.5) * 4
            q = []
            for k, (x, y) in enumerate(pts):
                nb = [pts[j] for j in (k - 1, k + 1) if 0 <= j < len(pts)]
                vert = any(n[0] == x for n in nb); hor = any(n[1] == y for n in nb)
                q.append((x + (off if vert else 0), y + (off if hor else 0)))
            L(*q, c=c, w=2)

    def dot(x, y):
        o.append(f'<circle cx="{x}" cy="{y}" r="4" fill="#111"/>')

    def lab(x, y, t, cls="c", anchor="middle"):
        o.append(f'<text x="{x}" y="{y}" class="{cls}" text-anchor="{anchor}">{t}</text>')

    def comp(x, y, w, h, des, name, sub=""):
        o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" class="b"/>')
        lab(x + 6, y - 6, des, "d", "start")
        lab(x + w / 2, y + 18, name, "d")
        if sub:
            lab(x + w / 2, y + 34, sub, "c")

    def pinl(x, y, t, side="l"):
        o.append(f'<circle cx="{x}" cy="{y}" r="3" class="t"/>')
        lab(x + (8 if side == "l" else -8), y + 4, t, "n", "start" if side == "l" else "end")

    def diode_h(x, y, des):            # current to the left
        o.append(f'<polygon points="{x+8},{y-8} {x+8},{y+8} {x-6},{y}" class="b"/><line x1="{x-7}" y1="{y-9}" x2="{x-7}" y2="{y+9}" stroke="#111" stroke-width="2.5"/>')
        lab(x, y - 14, des, "d")

    def diode_v(x, y, des):            # current downwards
        o.append(f'<polygon points="{x-8},{y-8} {x+8},{y-8} {x},{y+6}" class="b"/><line x1="{x-9}" y1="{y+7}" x2="{x+9}" y2="{y+7}" stroke="#111" stroke-width="2.5"/>')
        lab(x + 14, y + 4, des, "d", "start")

    def fuse_h(x, y, des, val):
        o.append(f'<rect x="{x-16}" y="{y-7}" width="32" height="14" class="b"/><line x1="{x-16}" y1="{y}" x2="{x+16}" y2="{y}" stroke="#111" stroke-width="1.5"/>')
        lab(x, y - 14, f"{des} {val}", "d")

    def ground(x, y):
        o.append(f'<line x1="{x-10}" y1="{y}" x2="{x+10}" y2="{y}" stroke="#111" stroke-width="2"/>'
                 f'<line x1="{x-6}" y1="{y+5}" x2="{x+6}" y2="{y+5}" stroke="#111" stroke-width="2"/>'
                 f'<line x1="{x-2}" y1="{y+10}" x2="{x+2}" y2="{y+10}" stroke="#111" stroke-width="2"/>')

    def cable(x1, y1, x2, y2, n, name, lx, ly):
        L((x1, y1), (x2, y2)) if (x1 == x2 or y1 == y2) else None
        lab(lx, ly, name, "c", "start")

    def slash(x, y, n, vertical):      # multi-conductor marking: one stroke and the conductor count
        if vertical:
            o.append(f'<line x1="{x-6}" y1="{y+6}" x2="{x+6}" y2="{y-6}" stroke="#111" stroke-width="1.5"/>')
            lab(x + 9, y - 4, str(n), "c", "start")
        else:
            o.append(f'<line x1="{x-6}" y1="{y+6}" x2="{x+6}" y2="{y-6}" stroke="#111" stroke-width="1.5"/>')
            lab(x, y - 9, str(n), "c")

    # enclosure; -X1 = the car wires at the two M12 cable glands, -X5 = the sensor Grove cable through the right gland
    o.append('<rect x="290" y="40" width="550" height="580" class="box"/>')
    lab(296, 34, "-A0  коробка F-100×68×50, 2 ввода M12", "d", "start")
    T = {1: 100, 2: 140, 3: 180, 4: 300}
    o.append(f'<rect x="270" y="{T[1]-16}" width="40" height="{T[4]-T[1]+32}" class="b"/>')
    lab(264, T[1] - 22, "-X1", "d", "end")
    for k, y in T.items():
        o.append(f'<circle cx="270" cy="{y}" r="3" class="t"/><circle cx="310" cy="{y}" r="3" class="t"/>')
        lab(290, y + 4, str(k), "n")

    # outside: supply, ground, compressor
    lab(20, T[1] + 4, "Масса", "d", "start"); L((80, T[1]), (267, T[1]), c="BK")
    L((80, T[1]), (80, T[1] + 10), c="BK"); ground(80, T[1] + 10); lab(94, T[1] + 22, "31", "c", "start")
    lab(200, T[1] - 6, "BK 0.5", "c", "start")
    lab(20, T[2] + 4, "AUX1", "d", "start"); L((60, T[2]), (267, T[2]), c="RD")
    fuse_h(110, T[2], "", ""); lab(110, T[2] + 24, "-F1 3 A", "d")
    dot(170, T[2]); L((170, T[2]), (170, T[3]), (267, T[3]), c="RD")
    lab(170, T[2] - 12, "-X2", "c")
    lab(200, T[2] - 6, "RD 0.5", "c", "start"); lab(200, T[3] - 6, "RD 0.5", "c", "start")
    lab(20, 244, "AUX2", "d", "start"); L((60, 240), (170, 240), (170, T[4]), c="VT")
    diode_v(170, 268, "-V2")
    comp(20, 270, 100, 60, "-M1", "ARB CKMTA12", "")
    pinl(120, T[4], "VT", "r")
    L((170, T[4]), (267, T[4]), c="VT"); L((123, T[4]), (170, T[4]), c="VT"); dot(170, T[4])
    diode_h(220, T[4], "-V1")
    lab(170, T[4] + 18, "-X3", "c"); lab(20, 384, "-X3: катоды -V1 и -V2 вместе", "c", "start"); lab(20, 398, "+ фиолетовый, один соединитель", "c", "start"); lab(262, T[4] + 18, "VT 0.5", "c", "end")
    lab(20, 352, "внутри: реле давления,", "c", "start"); lab(20, 366, "2 реле 12 В 40 А", "c", "start")

    # sensor: straight on a 2 m Grove cable from PORT.A, connector -X6 at the sensor, no ADC, no divider
    S = {"+5V": 495, "GND": 525, "OUT": 555}
    comp(20, 440, 100, 140, "-B1", "датчик", "0–3,3 В")
    for t, y in S.items():
        pinl(120, y, t, "r")
    o.append('<rect x="176" y="475" width="22" height="100" class="b"/>'); lab(187, 469, "-X6", "d")
    lab(187, 590, "", "c")
    lab(130, 600, "JWPF 3P", "c", "end")
    L((123, S["+5V"]), (176, S["+5V"]), c="RD"); L((123, S["GND"]), (176, S["GND"]), c="BK"); L((123, S["OUT"]), (176, S["OUT"]), c="YE")
    grove4([(720, 236), (720, 520), (204, 520)])
    o.append('<rect x="284" y="506" width="12" height="28" fill="#555"/>'); lab(300, 552, "-X5 ввод M12", "c", "start")
    lab(330, 512, "-W2 Grove 2 м (PORT.A)", "c", "start")
    lab(204, 600, "WH не подключён", "c", "start")

    # inside
    comp(600, 70, 200, 160, "-A1", "M5Stack DinMeter", "12 В → 5 В")
    pinl(600, T[1], "GND"); pinl(600, T[2], "+12 V")
    pinl(650, 230, "PORT.B"); pinl(720, 230, "PORT.A")
    lab(728, 250, "G13 = сигнал (АЦП)", "c", "start")
    L((313, T[1]), (597, T[1]), c="BK"); L((313, T[2]), (597, T[2]), c="RD")
    o.append('<rect x="390" y="165" width="120" height="190" class="b"/>')
    lab(396, 159, "-K1", "d", "start"); lab(450, 330, "Mini Relay", "d"); lab(450, 346, "3 A", "c")
    # relay contact inside -K1, normally open: COM blade, NO fixed contact
    o.append(f'<line x1="393" y1="{T[3]}" x2="440" y2="{T[3]}" stroke="#111" stroke-width="2"/><line x1="440" y1="{T[3]}" x2="466" y2="{T[3]+48}" stroke="#111" stroke-width="2"/>'
             f'<line x1="393" y1="{T[4]}" x2="472" y2="{T[4]}" stroke="#111" stroke-width="2"/><line x1="472" y1="{T[4]}" x2="472" y2="{T[3]+56}" stroke="#111" stroke-width="2"/>')
    o.append(f'<circle cx="390" cy="{T[3]}" r="3" class="t"/><circle cx="390" cy="{T[4]}" r="3" class="t"/>')
    lab(398, T[3] - 6, "COM", "n", "start"); lab(398, T[4] - 6, "NO", "n", "start")
    L((313, T[3]), (387, T[3]), c="RD"); L((313, T[4]), (387, T[4]), c="VT")
    o.append('<circle cx="510" cy="245" r="3" class="t"/>')
    grove4([(650, 236), (650, 245), (516, 245)]); lab(530, 268, "-W1 Grove 5 см", "c", "start")

    # title block
    o.append('<rect x="640" y="630" width="350" height="44" class="b"/>')
    lab(650, 648, "Wrangler Air · схема электрическая, вариант A (прямо)", "d", "start")
    lab(650, 666, "IEC 60617 / IEC 61082 · цвета IEC 60757 · лист 1/1", "c", "start")
    o.append("</svg>")
    return "".join(o)


def power_svg_iec_def():
    """Schematic C (rev 03.12.2026): Unit 2Relay -K1 (relay 1 valve -Y1 on G1, relay 2 compressor on G2), sensor on G13 via -R1,
    AUX1 voltage on G15, power in on 2 wires through the right gland, daisy-chained terminal to terminal inside
    (DinMeter -> module -> K1 A1, jumper A1-A2), two wires per terminal in one twin ferrule, no WAGO, no splices. Circuit diagram in IEC 60617 / IEC 61082 style: black orthogonal wiring on a 10 px grid, signal flow left to right,
    designators (-F1, -K1, -A1 ...), wire colour codes per IEC 60757 (RD, BK, YE, VT) with cross-section, junction dots,
    multi-conductor cables drawn as one line with a stroke and the conductor count, the box entry as terminal strip -X1."""
    W = 2
    o = ['<svg viewBox="0 0 1100 1060" style="color:var(--fg);max-width:1100px;margin:0 auto;background:#fff;border-radius:8px">',
         '<style>.d{font:700 12px var(--f);fill:#111}.n{font:12px var(--f);fill:#333}.c{font:11px var(--f);fill:#555}'
         '.w{stroke:#111;stroke-width:2;fill:none;stroke-linejoin:miter}.b{fill:#fff;stroke:#111;stroke-width:1.5}'
         '.box{fill:none;stroke:#111;stroke-width:1.2;stroke-dasharray:10 4 2 4}.t{fill:#fff;stroke:#111;stroke-width:1.5}</style>']

    CC = {"RD": "#d42020", "BK": "#111111", "YE": "#e0a800", "VT": "#7b2cbf", "WH": "#a7adb4", "OG": "#ff7a00", "BU": "#1f5fd6"}

    def L(*pts, c="BK", w=2.5):
        o.append(f'<polyline fill="none" stroke="{CC[c]}" stroke-width="{w}" stroke-linejoin="miter" points="' + " ".join(f"{x},{y}" for x, y in pts) + '"/>')

    def grove4(pts, order=("BK", "RD", "YE", "WH")):
        """Grove cable: conductors side by side, in their real colours."""
        for i, c in enumerate(order):
            off = (i - (len(order) - 1) / 2) * 4
            q = []
            for k, (x, y) in enumerate(pts):
                nb = [pts[j] for j in (k - 1, k + 1) if 0 <= j < len(pts)]
                vert = any(n[0] == x for n in nb); hor = any(n[1] == y for n in nb)
                q.append((x + (off if vert else 0), y + (off if hor else 0)))
            L(*q, c=c, w=2)

    def dot(x, y):
        o.append(f'<circle cx="{x}" cy="{y}" r="4" fill="#111"/>')

    def lab(x, y, t, cls="c", anchor="middle"):
        o.append(f'<text x="{x}" y="{y}" class="{cls}" text-anchor="{anchor}">{t}</text>')

    def comp(x, y, w, h, des, name, sub=""):
        o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" class="b"/>')
        lab(x + 6, y - 6, des, "d", "start")
        lab(x + w / 2, y + 18, name, "d")
        if sub:
            lab(x + w / 2, y + 34, sub, "c")

    def pinl(x, y, t, side="l"):
        o.append(f'<circle cx="{x}" cy="{y}" r="3" class="t"/>')
        lab(x + (8 if side == "l" else -8), y + 4, t, "n", "start" if side == "l" else "end")

    def diode_h(x, y, des):            # current to the left
        o.append(f'<polygon points="{x+8},{y-8} {x+8},{y+8} {x-6},{y}" class="b"/><line x1="{x-7}" y1="{y-9}" x2="{x-7}" y2="{y+9}" stroke="#111" stroke-width="2.5"/>')
        lab(x, y - 14, des, "d")

    def diode_v(x, y, des):            # current downwards
        o.append(f'<polygon points="{x-8},{y-8} {x+8},{y-8} {x},{y+6}" class="b"/><line x1="{x-9}" y1="{y+7}" x2="{x+9}" y2="{y+7}" stroke="#111" stroke-width="2.5"/>')
        lab(x + 14, y + 4, des, "d", "start")

    def fuse_h(x, y, des, val):
        o.append(f'<rect x="{x-16}" y="{y-7}" width="32" height="14" class="b"/><line x1="{x-16}" y1="{y}" x2="{x+16}" y2="{y}" stroke="#111" stroke-width="1.5"/>')
        lab(x, y - 14, f"{des} {val}", "d")

    def ground(x, y):
        o.append(f'<line x1="{x-10}" y1="{y}" x2="{x+10}" y2="{y}" stroke="#111" stroke-width="2"/>'
                 f'<line x1="{x-6}" y1="{y+5}" x2="{x+6}" y2="{y+5}" stroke="#111" stroke-width="2"/>'
                 f'<line x1="{x-2}" y1="{y+10}" x2="{x+2}" y2="{y+10}" stroke="#111" stroke-width="2"/>')

    def cable(x1, y1, x2, y2, n, name, lx, ly):
        L((x1, y1), (x2, y2)) if (x1 == x2 or y1 == y2) else None
        lab(lx, ly, name, "c", "start")

    def slash(x, y, n, vertical):      # multi-conductor marking: one stroke and the conductor count
        if vertical:
            o.append(f'<line x1="{x-6}" y1="{y+6}" x2="{x+6}" y2="{y-6}" stroke="#111" stroke-width="1.5"/>')
            lab(x + 9, y - 4, str(n), "c", "start")
        else:
            o.append(f'<line x1="{x-6}" y1="{y+6}" x2="{x+6}" y2="{y-6}" stroke="#111" stroke-width="1.5"/>')
            lab(x, y - 9, str(n), "c")

    def diode_up(x, y, des, right=True):   # current upwards: anode below, cathode (bar, stripe) on top
        o.append(f'<polygon points="{x-8},{y+8} {x+8},{y+8} {x},{y-6}" class="b"/><line x1="{x-9}" y1="{y-7}" x2="{x+9}" y2="{y-7}" stroke="#111" stroke-width="2.5"/>')
        if des:
            lab(x + 14 if right else x - 14, y + 4, des, "d", "start" if right else "end")

    def tvs_down(x, y):                # unidirectional TVS, cathode (bent bar) at the bottom
        o.append(f'<polygon points="{x-8},{y-8} {x+8},{y-8} {x},{y+6}" class="b"/><line x1="{x-9}" y1="{y+7}" x2="{x+9}" y2="{y+7}" stroke="#111" stroke-width="2.5"/>')
        o.append(f'<line x1="{x-9}" y1="{y+7}" x2="{x-9}" y2="{y+2}" stroke="#111" stroke-width="2"/><line x1="{x+9}" y1="{y+7}" x2="{x+9}" y2="{y+12}" stroke="#111" stroke-width="2"/>')

    def res_v(x, y, h=30):             # IEC resistor, vertical, centred at x, y
        o.append(f'<rect x="{x-6}" y="{y-h/2}" width="12" height="{h}" class="b"/>')

    def ferrule(x, y, pin_x, c, twin=True):
        """Wire-end ferrule at a screw terminal: twin (2 wires, slots y-4 / y+4) or single. x = left end, pin_x = terminal."""
        h = 16 if twin else 8
        o.append(f'<line x1="{x+16}" y1="{y}" x2="{pin_x-3}" y2="{y}" stroke="{CC[c]}" stroke-width="2.5"/>')
        o.append(f'<rect x="{x}" y="{y-h/2}" width="16" height="{h}" fill="#fff" stroke="#111" stroke-width="1.5"/>')

    # enclosure -A0, DinMeter stays inside. Right gland: power in, 2 wires. Left gland: outputs VT, OG + Grove 2 m to the sensor.
    o.append('<rect x="290" y="40" width="760" height="820" class="box"/>')
    lab(296, 34, "-A0  своя коробка 60×100×36, DinMeter внутри", "d", "start")

    def conn(x, y0, y1, top, bottom, sub=""):
        o.append(f'<rect x="{x}" y="{y0}" width="16" height="{y1-y0}" fill="var(--bg,#fff)" stroke="#111" stroke-width="1.5"/>')
        o.append(f'<line x1="{x+8}" y1="{y0}" x2="{x+8}" y2="{y1}" stroke="#111" stroke-width="1" stroke-dasharray="3 3"/>')
        if top: lab(x + 8, y0 - 8, top, "d")
        if bottom: lab(x + 8, y1 + 15, bottom, "d" if not sub else "c")
        if sub: lab(x + 8, y1 + 28, sub, "c")

    def gland(y0, y1):
        o.append(f'<rect x="284" y="{y0}" width="12" height="{y1-y0}" fill="#555"/>')

    # ---- power in: AUX1 -> -F1 -> -X7 2P -> right gland, 2 wires ----
    GB, GR = 100, 130                          # BK and RD through the right gland
    L((110, GB), (281, GB), c="BK"); L((110, GB), (110, GB + 6), c="BK"); ground(110, GB + 6)
    lab(98, GB + 4, "масса 31", "d", "end"); lab(266, GB - 6, "BK 0.5", "c", "end")
    lab(20, GR + 4, "AUX1", "d", "start"); L((60, GR), (281, GR), c="RD")
    fuse_h(95, GR, "", ""); lab(95, GR + 24, "-F1 3 A", "d")
    lab(266, GR - 6, "RD 0.5", "c", "end")
    conn(196, GB - 12, GR + 12, "-X7", "2P")
    gland(GB - 10, GR + 10)
    lab(300, 58, "ввод M12 правый: 2 провода, RD +12 В и BK масса", "c", "start")

    # ---- inside: power daisy-chained terminal to terminal, twin ferrules where a terminal takes 2 wires ----
    DG, DP = 80, 200                           # DinMeter GND, +12 V
    MG, MV = 120, 150                          # module GND, VCC
    FX = 770                                   # DinMeter ferrules, left end
    # ground: gland BK -> DinMeter GND -> module GND
    L((296, GB), (340, GB), (340, DG - 4), (FX, DG - 4), c="BK")
    L((FX, DG + 4), (450, DG + 4), (450, MG), (497, MG), c="BK")
    # +12 V: gland RD -> DinMeter +12 V -> module VCC -> K1 A1
    L((296, GR), (320, GR), (320, DP + 4), (FX, DP + 4), c="RD")
    L((FX, DP - 4), (460, DP - 4), (460, MV + 4), (474, MV + 4), c="RD")

    # DinMeter -A1
    comp(820, 60, 200, 175, "-A1", "M5Stack DinMeter", "12 В → 5 В")
    pinl(820, DG, "GND"); pinl(820, DP, "+12 V")
    ferrule(FX, DG, 820, "BK"); ferrule(FX, DP, 820, "RD")
    lab(766, 101, "2×0,5 в сдвоенной гильзе", "c", "end")
    lab(708, 222, "2×0,5 в сдвоенной гильзе", "c", "end")
    for x, t in ((870, "PORT.A"), (970, "PORT.B")):
        o.append(f'<circle cx="{x}" cy="235" r="3" class="t"/>'); lab(x, 225, t, "n")
    # -V4 TVS across the DinMeter terminal, cathode to +12 V, optional
    TX = 800
    L((TX, DG), (TX, DP), c="BK", w=2); dot(TX, DG); dot(TX, DP)
    o.append(f'<rect x="{TX-3}" y="{(DG+DP)/2-14}" width="6" height="28" fill="#fff"/>')
    tvs_down(TX, (DG + DP) / 2)            # cathode to +12 V (below), anode to GND
    lab(788, 136, "-V4", "d", "end"); lab(788, 151, "1.5KE27A", "c", "end"); lab(788, 166, "по желанию", "c", "end")

    # -A3 voltage module 0-25 V
    MX0, MX1 = 500, 690
    o.append(f'<rect x="{MX0}" y="108" width="{MX1-MX0}" height="74" class="b"/>')
    pinl(MX0, MG, "GND"); pinl(MX0, MV, "VCC"); pinl(MX1, 145, "S", "r")
    lab(595, 136, "-A3  модуль 0–25 В", "d"); lab(595, 151, "делитель 1:5", "c"); lab(595, 165, "14,4 В → 2,9 В на G15", "c")
    ferrule(474, MV, MX0, "RD")
    lab(490, 138, "2×0,5 в сдвоенной гильзе", "c", "end")

    # PORT.A Grove: WH cut at -X6a and led to S (G15); RD BK YE on as -W2 to the sensor
    WY = 262
    grove4([(870, 238), (870, WY)], order=("WH", "RD", "BK", "YE"))
    L((864, WY), (715, WY), (715, 145), (MX1 + 3, 145), c="WH", w=2.5); dot(864, WY)
    lab(856, WY + 16, "-X6a", "c", "end"); lab(724, WY - 6, "WH = G15", "c", "start")
    # -R1 10 kOhm in series in YE near PORT.A, -C1 100 nF optional from the G13 side to GND
    G2 = 436                                    # -W2 level at the left gland
    for c, x in (("RD", 868), ("BK", 872)):
        L((x, WY), (x, G2 + (-4 if c == "RD" else 0)), c=c, w=2)
    RX = 910
    L((876, WY), (876, 335), (RX, 335), (RX, 345), c="YE", w=2)
    res_v(RX, 360, 30)
    L((RX, 375), (RX, 390), (876, 390), (876, G2 + 4), c="YE", w=2)
    lab(922, 357, "-R1", "d", "start"); lab(922, 371, "10 кОм", "c", "start")
    dot(RX, 340)
    o.append(f'<polyline fill="none" stroke="#111" stroke-width="1.5" stroke-dasharray="4 3" points="{RX},{340} 1000,340 1000,353"/>')
    o.append('<line x1="988" y1="353" x2="1012" y2="353" stroke="#111" stroke-width="2"/><line x1="988" y1="360" x2="1012" y2="360" stroke="#111" stroke-width="2"/>')
    o.append('<polyline fill="none" stroke="#111" stroke-width="1.5" stroke-dasharray="4 3" points="1000,360 1000,372"/>')
    ground(1000, 372)
    lab(1000, 400, "-C1 100 нФ", "d"); lab(1000, 414, "по желанию", "c")
    L((868, G2 - 4), (296, G2 - 4), c="RD", w=2); L((872, G2), (296, G2), c="BK", w=2); L((876, G2 + 4), (296, G2 + 4), c="YE", w=2)
    lab(600, 470, "-W2 Grove 2 м: YE G13 = давление", "c", "start")
    lab(600, 486, "через -R1 у PORT.A", "c", "start")
    lab(600, 502, "WH отрезана у -X6a, к датчику не идёт", "c", "start")

    # -K1 Unit 2Relay, screw terminals: A1 takes the chain + the jumper (twin ferrule), A2 the other jumper end (single)
    KX = 460
    o.append(f'<rect x="{KX-20}" y="232" width="160" height="154" class="box"/>'); lab(KX + 60, 404, "-K1 Unit 2Relay, 2 × 8 A", "d")
    A2, A1, B1, B2 = 250, 270, 330, 370
    for y, t in ((A2, "A2"), (A1, "A1"), (B1, "B1"), (B2, "B2")):
        o.append(f'<circle cx="{KX}" cy="{y}" r="3" class="t"/>'); lab(KX + 8, y - 4, t, "n", "start")
    o.append(f'<line x1="{KX+3}" y1="{A1}" x2="{KX+32}" y2="{A1}" stroke="#111" stroke-width="2"/><line x1="{KX+32}" y1="{A1}" x2="{KX+52}" y2="{B1-10}" stroke="#111" stroke-width="2"/>'
             f'<line x1="{KX+3}" y1="{B1}" x2="{KX+58}" y2="{B1}" stroke="#111" stroke-width="2"/><line x1="{KX+58}" y1="{B1}" x2="{KX+58}" y2="{B1-8}" stroke="#111" stroke-width="2"/>')
    o.append(f'<line x1="{KX+3}" y1="{A2}" x2="{KX+78}" y2="{A2}" stroke="#111" stroke-width="2"/><line x1="{KX+78}" y1="{A2}" x2="{KX+100}" y2="{A2+20}" stroke="#111" stroke-width="2"/>'
             f'<line x1="{KX+3}" y1="{B2}" x2="{KX+106}" y2="{B2}" stroke="#111" stroke-width="2"/><line x1="{KX+106}" y1="{B2}" x2="{KX+106}" y2="{A2+22}" stroke="#111" stroke-width="2"/>')
    lab(608, 274, "-K1.1 реле 1: клапан", "c", "start"); lab(608, 396, "-K1.2 реле 2: компрессор", "c", "start")
    RFX = 414                                   # relay ferrules, left end
    L((474, MV - 4), (396, MV - 4), (396, A1 + 4), (RFX, A1 + 4), c="RD")       # chain module VCC -> A1
    L((RFX, A1 - 4), (406, A1 - 4), (406, A2), (RFX, A2), c="RD")               # jumper A1-A2
    ferrule(RFX, A1, KX, "RD"); ferrule(RFX, A2, KX, "RD", twin=False)
    lab(390, 246, "перемычка A1-A2", "c", "end")
    lab(390, 288, "2×0,5 в", "c", "end"); lab(390, 302, "сдвоенной", "c", "end"); lab(390, 316, "гильзе", "c", "end")
    OGY, VTY = 400, 416
    L((KX - 3, B1), (375, B1), (375, OGY), (296, OGY), c="OG")
    L((KX - 3, B2), (390, B2), (390, VTY), (296, VTY), c="VT")
    grove4([(970, 238), (970, 300), (603, 300)])
    o.append('<circle cx="600" cy="300" r="3" class="t"/>'); lab(620, 322, "-W1 Grove 5 см:", "c", "start"); lab(620, 336, "WH G1 → реле 1, YE G2 → реле 2", "c", "start")
    gland(OGY - 10, G2 + 12)
    lab(306, 470, "ввод M12 левый: VT, OG + Grove 2 м", "c", "start")

    # ---- outside, outputs: -X8 2P (1 VT, 2 OG) ----
    conn(228, OGY - 12, VTY + 10, "-X8 2P", "")
    L((228, OGY), (60, OGY), (60, 425), c="OG"); L((281, OGY), (244, OGY), c="OG"); lab(150, OGY - 6, "OG 0.5", "c", "end")
    # deflate valve -Y1, -V3 across the coil: stripe (cathode) on OG, anode on ground
    o.append('<rect x="20" y="425" width="110" height="50" class="b"/>'); lab(26, 421, "-Y1", "d", "start")
    lab(75, 446, "клапан 2W040-10", "d"); lab(75, 462, "12 В, NC, Ø4", "c")
    L((150, OGY), (150, 440), c="OG"); diode_up(150, 448, "-V3"); L((150, 456), (150, 490), (70, 490), (70, 475), c="BK"); dot(150, OGY)
    L((100, 490), (100, 494), c="BK"); ground(100, 494); dot(100, 490)
    lab(20, 520, "-V3 1N4007, полоска к OG", "c", "start")
    # compressor -M1: relay path -V1 and AUX2 bypass -V2 meet at -X3 on the ARB violet wire
    MY = 620
    L((281, VTY), (244, VTY), c="VT"); L((228, VTY), (222, VTY), (222, MY), (140, MY), c="VT")
    lab(20, 538, "своя цепь, предохранитель", "c", "start"); lab(20, 552, "по своей схеме, F2 здесь нет", "c", "start")
    lab(20, 569, "AUX2", "d", "start"); L((60, 565), (165, 565), (165, MY), c="VT")
    diode_v(165, 590, "-V2")
    o.append(f'<rect x="20" y="{MY-26}" width="100" height="60" class="b"/>'); lab(26, MY - 32, "-M1", "d", "start")
    lab(70, MY - 8, "ARB CKMTA12", "d")
    pinl(120, MY + 14, "VT", "r"); L((123, MY + 14), (140, MY + 14), (140, MY), c="VT"); dot(165, MY)
    diode_h(195, MY, ""); lab(195, MY + 24, "-V1", "d"); lab(165, MY + 22, "-X3", "c")
    lab(20, MY + 50, "внутри ARB: реле давления,", "c", "start"); lab(20, MY + 64, "2 реле 12 В 40 А", "c", "start")

    # sensor -B1 on the end of the 2 m Grove, own connector -X6 JWPF 3P
    S = {"+5V": 755, "GND": 785, "OUT": 815}
    o.append('<rect x="20" y="725" width="100" height="120" class="b"/>'); lab(26, 719, "-B1", "d", "start")
    lab(64, 744, "датчик", "d"); lab(28, 838, "0–3,3 В", "c", "start")
    for t, y in S.items():
        pinl(120, y, t, "r")
    conn(170, 741, 829, "-X6", "JWPF 3P")
    L((123, S["+5V"]), (170, S["+5V"]), c="RD", w=2); L((123, S["GND"]), (170, S["GND"]), c="BK", w=2); L((123, S["OUT"]), (170, S["OUT"]), c="YE", w=2)
    L((281, G2 - 4), (254, G2 - 4), (254, S["+5V"]), (186, S["+5V"]), c="RD", w=2)
    L((281, G2), (258, G2), (258, S["GND"]), (186, S["GND"]), c="BK", w=2)
    L((281, G2 + 4), (262, G2 + 4), (262, S["OUT"]), (186, S["OUT"]), c="YE", w=2)
    lab(248, 700, "-W2", "c", "end")
    lab(178, 859, "1 RD · 2 BK · 3 YE", "c")

    notes = ("-X7 вход 2P: 1 RD +12 В после -F1, 2 BK масса. Правый ввод M12: только эти 2 провода. Внутри без WAGO и без скруток.",
             "Питание цепочкой от клеммы к клемме: +12 В ввод → DinMeter +12 V → модуль VCC → K1 A1, перемычка A1-A2. Масса: ввод → DinMeter GND → модуль GND.",
             "Где на винтовой клемме 2 провода (DinMeter +12 V и GND, модуль VCC, K1 A1), оба в одной сдвоенной гильзе 2×0,5 мм². Остальные концы в одинарных гильзах.",
             "Риск цепочки: ослабла клемма DinMeter, пропало питание всего, что после неё. Гильзы обжать, винты затянуть, каждый провод проверить подёргиванием.",
             "-X8 выход 2P: 1 VT к ARB (через -V1, -X3), 2 OG к клапану. Левый ввод M12: VT, OG и Grove 2 м. Масса клапана на шпильку у манифолда.",
             "-X6 JWPF 3P на конце Grove 2 м у датчика: 1 RD +5 В, 2 BK GND, 3 YE сигнал. -R1 10 кОм в YE у PORT.A, -C1 по желанию.",
             "-V4 1.5KE27A по желанию, на клеммах DinMeter после -F1: гасит выбросы, при переполюсовке сжигает -F1. AUX2 и -V2 по своей схеме, без F2.",
             "Разъёмы -X7, -X8 из набора герморазъёмов, хвосты ~20 см из гермовводов, коробка отключается от жгута.")
    for i, t in enumerate(notes):
        lab(20, 888 + i * 15, t, "c", "start")

    # title block
    o.append('<rect x="650" y="1008" width="400" height="44" class="b"/>')
    lab(660, 1026, "Wrangler Air · электросхема C: спуск и напряжение", "d", "start")
    lab(660, 1044, "IEC 60617 / IEC 61082 · цвета IEC 60757 · лист 1/1 · ред. 03.12.2026", "c", "start")
    o.append("</svg>")
    return "".join(o)


def power_svg_iec_adc():
    """Variant B, sensor 0.5-4.5 V through the ADC v1.1 on PORT.A. Circuit diagram in IEC 60617 / IEC 61082 style: black orthogonal wiring on a 10 px grid, signal flow left to right,
    designators (-F1, -K1, -A1 ...), wire colour codes per IEC 60757 (RD, BK, YE, VT) with cross-section, junction dots,
    multi-conductor cables drawn as one line with a stroke and the conductor count, the box entry as terminal strip -X1."""
    W = 2
    o = ['<svg viewBox="0 0 1000 680" style="color:var(--fg);max-width:1000px;margin:0 auto;background:#fff;border-radius:8px">',
         '<style>.d{font:700 12px var(--f);fill:#111}.n{font:12px var(--f);fill:#333}.c{font:11px var(--f);fill:#555}'
         '.w{stroke:#111;stroke-width:2;fill:none;stroke-linejoin:miter}.b{fill:#fff;stroke:#111;stroke-width:1.5}'
         '.box{fill:none;stroke:#111;stroke-width:1.2;stroke-dasharray:10 4 2 4}.t{fill:#fff;stroke:#111;stroke-width:1.5}</style>']

    CC = {"RD": "#d42020", "BK": "#111111", "YE": "#e0a800", "VT": "#7b2cbf", "WH": "#a7adb4", "OG": "#ff7a00", "BU": "#1f5fd6"}

    def L(*pts, c="BK", w=2.5):
        o.append(f'<polyline fill="none" stroke="{CC[c]}" stroke-width="{w}" stroke-linejoin="miter" points="' + " ".join(f"{x},{y}" for x, y in pts) + '"/>')

    def grove4(pts, order=("BK", "RD", "YE", "WH")):
        """Grove cable: four conductors side by side, in their real colours."""
        for i, c in enumerate(order):
            off = (i - 1.5) * 4
            q = []
            for k, (x, y) in enumerate(pts):
                nb = [pts[j] for j in (k - 1, k + 1) if 0 <= j < len(pts)]
                vert = any(n[0] == x for n in nb); hor = any(n[1] == y for n in nb)
                q.append((x + (off if vert else 0), y + (off if hor else 0)))
            L(*q, c=c, w=2)

    def dot(x, y):
        o.append(f'<circle cx="{x}" cy="{y}" r="4" fill="#111"/>')

    def lab(x, y, t, cls="c", anchor="middle"):
        o.append(f'<text x="{x}" y="{y}" class="{cls}" text-anchor="{anchor}">{t}</text>')

    def comp(x, y, w, h, des, name, sub=""):
        o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" class="b"/>')
        lab(x + 6, y - 6, des, "d", "start")
        lab(x + w / 2, y + 18, name, "d")
        if sub:
            lab(x + w / 2, y + 34, sub, "c")

    def pinl(x, y, t, side="l"):
        o.append(f'<circle cx="{x}" cy="{y}" r="3" class="t"/>')
        lab(x + (8 if side == "l" else -8), y + 4, t, "n", "start" if side == "l" else "end")

    def diode_h(x, y, des):            # current to the left
        o.append(f'<polygon points="{x+8},{y-8} {x+8},{y+8} {x-6},{y}" class="b"/><line x1="{x-7}" y1="{y-9}" x2="{x-7}" y2="{y+9}" stroke="#111" stroke-width="2.5"/>')
        lab(x, y - 14, des, "d")

    def diode_v(x, y, des):            # current downwards
        o.append(f'<polygon points="{x-8},{y-8} {x+8},{y-8} {x},{y+6}" class="b"/><line x1="{x-9}" y1="{y+7}" x2="{x+9}" y2="{y+7}" stroke="#111" stroke-width="2.5"/>')
        lab(x + 14, y + 4, des, "d", "start")

    def fuse_h(x, y, des, val):
        o.append(f'<rect x="{x-16}" y="{y-7}" width="32" height="14" class="b"/><line x1="{x-16}" y1="{y}" x2="{x+16}" y2="{y}" stroke="#111" stroke-width="1.5"/>')
        lab(x, y - 14, f"{des} {val}", "d")

    def ground(x, y):
        o.append(f'<line x1="{x-10}" y1="{y}" x2="{x+10}" y2="{y}" stroke="#111" stroke-width="2"/>'
                 f'<line x1="{x-6}" y1="{y+5}" x2="{x+6}" y2="{y+5}" stroke="#111" stroke-width="2"/>'
                 f'<line x1="{x-2}" y1="{y+10}" x2="{x+2}" y2="{y+10}" stroke="#111" stroke-width="2"/>')

    def cable(x1, y1, x2, y2, n, name, lx, ly):
        L((x1, y1), (x2, y2)) if (x1 == x2 or y1 == y2) else None
        lab(lx, ly, name, "c", "start")

    def slash(x, y, n, vertical):      # multi-conductor marking: one stroke and the conductor count
        if vertical:
            o.append(f'<line x1="{x-6}" y1="{y+6}" x2="{x+6}" y2="{y-6}" stroke="#111" stroke-width="1.5"/>')
            lab(x + 9, y - 4, str(n), "c", "start")
        else:
            o.append(f'<line x1="{x-6}" y1="{y+6}" x2="{x+6}" y2="{y-6}" stroke="#111" stroke-width="1.5"/>')
            lab(x, y - 9, str(n), "c")

    # enclosure and terminal strip -X1 (the 14 x 8 mm slot: every car wire passes here)
    o.append('<rect x="290" y="40" width="550" height="580" class="box"/>')
    lab(296, 34, "-A0  коробка F-100×68×50, 2 ввода M12", "d", "start")
    T = {1: 100, 2: 140, 3: 180, 4: 300, 5: 480, 6: 520, 7: 560}
    o.append(f'<rect x="270" y="{T[1]-16}" width="40" height="{T[7]-T[1]+32}" class="b"/>')
    lab(264, T[1] - 22, "-X1", "d", "end")
    lab(264, T[7] + 34, "вводы M12", "c", "end")
    for k, y in T.items():
        o.append(f'<circle cx="270" cy="{y}" r="3" class="t"/><circle cx="310" cy="{y}" r="3" class="t"/>')
        lab(290, y + 4, str(k), "n")

    # outside: supply, ground, compressor, sensor
    # -X1:1 ground, -X1:2 +12 V to the DinMeter, -X1:3 +12 V to the relay COM
    lab(20, T[1] + 4, "Масса", "d", "start"); L((80, T[1]), (267, T[1]), c="BK")
    L((80, T[1]), (80, T[1] + 10), c="BK"); ground(80, T[1] + 10); lab(94, T[1] + 22, "31", "c", "start")
    lab(200, T[1] - 6, "BK 0.5", "c", "start")
    lab(20, T[2] + 4, "AUX1", "d", "start"); L((60, T[2]), (267, T[2]), c="RD")
    fuse_h(110, T[2], "", ""); lab(110, T[2] + 24, "-F1 3 A", "d")
    dot(170, T[2]); L((170, T[2]), (170, T[3]), (267, T[3]), c="RD")
    lab(170, T[2] - 12, "-X2", "c")
    lab(200, T[2] - 6, "RD 0.5", "c", "start"); lab(200, T[3] - 6, "RD 0.5", "c", "start")
    lab(20, 244, "AUX2", "d", "start"); L((60, 240), (170, 240), (170, T[4]), c="VT")
    diode_v(170, 268, "-V2")
    comp(20, 270, 100, 60, "-M1", "ARB CKMTA12", "")
    pinl(120, T[4], "VT", "r")
    L((170, T[4]), (267, T[4]), c="VT"); L((123, T[4]), (170, T[4]), c="VT"); dot(170, T[4])
    diode_h(220, T[4], "-V1")
    lab(170, T[4] + 18, "-X3", "c"); lab(20, 384, "-X3: катоды -V1 и -V2 вместе", "c", "start"); lab(20, 398, "+ фиолетовый, один соединитель", "c", "start"); lab(262, T[4] + 18, "VT 0.5", "c", "end")
    lab(20, 352, "внутри: реле давления,", "c", "start"); lab(20, 366, "2 реле 12 В 40 А", "c", "start")

    comp(20, 420, 100, 160, "-B1", "датчик", "0,5–4,5 В")
    for k, t, c in ((5, "+5 V", "OG"), (6, "GND", "BU"), (7, "OUT", "YE")):
        pinl(120, T[k], t, "r")
        L((123, T[k]), (267, T[k]), c=c)
    lab(140, T[5] - 6, "OG 0.5", "c", "start"); lab(140, T[6] - 6, "BU 0.5", "c", "start"); lab(140, T[7] - 6, "YE 0.5", "c", "start")

    # inside
    comp(600, 70, 200, 160, "-A1", "M5Stack DinMeter", "12 В → 5 В")
    pinl(600, T[1], "GND"); pinl(600, T[2], "+12 V")
    pinl(650, 230, "PORT.B"); pinl(720, 230, "PORT.A")
    L((313, T[1]), (597, T[1]), c="BK"); L((313, T[2]), (597, T[2]), c="RD")
    o.append('<rect x="390" y="165" width="120" height="190" class="b"/>')
    lab(396, 159, "-K1", "d", "start"); lab(450, 330, "Mini Relay", "d"); lab(450, 346, "3 A", "c")
    # relay contact inside -K1, normally open: COM blade, NO fixed contact
    o.append(f'<line x1="393" y1="{T[3]}" x2="440" y2="{T[3]}" stroke="#111" stroke-width="2"/><line x1="440" y1="{T[3]}" x2="466" y2="{T[3]+48}" stroke="#111" stroke-width="2"/>'
             f'<line x1="393" y1="{T[4]}" x2="472" y2="{T[4]}" stroke="#111" stroke-width="2"/><line x1="472" y1="{T[4]}" x2="472" y2="{T[3]+56}" stroke="#111" stroke-width="2"/>')
    o.append(f'<circle cx="390" cy="{T[3]}" r="3" class="t"/><circle cx="390" cy="{T[4]}" r="3" class="t"/>')
    lab(398, T[3] - 6, "COM", "n", "start"); lab(398, T[4] - 6, "NO", "n", "start")
    L((313, T[3]), (387, T[3]), c="RD"); L((313, T[4]), (387, T[4]), c="VT")
    o.append('<circle cx="510" cy="245" r="3" class="t"/>')
    grove4([(650, 236), (650, 245), (516, 245)]); lab(530, 268, "-W1 Grove 5 см", "c", "start")
    comp(620, 400, 160, 180, "-A2", "ADC v1.1", "ADS1110, I²C")
    o.append('<circle cx="720" cy="400" r="3" class="t"/>')
    grove4([(720, 236), (720, 394)], ("WH", "YE", "BK", "RD")); lab(736, 320, "-W2 Grove 10 см", "c", "start")
    pinl(620, T[6], "GND"); pinl(620, T[7], "IN")
    L((313, T[6]), (617, T[6]), c="BU"); L((313, T[7]), (617, T[7]), c="YE")
    L((313, T[5]), (560, T[5]), (560, 360), (726, 360), c="OG"); dot(726, 360)
    lab(736, 364, "-X4 пайка на красную жилу W2", "c", "start")

    # title block
    o.append('<rect x="640" y="630" width="350" height="44" class="b"/>')
    lab(650, 648, "Wrangler Air · схема электрическая, вариант B (ADC)", "d", "start")
    lab(650, 666, "IEC 60617 / IEC 61082 · цвета IEC 60757 · лист 1/1", "c", "start")
    o.append("</svg>")
    return "".join(o)

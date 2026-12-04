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
    """Schematic C (rev 04.12.2026): own relay board -A2 (electrical/relay_board) replaces Unit 2Relay and the 0-25 V module.
    Power in on 2 wires through the right gland straight into -A2:X1; -A2:X2 feeds the DinMeter with one wire per terminal;
    -W1 (PORT.B) and -W3 (PORT.A) are Grove cables soldered into the board; -V1, -R1/-C1, the divider and -V4 live on the board.
    Circuit diagram in IEC 60617 / IEC 61082 style, wire colour codes per IEC 60757."""
    W = 2
    o = ['<svg viewBox="0 0 1100 1130" style="color:var(--fg);max-width:1100px;margin:0 auto;background:#fff;border-radius:8px">',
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
    o.append('<rect x="290" y="40" width="760" height="680" class="box"/>')
    lab(296, 34, "-A0  своя коробка 60×100×36, DinMeter внутри", "d", "start")

    def conn(x, y0, y1, top, bottom, sub=""):
        o.append(f'<rect x="{x}" y="{y0}" width="16" height="{y1-y0}" fill="var(--bg,#fff)" stroke="#111" stroke-width="1.5"/>')
        o.append(f'<line x1="{x+8}" y1="{y0}" x2="{x+8}" y2="{y1}" stroke="#111" stroke-width="1" stroke-dasharray="3 3"/>')
        if top: lab(x + 8, y0 - 8, top, "d")
        if bottom: lab(x + 8, y1 + 15, bottom, "d" if not sub else "c")
        if sub: lab(x + 8, y1 + 28, sub, "c")

    def gland(y0, y1):
        o.append(f'<rect x="284" y="{y0}" width="12" height="{y1-y0}" fill="#555"/>')

    def tpin(x, y, t, anchor="start", dx=8, dy=4):
        o.append(f'<circle cx="{x}" cy="{y}" r="3" class="t"/>')
        lab(x + (dx if anchor == "start" else -dx), y + dy, t, "n", anchor)

    # ---- power in: AUX1 -> -F1 -> -X7 2P -> right gland, 2 wires ----
    GB, GR = 100, 130                          # BK and RD through the right gland
    L((110, GB), (281, GB), c="BK"); L((110, GB), (110, GB + 6), c="BK"); ground(110, GB + 6)
    lab(98, GB + 4, "масса 31", "d", "end"); lab(266, GB - 6, "BK 0.5", "c", "end")
    lab(20, GR + 4, "AUX1", "d", "start"); L((60, GR), (281, GR), c="RD")
    fuse_h(95, GR, "", ""); lab(95, GR + 24, "-F1 3 A", "d")
    lab(266, GR - 6, "RD 0.5", "c", "end")
    conn(196, GB - 12, GR + 12, "-X7", "2P")
    gland(GB - 10, GR + 10)
    lab(300, 58, "ввод M12 правый: 2 провода, RD +12 В и BK масса, прямо на -A2:X1", "c", "start")

    # ---- -A2 relay board (electrical/relay_board) ----
    AX0, AX1, AY0, AY1 = 420, 780, 300, 615
    o.append(f'<rect x="{AX0}" y="{AY0}" width="{AX1-AX0}" height="{AY1-AY0}" class="b" stroke-width="2"/>')
    lab(AX0 + 6, AY0 - 6, "-A2  плата реле (electrical/relay_board)", "d", "start")
    X1G, X1P = 330, 350                        # -A2:X1 2 GND, 1 +12 V
    L((296, GB), (340, GB), (340, X1G), (AX0 - 3, X1G), c="BK")
    L((296, GR), (320, GR), (320, X1P), (AX0 - 3, X1P), c="RD")
    tpin(AX0, X1G, "X1:2 GND"); tpin(AX0, X1P, "X1:1 +12 В")
    # -A2:X2 on the top edge -> DinMeter, one wire each
    DG, DP = 80, 200
    L((690, AY0 - 3), (690, DG), (817, DG), c="BK"); L((720, AY0 - 3), (720, DP), (817, DP), c="RD")
    tpin(690, AY0, "X2:2", "end", 6, 16); tpin(720, AY0, "X2:1", "start", 6, 16)
    lab(700, DG - 6, "BK 0.5", "c", "start"); lab(730, DP - 6, "RD 0.5", "c", "start")
    # outputs and sensor on the left edge
    OGY, VTY = 480, 496
    S5, SG, SS = 520, 536, 552
    tpin(AX0, OGY, "X3:1 OG"); tpin(AX0, VTY, "X3:2 VT")
    tpin(AX0, S5, "X4:1 +5 В"); tpin(AX0, SG, "X4:2 GND"); tpin(AX0, SS, "X4:3 сигнал")
    inner = ("K1 клапан ← G1, K2 компрессор ← G2",
             "реле SRD-12VDC-SL-C, ключи BC337",
             "V5, V6 1N4007 на катушках",
             "-V1 1N4007 в VT, полоска к X3:2",
             "R6 30k / R7 7,5k + C2 → G15, 1:5",
             "-R1 10 кОм в сигнал G13, -C1 по желанию",
             "-V4 1.5KE27A на X1, по желанию",
             "мосты +12 В и GND дорожками на плате")
    for i, t in enumerate(inner):
        lab(540, 360 + i * 16, t, "c", "start")
    lab(540, 360 + len(inner) * 16 + 8, "схема: relay_board_schematic.png", "d", "start")

    # DinMeter -A1
    comp(820, 60, 200, 175, "-A1", "M5Stack DinMeter", "12 В → 5 В")
    pinl(820, DG, "GND"); pinl(820, DP, "+12 V")
    for x, t in ((870, "PORT.B"), (970, "PORT.A")):
        o.append(f'<circle cx="{x}" cy="235" r="3" class="t"/>'); lab(x, 225, t, "n")
    # -W1 Grove PORT.B and -W3 Grove PORT.A, cut and soldered into -A2
    W1Y, W3Y = 420, 580
    grove4([(870, 238), (870, W1Y), (AX1 + 3, W1Y)], order=("BK", "RD", "YE", "WH"))
    grove4([(970, 238), (970, W3Y), (AX1 + 3, W3Y)], order=("BK", "RD", "YE", "WH"))
    for y in (W1Y, W3Y):
        o.append(f'<rect x="{AX1-4}" y="{y-10}" width="8" height="20" fill="#555"/>')
    lab(800, W1Y - 14, "-W1 PORT.B", "c", "start")
    lab(800, W1Y + 24, "WH G1, YE G2, BK", "c", "start"); lab(800, W1Y + 38, "RD 5V не подкл.", "c", "start"); lab(800, W1Y + 52, "впаян в плату", "c", "start")
    lab(800, W3Y - 14, "-W3 PORT.A", "c", "start")
    lab(800, W3Y + 24, "WH G15, YE G13", "c", "start"); lab(800, W3Y + 38, "RD 5V, BK GND", "c", "start"); lab(800, W3Y + 52, "впаян в плату", "c", "start")

    # left gland: OG, VT, then -W2 (3 wires)
    L((AX0 - 3, OGY), (296, OGY), c="OG"); L((AX0 - 3, VTY), (296, VTY), c="VT")
    L((AX0 - 3, S5), (296, S5), c="RD", w=2); L((AX0 - 3, SG), (296, SG), c="BK", w=2); L((AX0 - 3, SS), (296, SS), c="YE", w=2)
    gland(OGY - 10, SS + 12)
    lab(300, SS + 34, "ввод M12 левый:", "c", "start")
    lab(300, SS + 48, "VT, OG, -W2", "c", "start")

    # ---- outside, outputs: -X8 2P (1 VT, 2 OG) ----
    conn(228, OGY - 12, VTY + 10, "-X8 2P", "")
    L((228, OGY), (60, OGY), (60, 505), c="OG"); L((281, OGY), (244, OGY), c="OG"); lab(150, OGY - 6, "OG 0.5", "c", "end")
    # deflate valve -Y1, -V3 across the coil: stripe (cathode) on OG, anode on ground
    o.append('<rect x="20" y="505" width="110" height="50" class="b"/>'); lab(26, 501, "-Y1", "d", "start")
    lab(75, 526, "клапан 2W040-10", "d"); lab(75, 542, "12 В, NC, Ø4", "c")
    L((150, OGY), (150, 520), c="OG"); diode_up(150, 528, "-V3"); L((150, 536), (150, 570), (70, 570), (70, 555), c="BK"); dot(150, OGY)
    L((100, 570), (100, 574), c="BK"); ground(100, 574); dot(100, 570)
    lab(20, 600, "-V3 1N4007, полоска к OG", "c", "start")
    # compressor -M1: relay path (-V1 on -A2) and AUX2 bypass -V2 meet at -X3 on the ARB violet wire
    MY = 700
    L((281, VTY), (244, VTY), c="VT"); L((228, VTY), (222, VTY), (222, MY), (165, MY), c="VT")
    lab(20, 618, "своя цепь, предохранитель", "c", "start"); lab(20, 632, "по своей схеме, F2 здесь нет", "c", "start")
    lab(20, 649, "AUX2", "d", "start"); L((60, 645), (165, 645), (165, MY), c="VT")
    diode_v(165, 670, "-V2")
    o.append(f'<rect x="20" y="{MY-26}" width="100" height="60" class="b"/>'); lab(26, MY - 32, "-M1", "d", "start")
    lab(70, MY - 8, "ARB CKMTA12", "d")
    pinl(120, MY + 14, "VT", "r"); L((123, MY + 14), (140, MY + 14), (140, MY), (165, MY), c="VT"); dot(165, MY)
    lab(165, MY + 22, "-X3", "c")
    lab(20, MY + 50, "внутри ARB: реле давления,", "c", "start"); lab(20, MY + 64, "2 реле 12 В 40 А", "c", "start")

    # sensor -B1 on the end of the 2 m Grove -W2, own connector -X6 JWPF 3P
    S = {"+5V": 835, "GND": 865, "OUT": 895}
    o.append('<rect x="20" y="805" width="100" height="120" class="b"/>'); lab(26, 799, "-B1", "d", "start")
    lab(64, 824, "датчик", "d"); lab(28, 918, "0–3,3 В", "c", "start")
    for t, y in S.items():
        pinl(120, y, t, "r")
    conn(170, 821, 909, "-X6", "JWPF 3P")
    L((123, S["+5V"]), (170, S["+5V"]), c="RD", w=2); L((123, S["GND"]), (170, S["GND"]), c="BK", w=2); L((123, S["OUT"]), (170, S["OUT"]), c="YE", w=2)
    L((281, S5), (254, S5), (254, S["+5V"]), (186, S["+5V"]), c="RD", w=2)
    L((281, SG), (258, SG), (258, S["GND"]), (186, S["GND"]), c="BK", w=2)
    L((281, SS), (262, SS), (262, S["OUT"]), (186, S["OUT"]), c="YE", w=2)
    lab(248, 780, "-W2", "c", "end")
    lab(178, 939, "1 RD · 2 BK · 3 YE", "c")

    notes = ("-X7 вход 2P: 1 RD +12 В после -F1, 2 BK масса. Правый ввод M12: только эти 2 провода, прямо в -A2:X1.",
             "-A2 плата реле (electrical/relay_board) вместо Unit 2Relay и модуля 0-25 V: K1 клапан (G1), K2 компрессор (G2), делитель 1:5 на G15, -R1 в G13, -V1 в VT.",
             "DinMeter питается одной парой от -A2:X2 (по жиле в клемме). Мосты +12 В и GND только дорожками на плате: без скруток, WAGO и сдвоенных гильз.",
             "-W1 (PORT.B) и -W3 (PORT.A): Grove-кабели, разъём у платы отрезан, жилы впаяны в плату. RD 5V от PORT.B не подключён, изолирован.",
             "-X8 выход 2P: 1 VT к ARB (через -V1 на плате и -X3), 2 OG к клапану. Левый ввод M12: VT, OG и Grove 2 м -W2. Масса клапана на шпильку у манифолда.",
             "-X6 JWPF 3P на конце -W2 у датчика: 1 RD +5 В, 2 BK GND, 3 YE сигнал. Другой конец -W2 в -A2:X4, жилы в гильзах 0,25. -C1 и -V4 на плате по желанию.",
             "AUX2 и -V2 по своей схеме, без F2. Прошивка без изменений: те же G1, G2, G13, G15, делитель 1:5.",
             "Разъёмы -X7, -X8 из набора герморазъёмов, хвосты ~20 см из гермовводов, коробка отключается от жгута.")
    for i, t in enumerate(notes):
        lab(20, 968 + i * 15, t, "c", "start")

    # title block
    o.append('<rect x="650" y="1082" width="400" height="44" class="b"/>')
    lab(660, 1100, "Wrangler Air · электросхема C: спуск и напряжение", "d", "start")
    lab(660, 1118, "IEC 60617 / IEC 61082 · цвета IEC 60757 · лист 1/1 · ред. 04.12.2026", "c", "start")
    o.append("</svg>")
    return "".join(o)


def render_def(png="power_schematic_def.png", html="power_schematic_def.html"):
    """Write power_schematic_def.html and the PNG (Playwright, Chromium, device scale 2) next to this file."""
    import os
    from playwright.sync_api import sync_playwright
    here = os.path.dirname(os.path.abspath(__file__))
    page = '<meta charset="utf-8"><body style="margin:0;--f:Inter,system-ui,sans-serif">' + power_svg_iec_def()
    open(os.path.join(here, html), "w").write(page)
    with sync_playwright() as p:
        b = p.chromium.launch()
        pg = b.new_page(viewport={"width": 1100, "height": 1130}, device_scale_factor=2)
        pg.set_content(page)
        pg.wait_for_timeout(200)
        pg.screenshot(path=os.path.join(here, png), clip={"x": 0, "y": 0, "width": 1100, "height": 1130})
        b.close()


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


if __name__ == "__main__" and len(__import__("sys").argv) > 1 and __import__("sys").argv[1] == "def":
    render_def()

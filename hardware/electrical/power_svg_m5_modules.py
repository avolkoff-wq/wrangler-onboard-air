"""Wrangler Air, schematic C on stock M5 modules (Unit 2Relay -K1 + 0-25 V module -A3), the variant that is actually built.
Taken from power_svg.py at commit eddf7c7 (rev 03.12.2026); change of 18.12.2026: valve ground on the BLK wire of the ARB plug X1.
The relay board variant (-A2) lives in power_svg.py / power_schematic_def.png.
Run: python3 power_svg_m5_modules.py  -> power_schematic_m5_modules.html and .png next to this file."""


def power_svg_m5_modules():
    """Schematic C on M5 modules, as built (rev 18.12.2026): Unit 2Relay -K1 (relay 1 valve -Y1 on G1, relay 2 compressor on G2), sensor on G13 via -R1,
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
    L((100, 490), (100, 500), c="BK"); dot(100, 490); o.append('<circle cx="100" cy="503" r="3" class="t"/>'); lab(108, 507, "BLK, X1 ARB", "c", "start")
    lab(20, 524, "-V3 1N4007, полоска к OG", "c", "start")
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
             "-X8 выход 2P: 1 VT к ARB (через -V1, -X3), 2 OG к клапану. Левый ввод M12: VT, OG и Grove 2 м. Масса клапана на BLK малого разъёма X1 компрессора (запасной вариант: шпилька массы).",
             "-X6 JWPF 3P на конце Grove 2 м у датчика: 1 RD +5 В, 2 BK GND, 3 YE сигнал. -R1 10 кОм в YE у PORT.A, -C1 по желанию.",
             "-V4 1.5KE27A по желанию, на клеммах DinMeter после -F1: гасит выбросы, при переполюсовке сжигает -F1. AUX2 и -V2 по своей схеме, без F2.",
             "Разъёмы -X7, -X8 из набора герморазъёмов, хвосты ~20 см из гермовводов, коробка отключается от жгута.")
    for i, t in enumerate(notes):
        lab(20, 888 + i * 15, t, "c", "start")

    # title block
    o.append('<rect x="650" y="1008" width="400" height="44" class="b"/>')
    lab(660, 1026, "Wrangler Air · схема C на модулях M5, как собрано", "d", "start")
    lab(660, 1044, "IEC 60617 / IEC 61082 · цвета IEC 60757 · лист 1/1 · ред. 18.12.2026", "c", "start")
    o.append("</svg>")
    return "".join(o)



def render(png="power_schematic_m5_modules.png", html="power_schematic_m5_modules.html"):
    """Write the HTML and the PNG (Playwright, Chromium, device scale 2) next to this file."""
    import os
    from playwright.sync_api import sync_playwright
    here = os.path.dirname(os.path.abspath(__file__))
    page = '<meta charset="utf-8"><body style="margin:0;--f:Inter,system-ui,sans-serif">' + power_svg_m5_modules()
    open(os.path.join(here, html), "w").write(page)
    with sync_playwright() as p:
        b = p.chromium.launch()
        pg = b.new_page(viewport={"width": 1100, "height": 1060}, device_scale_factor=2)
        pg.set_content(page)
        pg.wait_for_timeout(200)
        pg.screenshot(path=os.path.join(here, png), clip={"x": 0, "y": 0, "width": 1100, "height": 1060})
        b.close()


if __name__ == "__main__":
    render()

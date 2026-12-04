"""Relay board -A2 for Wrangler Air (owner decision 04.12.2026): replaces M5Stack Unit 2Relay and the 0-25 V module.

Perfboard 70 x 50 mm, double-sided, 2.54 mm grid, 24 x 18 holes, drawn landscape: x = column 0..23 (left to right),
y = row 0..17 (top to bottom), component side up. Inputs (X1, X2, the PORT.B Grove) on the top edge, outputs (X3, X4)
on the bottom edge. +12 V bus along the top edge (row 0), GND bus along the bottom edge (row 17) plus one GND spine
down column 10 between the relays. All connections are solder bridges / bare wire on the bottom, no top-side links.

Writes relay_board_layout.png (top view + mirrored bottom view) and relay_board_schematic.png next to this file.
A connectivity check runs first: every hole carries at most one net, every bridge joins neighbouring holes,
every net is one connected piece. Run: python3 relay_board.py
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
P = 2.54                                   # hole pitch, mm
BW, BH = 70.0, 50.0                        # board, mm (landscape)
NX, NY = 24, 18                            # holes
MX, MY = (BW - (NX - 1) * P) / 2, (BH - (NY - 1) * P) / 2   # 5.79 / 3.41 mm from the edge to the first hole

NETS = {  # name: (colour, legend)
    "P12": ("#d42020", "+12 В (после F1)"),
    "GND": ("#111111", "GND"),
    "K1L": ("#1f5fd6", "K1 катушка низ → Q1 C"),
    "K2L": ("#4ea8de", "K2 катушка низ → Q2 C"),
    "B1": ("#2a9d4b", "база Q1"),
    "B2": ("#7cc45a", "база Q2"),
    "G1": ("#8d959e", "G1 (WH PORT.B)"),
    "G2": ("#e0a800", "G2 (YE PORT.B)"),
    "OG": ("#ff7a00", "OG клапан"),
    "VTR": ("#c39be6", "K2 NO → V1"),
    "VT": ("#7b2cbf", "VT к ARB (после V1)"),
    "G13": ("#b8860b", "G13 (YE PORT.A)"),
    "SIG": ("#f2c94c", "сигнал датчика"),
    "G15": ("#5f6b7a", "G15 делитель (WH PORT.A)"),
    "P5": ("#e75480", "+5 В датчика (RD PORT.A)"),
    "NC1": ("#bbbbbb", "NC, не используется"),
    "NC2": ("#bbbbbb", "NC, не используется"),
}

# ---------------- components: (designator, kind, pins [(label, (x, y), net)], value, extra) ----------------
COMP = [
    ("X1", "kf2", [("1", (11, 1), "P12"), ("2", (13, 1), "GND")], "ВХОД", {"edge": "top", "names": ("+12", "GND")}),
    ("X2", "kf2", [("1", (15, 1), "P12"), ("2", (17, 1), "GND")], "DinMeter", {"edge": "top", "names": ("+12", "GND")}),
    ("X3", "kf2", [("1", (9, 16), "OG"), ("2", (11, 16), "VT")], "ВЫХОДЫ", {"edge": "bottom", "names": ("OG", "VT")}),
    ("X4", "kf3", [("3", (14, 16), "SIG"), ("2", (16, 16), "GND"), ("1", (18, 16), "P5")], "ДАТЧИК",
     {"edge": "bottom", "names": ("сигн", "GND", "+5")}),
    ("K1", "srd", [("COM", (6, 5), "P12"), ("~", (4, 6), "K1L"), ("~", (9, 6), "P12"), ("NC", (4, 11), "NC1"), ("NO", (9, 11), "OG")],
     "клапан", {}),
    ("K2", "srd", [("COM", (18, 5), "P12"), ("~", (16, 6), "K2L"), ("~", (21, 6), "P12"), ("NC", (16, 11), "NC2"), ("NO", (21, 11), "VTR")],
     "компрессор", {}),
    ("Q1", "to92", [("C", (1, 7), "K1L"), ("B", (1, 8), "B1"), ("E", (1, 9), "GND")], "BC337", {}),
    ("Q2", "to92", [("C", (13, 8), "K2L"), ("B", (13, 9), "B2"), ("E", (13, 10), "GND")], "BC337", {}),
    ("R2", "res", [("", (0, 3), "G1"), ("", (0, 7), "B1")], "1k", {}),
    ("R3", "res", [("", (2, 9), "B1"), ("", (2, 13), "GND")], "10k", {}),
    ("R4", "res", [("", (12, 4), "G2"), ("", (12, 8), "B2")], "1k", {}),
    ("R5", "res", [("", (11, 5), "GND"), ("", (11, 9), "B2")], "10k", {}),
    ("R6", "res", [("", (22, 1), "P12"), ("", (22, 5), "G15")], "30k", {}),
    ("R7", "res", [("", (22, 6), "G15"), ("", (22, 10), "GND")], "7,5k", {}),
    ("R1", "res", [("", (14, 14), "SIG"), ("", (18, 14), "G13")], "10k", {}),
    ("C2", "cap", [("", (23, 6), "G15"), ("", (23, 8), "GND")], "100n", {}),
    ("C1", "cap", [("", (20, 14), "G13"), ("", (22, 14), "GND")], "100n", {"opt": True}),
    ("V5", "dio", [("A", (2, 3), "K1L"), ("K", (6, 3), "P12")], "1N4007", {}),
    ("V6", "dio", [("A", (14, 3), "K2L"), ("K", (18, 3), "P12")], "1N4007", {}),
    ("V1", "dio", [("A", (21, 13), "VTR"), ("K", (17, 13), "VT")], "1N4007", {}),
    ("V4", "tvs", [("K", (8, 3), "P12"), ("A", (10, 3), "GND")], "1.5KE27A", {"opt": True}),
]

# Grove wires soldered straight into the board (cable cut, connector off): (cable, colour, hole or None, net, text)
GROVE = [
    ("W1", "#a7adb4", (0, 2), "G1", "WH G1"),
    ("W1", "#e0a800", (12, 3), "G2", "YE G2"),
    ("W1", "#111111", (10, 4), "GND", "BK GND"),
    ("W1", "#d42020", None, None, "RD 5V: не подключать, изолировать"),
    ("W3", "#a7adb4", (23, 5), "G15", "WH G15"),
    ("W3", "#e0a800", (19, 14), "G13", "YE G13"),
    ("W3", "#d42020", (20, 15), "P5", "RD 5V"),
    ("W3", "#111111", (23, 16), "GND", "BK GND"),
]

# bottom-side bridges: polylines through neighbouring holes, per net
TRACKS = {
    "P12": [[(6, 0), (22, 0)], [(11, 0), (11, 1)], [(15, 0), (15, 1)], [(6, 0), (6, 6), (9, 6)], [(8, 0), (8, 3)],
            [(18, 0), (18, 6), (21, 6)], [(22, 0), (22, 1)]],
    "GND": [[(0, 17), (23, 17)], [(10, 2), (10, 17)], [(10, 2), (17, 2)], [(13, 1), (13, 2)], [(17, 1), (17, 2)],
            [(11, 5), (10, 5)], [(13, 10), (10, 10)], [(1, 9), (1, 17)], [(2, 13), (1, 13)],
            [(22, 10), (22, 17)], [(23, 8), (23, 10), (22, 10)], [(16, 16), (16, 17)], [(23, 16), (23, 17)]],
    "K1L": [[(4, 6), (2, 6), (2, 3)], [(1, 7), (2, 7), (2, 6)]],
    "B1": [[(0, 7), (0, 8), (2, 8), (2, 9)]],
    "G1": [[(0, 2), (0, 3)]],
    "K2L": [[(16, 6), (14, 6), (14, 3)], [(13, 8), (13, 6), (14, 6)]],
    "B2": [[(12, 8), (12, 9), (13, 9)], [(11, 9), (12, 9)]],
    "G2": [[(12, 3), (12, 4)]],
    "OG": [[(9, 11), (9, 16)]],
    "VTR": [[(21, 11), (21, 13)]],
    "VT": [[(17, 13), (11, 13), (11, 16)]],
    "G13": [[(18, 14), (20, 14)]],
    "SIG": [[(14, 14), (14, 16)]],
    "P5": [[(20, 15), (20, 16), (18, 16)]],
    "G15": [[(23, 5), (22, 5), (22, 6), (23, 6)]],
}


def expand(poly):
    """All holes on an orthogonal polyline, in order."""
    pts = [poly[0]]
    for (x0, y0), (x1, y1) in zip(poly, poly[1:]):
        assert x0 == x1 or y0 == y1, f"diagonal bridge {poly}"
        dx, dy = (x1 > x0) - (x1 < x0), (y1 > y0) - (y1 < y0)
        x, y = x0, y0
        while (x, y) != (x1, y1):
            x, y = x + dx, y + dy
            pts.append((x, y))
    return pts


def check():
    owner, errs = {}, []

    def claim(h, net, what):
        x, y = h
        if not (0 <= x < NX and 0 <= y < NY):
            errs.append(f"{what}: hole {h} off the board")
        if owner.get(h, net) != net:
            errs.append(f"{what}: hole {h} is {owner[h]} and {net}")
        owner.setdefault(h, net)

    leads = {}
    for des, kind, pins, *_ in COMP:
        for lab, h, net in pins:
            if h in leads:
                errs.append(f"{des}: hole {h} already used by {leads[h]}")
            leads[h] = des
            claim(h, net, des)
    for cab, col, h, net, txt in GROVE:
        if h:
            if h in leads:
                errs.append(f"{cab} {txt}: hole {h} already used by {leads[h]}")
            leads[h] = cab
            claim(h, net, cab)
    adj = {}
    for net, polys in TRACKS.items():
        for poly in polys:
            pts = expand(poly)
            for h in pts:
                claim(h, net, f"track {net}")
            for a, b in zip(pts, pts[1:]):
                adj.setdefault(a, set()).add(b); adj.setdefault(b, set()).add(a)
    # every net in one piece
    pins_by_net = {}
    for des, kind, pins, *_ in COMP:
        for lab, h, net in pins:
            pins_by_net.setdefault(net, []).append((des, h))
    for cab, col, h, net, txt in GROVE:
        if h:
            pins_by_net.setdefault(net, []).append((cab, h))
    for net, lst in pins_by_net.items():
        if net.startswith("NC"):
            continue
        seen, stack = {lst[0][1]}, [lst[0][1]]
        while stack:
            for n in adj.get(stack.pop(), ()):
                if n not in seen:
                    seen.add(n); stack.append(n)
        for des, h in lst:
            if h not in seen:
                errs.append(f"net {net}: {des} at {h} not connected")
    return errs, owner


# ---------------- drawing ----------------
FONT = "Inter, system-ui, sans-serif"
CSS = (f"<style>text{{font-family:{FONT}}}.t{{font:600 13px {FONT};fill:#1d232b}}.s{{font:11px {FONT};fill:#38404a}}"
       f".d{{font:700 12px {FONT};fill:#111}}.h{{font:700 17px {FONT};fill:#1d232b}}.n{{font:12px {FONT};fill:#333}}"
       f".c{{font:11px {FONT};fill:#555}}.v{{font:600 10px {FONT};fill:#1d232b;paint-order:stroke;stroke:#e7efd9;stroke-width:3px;stroke-linejoin:round}}.pl{{font:600 9px {FONT};fill:#333}}</style>")


class View:
    """Board view: top (component side) or bottom (mirrored about the vertical axis)."""

    def __init__(self, ox, oy, S, mirror=False):
        self.ox, self.oy, self.S, self.m = ox, oy, S, mirror

    def mm(self, X, Y):                    # board mm (top-view coordinates) to px
        if self.m:
            X = BW - X
        return self.ox + X * self.S, self.oy + Y * self.S

    def h(self, x, y):                     # hole centre px
        return self.mm(MX + x * P, MY + y * P)

    def d(self, v):                        # mm to px
        return v * self.S


def esc(t):
    return t.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def txt(o, x, y, t, cls="s", anchor="middle", extra=""):
    o.append(f'<text x="{x:.1f}" y="{y:.1f}" class="{cls}" text-anchor="{anchor}"{extra}>{esc(t)}</text>')


def board_base(o, V, title, sub):
    x0, y0 = V.mm(0, 0); x1, y1 = V.mm(BW, BH)
    x0, x1 = min(x0, x1), max(x0, x1)
    o.append(f'<rect x="{x0}" y="{y0}" width="{x1-x0}" height="{y1-y0}" rx="{V.d(1.2)}" fill="#e7efd9" stroke="#6b7a55" stroke-width="1.5"/>')
    txt(o, x0, y0 - 118, title, "h", "start"); txt(o, x0, y0 - 100, sub, "s", "start")
    for cx, cy in ((3, 3), (BW - 3, 3), (3, BH - 3), (BW - 3, BH - 3)):     # corner mounting holes
        px, py = V.mm(cx, cy)
        o.append(f'<circle cx="{px}" cy="{py}" r="{V.d(1.0)}" fill="#fff" stroke="#6b7a55" stroke-width="1.2"/>')
    for x in range(NX):
        for y in range(NY):
            px, py = V.h(x, y)
            o.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{V.d(0.85):.1f}" fill="#e3b866" stroke="#b8863a" stroke-width="0.6"/>'
                     f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{V.d(0.42):.1f}" fill="#4a3a20"/>')
    # column / row numbers on the board margin
    for x in range(0, NX, 1):
        px, py = V.h(x, 0)
        if x % 2 == 0 or x == NX - 1:
            txt(o, px, y1 + 13, str(x + 1), "pl")
    for y in range(NY):
        px, py = V.h(0, y)
        if y % 2 == 0 or y == NY - 1:
            sx = x0 - 6 if not V.m else x1 + 6
            txt(o, sx, py + 3, str(y + 1), "pl", "end" if not V.m else "start")


def draw_top(o, V):
    board_base(o, V, "Вид сверху (сторона деталей), масштаб 1:1 × 9",
               "плата 70 × 50 мм, 24 × 18 отверстий, шаг 2,54; 4 крепёжных отверстия Ø2 (по месту)")
    S = V.d(1)
    fill = {"srd": "#2f6fb5", "kf2": "#2c8c4a", "kf3": "#2c8c4a"}
    for des, kind, pins, val, ex in COMP:
        hs = [V.h(*h) for _, h, _ in pins]
        dash = ' stroke-dasharray="4 3"' if ex.get("opt") else ""
        if kind == "srd":
            (cx, _), (c1x, c1y), (c2x, _), _, (n1x, n1y) = hs
            mx = (c1x + c2x) / 2
            top, bot = c1y - V.d(1.95 + 2.45 - 0.0) + V.d(0.0), n1y + V.d(2.4)
            top = hs[0][1] - V.d(2.4)
            o.append(f'<rect x="{mx - V.d(7.75):.1f}" y="{top:.1f}" width="{V.d(15.5):.1f}" height="{bot-top:.1f}" rx="3" fill="#3d7cc9" fill-opacity="0.82" stroke="#1d4f8a" stroke-width="1.5"/>')
            txt(o, mx, top + V.d(6.5), des, "h", extra=' style="fill:#fff;stroke:none"')
            txt(o, mx, top + V.d(10.2), "SRD-12VDC-SL-C", "v", extra=' style="fill:#fff;stroke:none"')
            txt(o, mx, top + V.d(13.3), val, "v", extra=' style="fill:#fff;stroke:none"')
            for lab, (px, py) in zip(("COM", "~", "~", "NC", "NO"), hs):
                o.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{V.d(0.9):.1f}" fill="#fff" stroke="#1d4f8a"/>')
                txt(o, px, py + (V.d(3.0) if lab in ("NC", "NO") else -V.d(1.4)), lab, "pl", extra=' style="fill:#fff;stroke:none"')
        elif kind in ("kf2", "kf3"):
            xs = [p[0] for p in hs]; py = hs[0][1]
            xa, xb = min(xs) - V.d(2.54), max(xs) + V.d(2.54)
            if ex["edge"] == "top":
                ya, yb = py - V.d(4.0), py + V.d(3.4)
            else:
                ya, yb = py - V.d(3.4), py + V.d(4.0)
            o.append(f'<rect x="{xa:.1f}" y="{ya:.1f}" width="{xb-xa:.1f}" height="{yb-ya:.1f}" rx="2" fill="#38a35c" fill-opacity="0.85" stroke="#1f6b3a" stroke-width="1.5"/>')
            face = ya if ex["edge"] == "top" else yb - V.d(1.6)
            for (px, _), nm in zip(hs, ex["names"]):
                o.append(f'<rect x="{px - V.d(1.6):.1f}" y="{face:.1f}" width="{V.d(3.2):.1f}" height="{V.d(1.6):.1f}" fill="#1b3d26"/>')
                o.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{V.d(1.4):.1f}" fill="#d9dde2" stroke="#444"/>'
                         f'<line x1="{px - V.d(0.9):.1f}" y1="{py:.1f}" x2="{px + V.d(0.9):.1f}" y2="{py:.1f}" stroke="#444" stroke-width="1.5"/>')
            lab_y = ya - 6 if ex["edge"] == "top" else yb + 15
            txt(o, (xa + xb) / 2, lab_y, f"{des} {val}", "d")
            for (px, _), nm, (pl, _, _) in zip(hs, ex["names"], pins):
                ty = (yb - V.d(0.8)) if ex["edge"] == "top" else (ya + V.d(1.7))
                txt(o, px, ty, nm, "pl", extra=' style="fill:#fff;stroke:none"')
        elif kind == "to92":
            (cx, cy), _, (ex_, ey) = hs
            mid = (cy + ey) / 2
            flat = cx - V.d(1.0)
            o.append(f'<path d="M{flat:.1f},{mid - V.d(2.4):.1f} L{flat:.1f},{mid + V.d(2.4):.1f} '
                     f'A{V.d(2.8):.1f},{V.d(2.4):.1f} 0 0 0 {flat:.1f},{mid - V.d(2.4):.1f} Z" fill="#2b2b2b" fill-opacity="0.85" stroke="#000"/>')
            for lab, (px, py) in zip("CBE", hs):
                o.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{V.d(0.6):.1f}" fill="#ddd"/>')
                txt(o, px + V.d(2.6), py + 3, lab, "pl", extra=' style="fill:#fff;stroke:none"')
            if des == "Q1":
                txt(o, flat - 4, mid - 2, f"{des}", "d", "end"); txt(o, flat - 4, mid + 10, val, "v", "end")
            else:
                txt(o, cx, ey + V.d(3.4), f"{des} {val}", "v")
        elif kind in ("res", "dio", "cap"):
            (ax, ay), (bx, by) = hs
            horiz = abs(ay - by) < 1
            L = {"res": 6.3, "dio": 5.2, "cap": 4.0}[kind]; Wd = {"res": 2.4, "dio": 2.7, "cap": 2.6}[kind]
            mx, my = (ax + bx) / 2, (ay + by) / 2
            o.append(f'<line x1="{ax}" y1="{ay}" x2="{bx}" y2="{by}" stroke="#9aa1a8" stroke-width="2"{dash}/>')
            w, h = (V.d(L), V.d(Wd)) if horiz else (V.d(Wd), V.d(L))
            col = {"res": "#e9d7a8", "dio": "#262626", "cap": "#e8a23a"}[kind]
            rx = V.d(1.2) if kind != "dio" else 2
            o.append(f'<rect x="{mx - w/2:.1f}" y="{my - h/2:.1f}" width="{w:.1f}" height="{h:.1f}" rx="{rx:.1f}" fill="{col}" stroke="#555" stroke-width="1"{dash}/>')
            if kind == "dio":                                  # silver stripe at the cathode (pin K = second)
                kx, ky = bx, by
                if horiz:
                    sx = mx + (w / 2 - V.d(1.0)) * (1 if kx > ax else -1)
                    o.append(f'<rect x="{sx - V.d(0.45):.1f}" y="{my - h/2:.1f}" width="{V.d(0.9):.1f}" height="{h:.1f}" fill="#d8d8d8"/>')
                else:
                    sy = my + (h / 2 - V.d(1.0)) * (1 if ky > ay else -1)
                    o.append(f'<rect x="{mx - w/2:.1f}" y="{sy - V.d(0.45):.1f}" width="{w:.1f}" height="{V.d(0.9):.1f}" fill="#d8d8d8"/>')
            for px, py in hs:
                o.append(f'<circle cx="{px}" cy="{py}" r="{V.d(0.55):.1f}" fill="#9aa1a8"/>')
            # labels beside the body
            if kind == "dio":
                txt(o, mx - (V.d(0.6) if bx > ax else -V.d(0.6)), my + 3.5, des, "v", extra=' style="fill:#fff;stroke:none"')
            elif horiz and des != "C1":
                txt(o, mx, my - h / 2 - 3, f"{des} {val}", "v")
            else:
                side = -1 if des in ("R2", "R6", "R7", "C2") else 1
                if des in ("R6", "R7", "C2", "C1"):
                    lx = V.h(23, 0)[0] + V.d(1.6)
                    ly = my if des != "R7" else my + V.d(2.2)
                    if des == "C1":
                        ly = my - V.d(1.6)
                    txt(o, lx, ly, des, "v", "start"); txt(o, lx, ly + 11, val, "v", "start")
                else:
                    txt(o, mx + w / 2 + 3, my, des, "v", "start"); txt(o, mx + w / 2 + 3, my + 11, val, "v", "start")
        elif kind == "tvs":
            (kx, ky), (ax, ay) = hs
            o.append(f'<path d="M{kx},{ky} C{kx},{ky - V.d(3)} {ax},{ay - V.d(3)} {ax},{ay}" fill="none" stroke="#9aa1a8" stroke-width="2" stroke-dasharray="4 3"/>')
            o.append(f'<circle cx="{kx}" cy="{ky}" r="{V.d(2.65):.1f}" fill="#262626" fill-opacity="0.85" stroke="#000" stroke-dasharray="4 3"/>')
            o.append(f'<circle cx="{kx}" cy="{ky}" r="{V.d(1.9):.1f}" fill="none" stroke="#d8d8d8" stroke-width="{V.d(0.7):.1f}"/>')
            o.append(f'<circle cx="{ax}" cy="{ay}" r="{V.d(0.55):.1f}" fill="#9aa1a8"/>')
            txt(o, kx - V.d(2.9), ky - V.d(3.6), f"{des} {val}", "v", "end")
            txt(o, kx - V.d(2.9), ky - V.d(3.6) + 10, "стоя, по желанию", "v", "end")
    # Grove wires on top, soldered into holes
    W1in = V.mm(MX + 4 * P, -6)[0], V.mm(0, -6)[1]
    W3in = V.mm(BW + 5, 0)[0], V.h(0, 11)[1]
    for i, (cab, col, h, net, t) in enumerate(GROVE):
        k = i if cab == "W1" else i - 4
        if cab == "W1":
            sx, sy = W1in[0] + (k - 1.5) * 5, W1in[1]
        else:
            sx, sy = W3in[0], W3in[1] + (k - 1.5) * 5
        if h is None:
            ex_, ey = sx - 26, sy + 24
            o.append(f'<polyline points="{sx},{sy} {sx},{sy + 10} {ex_},{ey}" fill="none" stroke="#fff" stroke-width="5"/>'
                     f'<polyline points="{sx},{sy} {sx},{sy + 10} {ex_},{ey}" fill="none" stroke="{col}" stroke-width="2.2"/>')
            o.append(f'<rect x="{ex_ - 7}" y="{ey - 3}" width="12" height="7" rx="2" fill="#333"/>')
            continue
        px, py = V.h(*h)
        if cab == "W1":
            gx = V.h(9, 0)[0] + V.d(1.27) + (k - 1.5) * 4       # gap between V4 and X1
            if h == (0, 2):
                pts = f"{sx},{sy} {sx},{sy + 10} {px},{sy + 10} {px},{py}"
            elif h == (12, 3):
                ry = V.h(0, 2.62)[1]
                pts = f"{sx},{sy} {sx},{sy + 14} {gx},{sy + 14} {gx},{ry} {px},{ry} {px},{py}"
            else:
                pts = f"{sx},{sy} {sx},{sy + 18} {gx},{sy + 18} {gx},{py} {px},{py}"
        else:
            pts = f"{sx},{sy} {sx - 14 - k * 4},{sy} {sx - 14 - k * 4},{py} {px},{py}"
        o.append(f'<polyline points="{pts}" fill="none" stroke="#fff" stroke-width="5" stroke-linejoin="round" opacity="0.9"/>'
                 f'<polyline points="{pts}" fill="none" stroke="{col}" stroke-width="2.2" stroke-linejoin="round"/>')
        o.append(f'<circle cx="{px}" cy="{py}" r="{V.d(0.9):.1f}" fill="{col}" stroke="#fff" stroke-width="1.2"/>')
    # cable jackets and labels
    o.append(f'<rect x="{W1in[0] - 12}" y="{W1in[1] - 26}" width="24" height="26" rx="3" fill="#444"/>')
    txt(o, W1in[0] + 18, W1in[1] - 14, "W1 Grove PORT.B (от DinMeter)", "d", "start")
    txt(o, W1in[0] + 18, W1in[1] - 1, "WH G1 · YE G2 · BK GND · RD изолировать", "c", "start")
    o.append(f'<rect x="{W3in[0]}" y="{W3in[1] - 12}" width="26" height="24" rx="3" fill="#444"/>')
    txt(o, W3in[0] + 4, W3in[1] - 18, "W3 Grove PORT.A", "d", "start")
    txt(o, W3in[0] + 4, W3in[1] + 30, "WH G15 · YE G13", "c", "start")
    txt(o, W3in[0] + 4, W3in[1] + 44, "RD 5V · BK GND", "c", "start")
    # wire exits
    for x, y, t in ((14.0, 1, "в провод от F1 и к DinMeter"), ):
        pass


def draw_bottom(o, V, owner):
    board_base(o, V, "Вид снизу (сторона пайки), зеркально",
                "плата перевёрнута через вертикальную ось: верхний край остаётся сверху, X1 / X2 сверху, левое и правое поменялись")
    # faint outlines of the parts, mirrored, for orientation
    for des, kind, pins, val, ex in COMP:
        hs = [V.h(*h) for _, h, _ in pins]
        xs, ys = [p[0] for p in hs], [p[1] for p in hs]
        pad = V.d(1.6)
        o.append(f'<rect x="{min(xs) - pad:.1f}" y="{min(ys) - pad:.1f}" width="{max(xs) - min(xs) + 2 * pad:.1f}" height="{max(ys) - min(ys) + 2 * pad:.1f}" rx="3" fill="none" stroke="#9aa49a" stroke-dasharray="3 3"/>')
    # bridges
    for net, polys in TRACKS.items():
        col = NETS[net][0]
        for poly in polys:
            pts = " ".join(f"{V.h(*h)[0]:.1f},{V.h(*h)[1]:.1f}" for h in poly)
            o.append(f'<polyline points="{pts}" fill="none" stroke="#c9ccd0" stroke-width="{V.d(1.55):.1f}" stroke-linecap="round" stroke-linejoin="round"/>'
                     f'<polyline points="{pts}" fill="none" stroke="{col}" stroke-width="{V.d(1.0):.1f}" stroke-linecap="round" stroke-linejoin="round"/>')
    # soldered leads and wires
    for des, kind, pins, val, ex in COMP:
        for lab, h, net in pins:
            px, py = V.h(*h)
            o.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{V.d(1.0):.1f}" fill="#c9ccd0" stroke="{NETS[net][0]}" stroke-width="2"/>')
    for cab, col, h, net, t in GROVE:
        if h:
            px, py = V.h(*h)
            o.append(f'<rect x="{px - V.d(1.0):.1f}" y="{py - V.d(1.0):.1f}" width="{V.d(2.0):.1f}" height="{V.d(2.0):.1f}" fill="{col}" stroke="#fff" stroke-width="1"/>')
    # pad labels
    lab = {("X1", "1"): "X1 +12", ("X1", "2"): "X1 GND", ("X2", "1"): "X2 +12", ("X2", "2"): "X2 GND",
           ("X3", "1"): "OG", ("X3", "2"): "VT", ("X4", "1"): "+5", ("X4", "2"): "GND", ("X4", "3"): "сигн"}
    for des in ("X3", "X4"):
        xs = [V.h(*h)[0] for p, h, n in next(c for c in COMP if c[0] == des)[2]]
        txt(o, sum(xs) / len(xs), V.mm(0, BH)[1] + 42, des, "d")
    for des, kind, pins, val, ex in COMP:
        for pl, h, net in pins:
            px, py = V.h(*h)
            if (des, pl) in lab:
                if h[1] < 5:
                    txt(o, px, py - V.d(1.7), lab[(des, pl)], "pl")
                else:
                    txt(o, px, V.mm(0, BH)[1] + 26, lab[(des, pl)], "d")
            elif kind == "srd":
                txt(o, px, py - V.d(1.4), f"{des} {pl}", "pl")
            elif kind == "to92":
                txt(o, px - V.d(1.5), py + 3, f"{des}{pl}", "pl", "end")
    for des in ("V1",):
        k = [h for p, h, n in next(c for c in COMP if c[0] == des)[2] if p == "K"][0]
        px, py = V.h(*k)
        txt(o, px, py + V.d(3.1), f"{des} K", "pl")


def legend(o, x, y):
    seen, i = set(), 0
    for net, (col, t) in NETS.items():
        if t in seen:
            continue
        seen.add(t)
        cx, cy = x + (i % 4) * 225, y + (i // 4) * 18
        o.append(f'<line x1="{cx}" y1="{cy}" x2="{cx + 22}" y2="{cy}" stroke="{col}" stroke-width="5" stroke-linecap="round"/>')
        txt(o, cx + 30, cy + 4, t, "s", "start")
        i += 1
    return y + (i + 3) // 4 * 18


def layout_svg():
    S = 9.0
    W, H = 1520, 1040
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}">', CSS,
         f'<rect width="{W}" height="{H}" fill="#fff"/>']
    txt(o, 30, 34, "-A2 плата реле Wrangler Air: K1 клапан (G1), K2 компрессор (G2), делитель 1:5 на G15, защита G13", "h", "start")
    txt(o, 30, 54, "Вместо M5Stack Unit 2Relay и модуля 0-25 V. Схема платы: relay_board_schematic.png. Все перемычки пайкой снизу, сверху проводов-перемычек нет.", "s", "start")
    top = View(60, 230, S)
    bot = View(60 + BW * S + 170, 230, S, mirror=True)
    draw_top(o, top)
    errs, owner = check()
    draw_bottom(o, bot, owner)
    y = 230 + BH * S + 70
    y = legend(o, 60, y)
    notes = [
        "Сверху: входы X1 (+12 после F1, GND) и X2 (к клеммам DinMeter), W1 Grove PORT.B. Снизу: выходы X3 (OG клапан, VT к ARB) и X4 (датчик). W3 Grove PORT.A входит справа.",
        "KF301 5,08 мм на сетке 2,54: выводы через отверстие. Шина +12 В по верхнему краю (ряд 1), GND по нижнему краю (ряд 18) и столбцом 11 между реле. Шины и OG / VT: лужёный провод 0,6-0,8 мм вдоль ряда, пропаять в каждом отверстии.",
        "SRD: выводы не на шаге 2,54 (катушки и NO / NC ±0,4 мм, COM ~1,4 мм). Отверстия под реле рассверлить до 1,5 мм, под COM до 2 мм. До пайки прозвонить: NC звонится с COM без питания. Если NO окажется слева, вести OG / VT от левого вывода.",
        "Q1 / Q2 BC337 плоской стороной влево (к левому краю платы): сверху вниз C, B, E. Диоды: полоска V5 / V6 к +12 В (к COM), полоска V1 к X3 VT. V4 и C1 по желанию.",
        "Плата сверху на 3M VHB или на 2 винтах M2 в крепёжных отверстиях. Grove: разъём отрезать у платы, жилы зачистить 3 мм, облудить, впаять сверху, у края платы стяжка или капля клея.",
    ]
    for i, t in enumerate(notes):
        txt(o, 60, y + 14 + i * 17, t, "s", "start")
    o.append("</svg>")
    return "".join(o), errs


# ---------------- schematic (IEC 60617 style) ----------------
def schematic_svg():
    W, H = 1240, 950
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}">', CSS,
         f'<rect width="{W}" height="{H}" fill="#fff"/>']
    CC = {"RD": "#d42020", "BK": "#111111", "YE": "#e0a800", "VT": "#7b2cbf", "WH": "#a7adb4", "OG": "#ff7a00"}

    def L(*pts, c="#111", w=2, dash=""):
        d = f' stroke-dasharray="{dash}"' if dash else ""
        o.append(f'<polyline fill="none" stroke="{c}" stroke-width="{w}" stroke-linejoin="miter" points="' + " ".join(f"{x},{y}" for x, y in pts) + f'"{d}/>')

    def dot(x, y):
        o.append(f'<circle cx="{x}" cy="{y}" r="4" fill="#111"/>')

    def term(x, y, lab, side="l"):
        o.append(f'<circle cx="{x}" cy="{y}" r="4" fill="#fff" stroke="#111" stroke-width="1.5"/>')
        txt(o, x + (-8 if side == "l" else 8), y + 4, lab, "n", "end" if side == "l" else "start")

    def gnd(x, y):
        o.append(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y+8}" stroke="#111" stroke-width="2"/>'
                 f'<line x1="{x-10}" y1="{y+8}" x2="{x+10}" y2="{y+8}" stroke="#111" stroke-width="2"/>'
                 f'<line x1="{x-6}" y1="{y+13}" x2="{x+6}" y2="{y+13}" stroke="#111" stroke-width="2"/>'
                 f'<line x1="{x-2}" y1="{y+18}" x2="{x+2}" y2="{y+18}" stroke="#111" stroke-width="2"/>')

    def res_v(x, y0, y1, des, val, right=True, dash=""):
        m = (y0 + y1) / 2
        L((x, y0), (x, m - 18), dash=dash); L((x, m + 18), (x, y1), dash=dash)
        d = f' stroke-dasharray="{dash}"' if dash else ""
        o.append(f'<rect x="{x-7}" y="{m-18}" width="14" height="36" fill="#fff" stroke="#111" stroke-width="1.6"{d}/>')
        a = "start" if right else "end"; dx = 13 if right else -13
        txt(o, x + dx, m - 2, des, "d", a); txt(o, x + dx, m + 13, val, "c", a)

    def res_h(x0, x1, y, des, val):
        m = (x0 + x1) / 2
        L((x0, y), (m - 18, y)); L((m + 18, y), (x1, y))
        o.append(f'<rect x="{m-18}" y="{y-7}" width="36" height="14" fill="#fff" stroke="#111" stroke-width="1.6"/>')
        txt(o, m, y - 13, f"{des} {val}", "d")

    def cap_v(x, y0, y1, des, val, dash="", right=True):
        m = (y0 + y1) / 2
        L((x, y0), (x, m - 4), dash=dash); L((x, m + 4), (x, y1), dash=dash)
        o.append(f'<line x1="{x-11}" y1="{m-4}" x2="{x+11}" y2="{m-4}" stroke="#111" stroke-width="2.2"/><line x1="{x-11}" y1="{m+4}" x2="{x+11}" y2="{m+4}" stroke="#111" stroke-width="2.2"/>')
        a = "start" if right else "end"; dx = 16 if right else -16
        txt(o, x + dx, m - 2, des, "d", a); txt(o, x + dx, m + 13, val, "c", a)

    def dio_up(x, y, des, val, tvs=False, right=True):   # cathode (bar) on top
        o.append(f'<polygon points="{x-9},{y+8} {x+9},{y+8} {x},{y-7}" fill="#fff" stroke="#111" stroke-width="1.6"/>'
                 f'<line x1="{x-10}" y1="{y-8}" x2="{x+10}" y2="{y-8}" stroke="#111" stroke-width="2.4"/>')
        if tvs:
            o.append(f'<line x1="{x-10}" y1="{y-8}" x2="{x-10}" y2="{y-3}" stroke="#111" stroke-width="2"/><line x1="{x+10}" y1="{y-8}" x2="{x+10}" y2="{y-13}" stroke="#111" stroke-width="2"/>')
        a = "start" if right else "end"; dx = 16 if right else -16
        txt(o, x + dx, y - 2, des, "d", a); txt(o, x + dx, y + 13, val, "c", a)

    def dio_right(x, y, des, val):                        # current to the right, bar on the right
        o.append(f'<polygon points="{x-8},{y-9} {x-8},{y+9} {x+7},{y}" fill="#fff" stroke="#111" stroke-width="1.6"/>'
                 f'<line x1="{x+8}" y1="{y-10}" x2="{x+8}" y2="{y+10}" stroke="#111" stroke-width="2.4"/>')
        txt(o, x, y - 15, f"{des} {val}", "d")

    def npn(x, y, des):                                   # base at (x-22, y), collector up (x, y-28), emitter down (x, y+28)
        o.append(f'<circle cx="{x-6}" cy="{y}" r="20" fill="#fff" stroke="#111" stroke-width="1.5"/>')
        o.append(f'<line x1="{x-14}" y1="{y-12}" x2="{x-14}" y2="{y+12}" stroke="#111" stroke-width="3"/>')
        L((x - 26, y), (x - 14, y))
        L((x - 14, y - 5), (x, y - 16), (x, y - 28))
        L((x - 14, y + 5), (x, y + 16), (x, y + 28))
        o.append(f'<polygon points="{x},{y+16} {x-9},{y+14} {x-4},{y+8}" fill="#111"/>')
        txt(o, x + 20, y - 2, des, "d", "start"); txt(o, x + 20, y + 13, "BC337", "c", "start")

    def coil(x, y0, y1, des, sub):
        m = (y0 + y1) / 2
        L((x, y0), (x, m - 16)); L((x, m + 16), (x, y1))
        o.append(f'<rect x="{x-14}" y="{m-16}" width="28" height="32" fill="#fff" stroke="#111" stroke-width="1.8"/>')
        txt(o, x - 22, m - 2, des, "d", "end"); txt(o, x - 22, m + 13, sub, "c", "end")

    def contact(x, ytop, ybot, des, sub):                 # make contact: COM above, NO below, open
        L((x, ytop), (x, ytop + 40))
        L((x, ytop + 40), (x - 16, ytop + 74))
        L((x, ytop + 70), (x, ybot)); L((x - 10, ytop + 70), (x, ytop + 70))
        txt(o, x + 10, ytop + 34, "COM", "c", "start"); txt(o, x + 10, ytop + 84, "NO", "c", "start")
        txt(o, x - 22, ytop + 52, des, "d", "end"); txt(o, x - 22, ytop + 67, sub, "c", "end")

    # frame of the board
    o.append('<rect x="190" y="60" width="830" height="780" fill="none" stroke="#111" stroke-width="1.2" stroke-dasharray="10 4 2 4"/>')
    txt(o, 196, 52, "-A2  плата реле 70 × 50 (electrical/relay_board)", "d", "start")
    RAIL = 110
    # X1 input + TVS, X2 to DinMeter
    o.append('<rect x="176" y="90" width="28" height="80" fill="#fff" stroke="#111" stroke-width="1.5"/>')
    txt(o, 190, 84, "X1", "d")
    term(190, 110, ""); term(190, 150, "")
    txt(o, 170, 114, "1 +12 В после -F1", "n", "end"); txt(o, 170, 154, "2 GND", "n", "end")
    L((194, 110), (980, 110), c=CC["RD"], w=2.5)
    txt(o, 600, 102, "шина +12 В (верхний край платы)", "c")
    L((194, 150), (215, 150), (215, 160)); gnd(215, 160)
    L((290, 110), (290, 175)); dot(290, 110)
    dio_up(290, 190, "V4", "1.5KE27A", tvs=True)
    L((290, 198), (290, 230)); gnd(290, 230)
    txt(o, 304, 222, "по желанию", "c", "start")
    # X2 to DinMeter
    o.append('<rect x="176" y="270" width="28" height="70" fill="#fff" stroke="#111" stroke-width="1.5"/>')
    txt(o, 190, 264, "X2", "d")
    term(190, 290, ""); term(190, 320, "")
    txt(o, 170, 294, "1 +12 В → DinMeter +12 V", "n", "end"); txt(o, 170, 324, "2 GND → DinMeter GND", "n", "end")
    L((194, 290), (245, 290), (245, 110)); dot(245, 110)
    L((194, 320), (215, 320), (215, 330)); gnd(215, 330)

    # W1 Grove PORT.B pads
    o.append('<rect x="176" y="400" width="28" height="160" fill="#fff" stroke="#111" stroke-width="1.5"/>')
    txt(o, 190, 394, "W1", "d")
    for y, t in ((420, "WH G1"), (495, "YE G2"), (520, "RD 5V"), (545, "BK GND")):
        term(190, y, "")
        txt(o, 170, y + 4, t, "n", "end")
    txt(o, 170, 578, "Grove PORT.B, впаян", "c", "end")
    txt(o, 212, 524, "не подкл.", "c", "start")
    L((194, 545), (215, 545), (215, 552)); gnd(215, 552)

    # channel 1: K1 valve, Q1 on G1
    Q1X, Q1Y = 420, 420
    res_h(194, 320, 420, "R2", "1k")
    L((320, 420), (Q1X - 26, Q1Y)); dot(340, 420)
    res_v(340, 420, 466, "R3", "10k", right=False); gnd(340, 466)
    npn(Q1X, Q1Y, "Q1")
    L((Q1X, Q1Y + 28), (Q1X, 460)); gnd(Q1X, 460)
    coil(Q1X, RAIL, Q1Y - 28, "K1", "катушка")
    dot(Q1X, RAIL)
    L((Q1X, 180), (470, 180), (470, 222)); L((470, 248), (470, 340), (Q1X, 340)); dot(Q1X, 180); dot(Q1X, 340)
    dio_up(470, 235, "V5", "1N4007")
    # channel 2: K2 compressor, Q2 on G2
    Q2X, Q2Y = 640, 495
    L((194, 495), (500, 495)); res_h(500, 580, 495, "R4", "1k")
    L((580, 495), (Q2X - 26, Q2Y)); dot(596, 495)
    res_v(596, 495, 560, "R5", "10k", right=False); gnd(596, 560)
    npn(Q2X, Q2Y, "Q2")
    L((Q2X, Q2Y + 28), (Q2X, 560)); gnd(Q2X, 560)
    coil(Q2X, RAIL, Q2Y - 28, "K2", "катушка")
    dot(Q2X, RAIL)
    L((Q2X, 180), (690, 180), (690, 222)); L((690, 248), (690, 400), (Q2X, 400)); dot(Q2X, 180); dot(Q2X, 400)
    dio_up(690, 235, "V6", "1N4007")
    # contacts, detached representation (IEC 61082): K1 contact feeds OG, K2 contact feeds VT through V1
    K1C, K2C = 900, 800
    contact(K1C, RAIL, 300, "K1", "клапан"); dot(K1C, RAIL)
    contact(K2C, RAIL, 250, "K2", "компрессор"); dot(K2C, RAIL)
    L((K1C, 300), (K1C, 330), (1030, 330), c=CC["OG"], w=2.5)
    L((K2C, 250), (K2C, 370), (900, 370), c=CC["VT"], w=2.5); L((940, 370), (1030, 370), c=CC["VT"], w=2.5)
    L((900, 370), (912, 370), c=CC["VT"], w=2.5); L((928, 370), (940, 370), c=CC["VT"], w=2.5)
    dio_right(920, 370, "V1", "1N4007")
    txt(o, 920, 394, "полоска к X3", "c")
    o.append('<rect x="1020" y="310" width="28" height="80" fill="#fff" stroke="#111" stroke-width="1.5"/>')
    txt(o, 1034, 304, "X3", "d")
    term(1034, 330, "", "r"); term(1034, 370, "", "r")
    txt(o, 1056, 334, "1 OG → -X8:2 клапан -Y1", "n", "start"); txt(o, 1056, 374, "2 VT → -X8:1 → -X3 ARB", "n", "start")

    # W3 Grove PORT.A pads, sensor and divider
    o.append('<rect x="176" y="620" width="28" height="180" fill="#fff" stroke="#111" stroke-width="1.5"/>')
    txt(o, 190, 614, "W3", "d")
    for y, t in ((640, "WH G15"), (720, "RD 5V"), (750, "YE G13"), (780, "BK GND")):
        term(190, y, ""); txt(o, 170, y + 4, t, "n", "end")
    txt(o, 170, 820, "Grove PORT.A, впаян", "c", "end")
    L((194, 780), (215, 780), (215, 786)); gnd(215, 786)
    # G15 divider: +12 -> R6 -> node -> R7 -> GND, C2
    L((194, 640), (300, 640), c=CC["WH"], w=2.5); dot(300, 640)
    o.append('<line x1="300" y1="590" x2="300" y2="600" stroke="#111" stroke-width="2"/>'
             '<polygon points="292,590 308,590 300,580" fill="#d42020"/>')
    txt(o, 312, 590, "+12 В (шина)", "c", "start")
    res_v(300, 600, 640, "R6", "30k")
    L((300, 640), (360, 640)); res_v(360, 640, 690, "R7", "7,5k"); gnd(360, 690)
    L((360, 640), (440, 640), (440, 650)); dot(360, 640)
    cap_v(440, 650, 690, "C2", "100 нФ"); gnd(440, 690)
    txt(o, 212, 656, "делитель 1:5", "c", "start")
    # +5 V straight to X4
    L((194, 720), (1030, 720), c=CC["RD"], w=2)
    # G13 <- R1 <- sensor signal
    L((194, 750), (560, 750), c=CC["YE"], w=2); dot(520, 750)
    res_h(560, 680, 750, "R1", "10k"); L((680, 750), (1030, 750), c=CC["YE"], w=2)
    cap_v(520, 750, 800, "C1", "100 нФ", dash="5 4", right=False); gnd(520, 800)
    txt(o, 534, 815, "по желанию", "c", "start")
    # X4 sensor terminal
    o.append('<rect x="1020" y="700" width="28" height="100" fill="#fff" stroke="#111" stroke-width="1.5"/>')
    txt(o, 1034, 694, "X4", "d")
    for y, t in ((720, "1 +5 В"), (750, "3 сигнал"), (780, "2 GND")):
        term(1034, y, "", "r"); txt(o, 1056, y + 4, t, "n", "start")
    L((1030, 780), (1000, 780), (1000, 790)); gnd(1000, 790)
    txt(o, 1056, 820, "к -W2 Grove 2 м, -X6, -B1", "c", "start")

    notes = [
        "K1 = клапан спуска (G1, WH PORT.B), K2 = компрессор ARB (G2, YE PORT.B). В прошивке K4 / VALVE = K1 платы, K1 прошивки = K2 платы. На прежней схеме K1.1 = K1, K1.2 = K2.",
        "G = 3,3 V: ток базы (3,3 - 0,7) / 1k ≈ 2,6 мА, катушка 12 V / 400 Ом ≈ 30 мА, BC337 в насыщении. R3 / R5 10k держат реле выключенными при старте DinMeter.",
        "Делитель 30k / 7,5k = 1:5, как у модуля 0-25 V: 14,4 V → 2,88 V на G15. Прошивка без изменений (те же выводы, VBAT_DIV 5,0).",
        "V1 в VT: AUX2 через -V2 и реле через V1 сходятся на -X3 у фиолетового провода ARB, друг в друга не питают. V4 и C1 по желанию.",
    ]
    for i, t in enumerate(notes):
        txt(o, 30, 870 + i * 16, t, "c", "start")
    o.append('<rect x="850" y="20" width="370" height="30" fill="#fff" stroke="#111" stroke-width="1.5"/>')
    txt(o, 860, 40, "Wrangler Air · -A2 плата реле · IEC 60617 · ред. 04.12.2026", "d", "start")
    o.append("</svg>")
    return "".join(o)


def render(svg, png, w, h):
    from playwright.sync_api import sync_playwright
    html = f'<!doctype html><meta charset="utf-8"><body style="margin:0;background:#fff">{svg}</body>'
    with sync_playwright() as p:
        b = p.chromium.launch()
        pg = b.new_page(viewport={"width": w, "height": h}, device_scale_factor=2)
        pg.set_content(html)
        pg.wait_for_timeout(200)
        pg.screenshot(path=png, clip={"x": 0, "y": 0, "width": w, "height": h})
        b.close()


if __name__ == "__main__":
    svg, errs = layout_svg()
    if errs:
        print("\n".join(errs)); sys.exit(1)
    print("connectivity ok:", sum(len(p) for p in TRACKS.values()), "bridge runs,", len(COMP), "parts")
    render(svg, os.path.join(HERE, "relay_board_layout.png"), 1520, 1040)
    render(schematic_svg(), os.path.join(HERE, "relay_board_schematic.png"), 1240, 950)

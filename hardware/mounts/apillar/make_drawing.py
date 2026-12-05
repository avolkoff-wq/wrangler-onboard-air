"""Dimensioned drawing sheet: front view (normal to the screen) and side section with the DinMeter drawn in.
Run after make_wedge.py: python3 make_drawing.py -> apillar_drawing.png"""
import trimesh, numpy as np, matplotlib
matplotlib.use('Agg'); import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyBboxPatch, Polygon, Circle
import re
src = open('make_wedge.py').read()
TILT = float(re.search(r'^TILT = ([\d.]+)', src, re.M).group(1))
PL, PW = [float(x) for x in re.search(r'^PLATE_L, PLATE_W = ([\d.]+), ([\d.]+)', src, re.M).groups()]
t = trimesh.load('apillar_wedge.stl'); cap = trimesh.load('A_pillar_cap-without_ball.stl')
cy = cap.bounds[:, 1].mean()
def top(x):
    l, _, _ = cap.ray.intersects_location([[x, cy, 60]], [[0, 0, -1]]); return l[:, 2].max()
POD_X = 50.0; x0 = POD_X - PL / 2; x1 = POD_X + PL / 2
fs = np.arctan2(top(x1 - 2) - top(x0 + 2), x1 - x0); a = fs + np.radians(TILT)
u = np.array([np.cos(a), 0, np.sin(a)]); n = np.array([-np.sin(a), 0, np.cos(a)]); w = np.array([0, 1, 0])
FACE = (t.vertices @ n).max()
BL = '#1f5fbf'; RD = '#c62828'
def dim(ax, p, q, txt, off, horiz=True, fs_=10):
    p, q = np.array(p, float), np.array(q, float); d = q - p; L = np.hypot(*d); e = d / L; nn = np.array([-e[1], e[0]])
    P, Q = p + nn * off, q + nn * off
    for s, S in ((p, P), (q, Q)): ax.plot([s[0], S[0] + nn[0] * np.sign(off) * 1.5], [s[1], S[1] + nn[1] * np.sign(off) * 1.5], color='#555', lw=.6)
    ax.annotate('', P, Q, arrowprops=dict(arrowstyle='<->', lw=.8, color='#333', shrinkA=0, shrinkB=0))
    m = (P + Q) / 2 + nn * 2.2 * np.sign(off); ang = np.degrees(np.arctan2(e[1], e[0]))
    if ang > 90 or ang < -90: ang += 180
    ax.text(*m, txt, ha='center', va='center', rotation=ang, fontsize=fs_, bbox=dict(fc='w', ec='none', pad=.5))
fig = plt.figure(figsize=(16.5, 11.7))  # A3 landscape
# ---------- FRONT ----------
A = fig.add_axes([0.03, 0.40, 0.45, 0.52])
s3 = t.section(plane_origin=n * (FACE - 3.0), plane_normal=n)
loops = [np.c_[e @ u, e @ w] for e in s3.discrete]
outer = max(loops, key=lambda q: np.ptp(q[:, 0]) * np.ptp(q[:, 1]))
hole = [q for q in loops if 44 < np.ptp(q[:, 0]) < 47][0]
cx, cw = (hole[:, 0].min() + hole[:, 0].max()) / 2, (hole[:, 1].min() + hole[:, 1].max()) / 2
for q in loops: A.plot(q[:, 0] - cx, q[:, 1] - cw, 'k', lw=1.3)
A.add_patch(FancyBboxPatch((-26.5, -15), 53, 30, boxstyle='round,pad=0,rounding_size=3', fc='#3a3f45', ec=BL, lw=1.8, alpha=.92, zorder=3))
A.add_patch(Rectangle((-23, -7), 25, 14, fc='#2a7de1', ec='w', lw=1, zorder=4)); A.text(-10.5, 0, 'экран 1.14"', color='w', ha='center', va='center', fontsize=9, zorder=5)
A.add_patch(Circle((13.5, 0), 8.5, fc='#c9ccd1', ec='w', lw=1.2, zorder=4)); A.text(13.5, 0, 'ручка', ha='center', va='center', fontsize=9, zorder=5)
A.plot(hole[:, 0] - cx, hole[:, 1] - cw, 'k--', lw=1.1, zorder=6)
hx = hole[:, 0] - cx; hy = hole[:, 1] - cw
dim(A, (hx.min(), hy.min()), (hx.max(), hy.min()), f'окно {np.ptp(hx):.1f}', -6)
dim(A, (hx.max(), hy.min()), (hx.max(), hy.max()), f'{np.ptp(hy):.1f}', -5)
dim(A, (-PL / 2, PW / 2), (PL / 2, PW / 2), f'площадка {PL:.0f}', 4)
dim(A, (-PL / 2, -PW / 2), (-PL / 2, PW / 2), f'{PW:.0f}', 4)
dim(A, (-26.5, -15), (26.5, -15), 'рамка DinMeter 53', -12)
A.text(0, -31.5, 'пунктир: окно в детали под корпус 45 × 22.5 (1/32 DIN)', ha='center', fontsize=9.5)
A.set_aspect('equal'); A.set_xlim(-40, 40); A.set_ylim(-34, 30); A.axis('off')
A.set_title('Вид А: спереди, перпендикулярно экрану', fontsize=13, loc='left')
A.annotate('вверх по стойке', (36, 22), (22, 22), arrowprops=dict(arrowstyle='->', color='#555'), fontsize=9, va='center', color='#555')
# ---------- SIDE ----------
B = fig.add_axes([0.50, 0.30, 0.48, 0.64])
for m, c, f in ((cap, RD, True), (t, 'k', False)):
    for e in m.section(plane_origin=[0, cy, 0], plane_normal=[0, 1, 0]).discrete:
        if f: B.fill(e[:, 0], e[:, 2], color=c, alpha=.12, lw=0)
        B.plot(e[:, 0], e[:, 2], color=c, lw=1.2)
c3 = n * (FACE - 3.0) + u * cx + w * cw; c3[1] = cy
def P(du, dn): p = c3 + u * du + n * dn; return [p[0], p[2]]
B.add_patch(Polygon([P(-26.5, 3), P(26.5, 3), P(26.5, 7), P(-26.5, 7)], fc=BL, alpha=.45, ec=BL))
B.add_patch(Polygon([P(5, 7), P(22, 7), P(22, 14), P(5, 14)], fc='#c9ccd1', ec='#666'))
B.add_patch(Polygon([P(-22.5, 3), P(22.5, 3), P(22.5, -25), P(-22.5, -25)], fc=BL, alpha=.13, ec=BL, ls='--'))
B.text(*P(-12, 10), 'DinMeter', color=BL, ha='center', fontsize=11, rotation=np.degrees(a))
# angle
fx = lambda x: top(x0 + 2) + (x - x0) * np.tan(fs)
B.plot([x0 - 12, x1 + 6], [fx(x0 - 12), fx(x1 + 6)], '--', color=RD, lw=.9)
o = np.array(P(-30, 3)); B.plot([o[0], o[0] + 75 * np.cos(a)], [o[1], o[1] + 75 * np.sin(a)], '--', color=BL, lw=.9)
oc = [o[0], fx(o[0])]; R = 45; th = np.linspace(fs, a, 40)
B.plot(oc[0] + R * np.cos(th), oc[1] + R * np.sin(th), color=BL, lw=1)
B.text(oc[0] + (R + 6) * np.cos((fs + a) / 2), oc[1] + (R + 6) * np.sin((fs + a) / 2), f'{TILT:.0f}°', color=BL, fontsize=16, fontweight='bold', ha='center', va='center')
hi = (t.vertices[:, 2]).max(); capz = cap.bounds[1, 2]
B.annotate('', (86, capz), (86, hi), arrowprops=dict(arrowstyle='<->', lw=.8)); B.text(88, (capz + hi) / 2, f'{hi - capz:.1f}', va='center', fontsize=10)
lp = min((P(-22.5, -25), P(22.5, -25)), key=lambda p: p[1]); lo = lp[1]; ztop = top(float(np.clip(lp[0], 3, 79)))
B.plot([lp[0], -6], [lo, lo], color='#555', lw=.6); B.plot([lp[0], -6], [ztop, ztop], color='#555', lw=.6)
B.annotate('', (-6, lo), (-6, ztop), arrowprops=dict(arrowstyle='<->', lw=.8)); B.text(-8, (lo + ztop) / 2, f'{ztop - lo:.0f}\nвглубь\nстойки', va='center', ha='right', fontsize=9.5)
B.text(x1 + 7, fx(x1 + 6) - 3, 'лицо крышки ручки', color=RD, fontsize=9.5)
B.set_aspect('equal'); B.set_xlim(-25, 105); B.set_ylim(lo - 8, hi + 14); B.axis('off')
B.set_title('Разрез Б: по центру окна, вдоль крышки', fontsize=13, loc='left')
# ---------- notes + title block ----------
N = fig.add_axes([0.03, 0.04, 0.60, 0.30]); N.axis('off')
notes = [f'1. Экран DinMeter под {TILT:.0f}° к лицу крышки ручки (к основанию крышки {np.degrees(a):.1f}°).',
         f'2. Площадка {PL:.0f} × {PW:.0f}, кромка R1.5: плоская часть {PL - 3:.0f} × {PW - 3:.0f}, рамка 53 × 30 лежит целиком.',
         '3. Окно 45.6 × 23.1 = 1/32 DIN 45 × 22.5 + 0.3 мм на сторону, сквозное на всю глубину корпуса; панель 2 мм под штатную клипсу.',
         f'4. Корпус уходит за крышку на ~{ztop - lo:.0f} мм: перед печатью проверить место в стойке.',
         '5. Печать: ASA (вторым PETG), лицом вверх, поддержки в кармане. PLA под стеклом не годится.',
         '6. Рамка и корпус по данным M5Stack; экран и ручка нарисованы примерно, по фото.']
for i, s_ in enumerate(notes): N.text(0, 1 - i * 0.16, s_, fontsize=11.5, va='top')
T = fig.add_axes([0.66, 0.04, 0.32, 0.20]); T.axis('off')
T.add_patch(Rectangle((0, 0), 1, 1, fill=False, lw=1.5, transform=T.transAxes))
for y in (.66, .33): T.plot([0, 1], [y, y], 'k', lw=.8)
T.plot([.62, .62], [0, .33], 'k', lw=.8)
T.text(.03, .83, 'Wrangler Air · клин под DinMeter на крышку ручки JL', fontsize=12.5, fontweight='bold', va='center')
T.text(.03, .5, 'apillar_wedge.stl · основа: thingiverse 4238093 (CC BY-NC-SA)', fontsize=10, va='center')
T.text(.03, .16, 'мм · масштаб 1:1 на A3', fontsize=10.5, va='center'); T.text(.65, .16, 'ред. 05.12.2026', fontsize=10.5, va='center')
fig.savefig('apillar_drawing.png', dpi=110); fig.savefig('apillar_drawing.pdf')

import json, numpy as np, trimesh, manifold3d as mf
from PIL import Image, ImageDraw, ImageFont
P = json.load(open('params.json'))
def T(m, name=None):
    o = m.to_mesh(); return trimesh.Trimesh(o.vert_properties[:, :3], o.tri_verts)
def rbox(l, w, r, z0, z1):
    cs = mf.CrossSection.square([l - 2 * r, w - 2 * r], True).offset(r, mf.JoinType.Round, 2.0, 32)
    return cs.extrude(z1 - z0).translate([0, 0, z0])
zb = P['LIP'][0]
bez = rbox(53, 30, 3, zb, zb + 2.5); body = rbox(45.6, 22.2, 1, zb + 2.5, zb + 2.5 + 20.4)
knob = mf.Manifold.cylinder(8.6, 6, 5.6, 48).rotate([180, 0, 0]).translate([-(53 / 2 - 12.25), 0, zb])
scr = mf.Manifold.cube([25.5, 15.0, 0.05], True).translate([9.5, 0, zb - 0.02])
zr = zb + 2.5 + 20.4   # rear rim of the DinMeter body
bat = rbox(25, 20, 1.5, zr - 1.6, zr + 4.4).translate([-(45.6 / 2 - 12.5 - 0.5), 0, 0])   # 602025 cell at the knob end, 1.6 mm sunk
termn = mf.Manifold.cube([9, 16, 3.0], True).translate([45.6 / 2 - 5.5, 0, zr + 1.5])       # DC terminal and Grove sockets, about 3 mm proud
usbp = mf.Manifold.cube([14, 8.4, 2.6], True).translate([P['usb_s'] * (P['OL'] / 2 + 3), 0, P['usb_z']])
parts = lambda case_file: [(trimesh.load(case_file), (0.30, 0.31, 0.33)), (T(bez), (0.30, 0.30, 0.32)), (T(body), (0.25, 0.25, 0.27)),
                           (T(knob), (0.95, 0.45, 0.05)), (T(scr), (0.05, 0.35, 0.75)), (T(bat), (0.75, 0.75, 0.78)), (T(termn), (0.2, 0.6, 0.3))]
def render(items, eye, target, up=(0, 1, 0), W=900, H=640, fov=28, bg=(0.93, 0.94, 0.95), light=(-0.35, 0.75, -0.55)):
    V = []; F = []; C = []; n = 0
    for m, c in items:
        V.append(m.vertices); F.append(m.faces + n); C += [c] * len(m.faces); n += len(m.vertices)
    mesh = trimesh.Trimesh(np.vstack(V), np.vstack(F), process=False); C = np.array(C)
    eye = np.array(eye, float); f = np.array(target, float) - eye; f /= np.linalg.norm(f)
    r = np.cross(f, up); r /= np.linalg.norm(r); u = np.cross(r, f)
    t = np.tan(np.radians(fov) / 2); xs = np.linspace(-t * W / H, t * W / H, W); ys = np.linspace(t, -t, H)
    X, Y = np.meshgrid(xs, ys); D = (f + X[..., None] * r + Y[..., None] * u).reshape(-1, 3); D /= np.linalg.norm(D, axis=1)[:, None]
    O = np.tile(eye, (len(D), 1))
    loc, ir, it = mesh.ray.intersects_location(O, D, multiple_hits=False)
    img = np.tile(np.array(bg), (W * H, 1))
    N = mesh.face_normals[it]; N[(N * D[ir]).sum(1) > 0] *= -1
    L = np.array(light); L /= np.linalg.norm(L); L2 = -D[ir]
    sh = 0.32 + 0.5 * np.clip(N @ L, 0, 1) + 0.22 * np.clip((N * L2).sum(1), 0, 1)
    img[ir] = np.clip(C[it] * sh[:, None] * 1.5, 0, 1)
    return Image.fromarray((img.reshape(H, W, 3) * 255).astype(np.uint8))
def shot(items, eye, target, **k):                                     # supersampled
    k = dict(up=(0, 1, 0), fov=20) | k
    return render(items, eye, target, W=1800, H=1280, bg=(0.90, 0.905, 0.915), **k).resize((900, 640), Image.LANCZOS)
C1, C2 = (0.30, 0.31, 0.34), (0.30, 0.31, 0.34)
two = [(trimesh.load('remote_case_top.stl'), C1), (trimesh.load('remote_case_bottom.stl'), C2)]
dev = parts('remote_case_bottom.stl')[1:]
heads = [(T(mf.Manifold.cylinder(2.0, 1.9, 1.9, 32) .rotate([90, 0, 0]).translate([sx * P['SCR_X'], -P['SEAT_Y'], P['scr_z']]) - mf.Manifold.cylinder(3, 0.9, 0.9, 6).rotate([90, 0, 0]).translate([sx * P['SCR_X'], -P['SEAT_Y'] - 1, P['scr_z']])), (0.75, 0.75, 0.78)) for sx in (-1, 1)]
full = two + dev + heads
a = shot(full, (70, 62, -170), (0, 0, 13))
b = shot(full + [(T(usbp), (0.85, 0.85, 0.87))], (-165, 45, -70), (-2, 0, 15))
c = shot(two[1:] + dev, (0, 190, 17), (0, 0, 13), up=(0, 0, -1))
d = shot(full, (-95, 70, 165), (0, 0, 15))
e = shot(full, (85, -165, 60), (0, -4, 14), fov=26, light=(0.3, -0.75, 0.35))
ins = [(T((mf.Manifold.cylinder(P['INS'][1], 1.8, 1.8, 40) - mf.Manifold.cylinder(9, 0.9, 0.9, 32, True)).rotate([-90, 0, 0]).translate([sx * P['SCR_X'], P['INS'][2], P['scr_z']])), (0.85, 0.62, 0.15)) for sx in (-1, 1)]
g = shot([two[0]] + ins, (0, -190, 17.5), (0, 0, 16), up=(0, 0, -1), light=(-0.3, -0.75, -0.5))
F = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 22)
sheet = Image.new('RGB', (1800, 1920), 'white')
for im, (x, y), cap in ((a, (0, 0), 'FRONT'), (b, (900, 0), 'KNOB END: USB-C WINDOW'), (c, (0, 640), 'INSIDE: BATTERY AND CONNECTORS'), (d, (900, 640), 'BACK: MAGNETS HIDDEN INSIDE'), (e, (0, 1280), 'BOTTOM: M2 SCREWS IN THE CORNER FACETS'), (g, (900, 1280), 'TOP HALF FROM THE JOINT: M2 HEAT-SET INSERTS')):
    sheet.paste(im, (x, y)); ImageDraw.Draw(sheet).text((x + 18, y + 14), cap, fill=(20, 20, 20), font=F)
sheet.save('remote_case_views.png'); print('ok')

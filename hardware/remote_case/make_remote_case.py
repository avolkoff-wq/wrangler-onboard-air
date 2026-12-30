"""Handheld case for the battery DinMeter remote (Wrangler Air). Two halves split at the mid plane (y = 0), 2 x M3 x 25.
Usage: python3 make_remote_case.py [mirror] [sidetop]   (mirror = USB-C slot at the other end; sidetop = side magnets in the top side)
Magnets, all 10 x 2 mm discs: two in the back wall (put in from inside before closing, 0.8 mm skin outside), two in a long side wall
(pockets open to the outside, glue them in flush).
The front lip overlaps the DinMeter bezel by 1 mm and holds it; the battery sits behind the body. Units mm.
Axes: x = long side, y = up, z = depth from the front face backwards (right-handed, so seen from the front +x is on the LEFT: the knob end is -x).
DinMeter sizes are from the M5Stack drawing K134-din_meter_asm_v1.pdf: bezel 53 x 30 x 2.5, body 45.6 x 22.2 x 20.4 behind it,
knob dia 12, 8.6 proud, USB-C on the short side at the knob end (read from the first-angle views; CHECK on the unit, MIRROR_USB flips it).
ASSUMED: battery up to 30 x 20 x 5 mm (the 250 mAh cell of the kit was not measured), USB-C centre 8.3 mm behind the bezel (scaled from the drawing)."""
import sys, json, numpy as np, manifold3d as mf, trimesh
MIRROR_USB = 'mirror' in sys.argv
BEZ_L, BEZ_W, BEZ_T, BEZ_R = 53.0, 30.0, 2.5, 3.0
BODY_L, BODY_W, BODY_D = 45.6, 22.2, 20.4
PLAY = 0.2                      # clearance per side
LIP_T, LIP_OVER = 1.2, 1.0      # front lip thickness, overlap on the bezel edge
REAR_GAP = 2.0                  # room behind the body for the sockets and the battery plug
BAT_L, BAT_W, BAT_T = 36.0, 22.6, 5.5   # battery bay (cell up to 30 x 20 x 5 + wires)
BACK = 3.0                      # back wall, holds two magnets
WALL = 2.2                      # wall around the bezel
R_OUT, R_EDGE = 5.0, 1.5
MAG_D, MAG_T, MAG_X = 10.3, 2.2, 11.0   # 2 magnets 10 x 2 in the back wall, from inside
SIDE_MAG_T = 2.3                # 2 more magnets 10 x 2 in a long side wall, pockets open to the outside, glued in flush
SIDE_MAG_TOP = 'sidetop' in sys.argv   # default: the bottom long side (the screw-head side); 'sidetop' puts them in the top side
USB_Z_BEHIND, USB_Y, USB_Zs = 8.3, 13.0, 7.5   # slot for the plug overmould: along y, along z
SCR_X, PILOT, CLEAR, CB_D, CB_H = 23.4, 2.6, 3.4, 6.2, 3.4   # M3 x 25 self-tapping into the top half

pl, pw = BEZ_L + 2 * PLAY, BEZ_W + 2 * PLAY
OL, OW = pl + 2 * WALL, pw + 2 * WALL
z_bez0 = LIP_T; z_bez1 = LIP_T + BEZ_T + 0.1
z_body1 = z_bez1 + BODY_D + REAR_GAP
z_bat1 = z_body1 + BAT_T
DEPTH = z_bat1 + BACK
def rbox(l, w, r, z0, z1, seg=48):
    r = min(r, l / 2 - 0.01, w / 2 - 0.01)
    cs = mf.CrossSection.square([l - 2 * r, w - 2 * r], True).offset(r, mf.JoinType.Round, 2.0, seg)
    return cs.extrude(z1 - z0).translate([0, 0, z0])
def shell():
    pts = []
    for sx in (-1, 1):
        for sy in (-1, 1):
            for z in (R_EDGE, DEPTH - R_EDGE):
                cx, cy = sx * (OL / 2 - R_OUT), sy * (OW / 2 - R_OUT)
                for a in np.linspace(0, 2 * np.pi, 24, endpoint=False):
                    pts.append(mf.Manifold.sphere(R_EDGE, 16).translate([cx + (R_OUT - R_EDGE) * np.cos(a), cy + (R_OUT - R_EDGE) * np.sin(a), z]))
    return mf.Manifold.batch_hull(pts)
case = shell()
case -= rbox(pl - 2 * LIP_OVER, pw - 2 * LIP_OVER, BEZ_R - LIP_OVER + PLAY, -1, z_bez0 + 0.01)          # window in the lip
case -= rbox(pl, pw, BEZ_R + PLAY, z_bez0, z_bez1)                                                       # bezel groove
case -= rbox(BODY_L + 2 * PLAY, BODY_W + 2 * PLAY, 1.0, z_bez1 - 0.01, z_body1)                          # body
case -= rbox(BAT_L, BAT_W, 1.5, z_body1 - 0.01, z_bat1)                                                  # battery bay
for sx in (-1, 1):                                                                                      # magnets
    case -= mf.Manifold.cylinder(MAG_T + 0.01, MAG_D / 2, MAG_D / 2, 64).translate([sx * MAG_X, 0, z_bat1 - 0.01])
side_s = 1 if SIDE_MAG_TOP else -1; side_z = DEPTH / 2
for sx in (-1, 1):                                                                                      # side magnets, axis along y
    c = mf.Manifold.cylinder(SIDE_MAG_T + 0.01, MAG_D / 2, MAG_D / 2, 64).rotate([-90, 0, 0])              # along +y from y = 0
    case -= c.translate([sx * MAG_X, OW / 2 - SIDE_MAG_T, side_z]) if SIDE_MAG_TOP else c.translate([sx * MAG_X, -OW / 2 - 0.01, side_z])
usb_z = LIP_T + BEZ_T + USB_Z_BEHIND; usb_s = 1 if MIRROR_USB else -1   # -x = the knob end
case -= mf.Manifold.cube([20, USB_Y, USB_Zs], True).translate([usb_s * (OL / 2 - 5), 0, usb_z])           # USB-C plug
scr_z = z_body1 + BAT_T / 2 + 0.6
for sx in (-1, 1):                                                                                      # screws, along y, head at the bottom
    cyl = lambda d, h, y0: mf.Manifold.cylinder(h, d / 2, d / 2, 48).rotate([-90, 0, 0]).translate([sx * SCR_X, y0, scr_z])
    case -= cyl(CLEAR, OW / 2 + 0.02, -OW / 2 - 0.01)          # clearance in the bottom half
    case -= cyl(CB_D, CB_H, -OW / 2 - 0.01)                    # head recess
    case -= cyl(PILOT, 13.0, -0.01)                            # pilot in the top half
half = mf.Manifold.cube([200, 100, 200], True)
top = case ^ half.translate([0, 50, 0]); bot = case ^ half.translate([0, -50, 0])
def save(m, name):
    o = m.to_mesh(); t = trimesh.Trimesh(o.vert_properties[:, :3], o.tri_verts); t.export(name); return t
tt, tb, tc = save(top, 'remote_case_top.stl'), save(bot, 'remote_case_bottom.stl'), save(case, 'remote_case_assembled.stl')
P = dict(OL=OL, OW=OW, DEPTH=DEPTH, z_bez0=z_bez0, z_bez1=z_bez1, z_body1=z_body1, z_bat1=z_bat1, usb_z=usb_z, usb_s=usb_s, scr_z=scr_z,
         BEZ=[BEZ_L, BEZ_W, BEZ_T], BODY=[BODY_L, BODY_W, BODY_D], BAT=[BAT_L, BAT_W, BAT_T], SCR_X=SCR_X, USB=[USB_Y, USB_Zs], LIP=[LIP_T, LIP_OVER],
         MAG=[MAG_D, MAG_T, MAG_X], SIDE_MAG=[SIDE_MAG_T, side_s, side_z], vol_top=tt.volume / 1000, vol_bot=tb.volume / 1000)
json.dump(P, open('params.json', 'w'), indent=1)
print(f"case {OL:.1f} x {OW:.1f} x {DEPTH:.1f} (+ knob 8.6) | top {tt.volume/1000:.1f} cm3 wt {tt.is_watertight} | bottom {tb.volume/1000:.1f} cm3 wt {tb.is_watertight}")
print(f"side magnets: {'top' if SIDE_MAG_TOP else 'bottom'} long side, x +-{MAG_X}, z {side_z:.1f}, pocket {MAG_D} x {SIDE_MAG_T}; wall left behind the pocket {OW/2-SIDE_MAG_T-(BODY_W/2+PLAY):.1f}; gap pocket edge to screw-head recess {SCR_X-CB_D/2-(MAG_X+MAG_D/2):.1f}; pocket z {side_z-MAG_D/2:.1f}..{side_z+MAG_D/2:.1f} of {DEPTH:.1f}")
print(f"wall at the screw {OL/2-BAT_L/2:.1f}, screw x {SCR_X}, z {scr_z:.1f}; usb z {usb_z:.1f}; side wall at the body {OL/2-(BODY_L/2+PLAY):.1f}; top/bottom wall {OW/2-(BODY_W/2+PLAY):.1f}")

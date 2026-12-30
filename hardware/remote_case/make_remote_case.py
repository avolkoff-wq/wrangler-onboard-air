"""Handheld case for the battery DinMeter remote (Wrangler Air). Two halves split at the mid plane (y = 0), 2 x M2 x 25.
Usage: python3 make_remote_case.py [mirror] [sidetop]   (mirror = USB-C slot at the other end; sidetop = side magnets in the top side)
Magnets, all 10 x 2 mm discs: two in the back wall (put in from inside before closing, 0.8 mm skin outside), two in a long side wall
(also from inside, 0.8 mm skin outside, glued to the pocket floor; the DinMeter body then closes the pockets).
The front lip overlaps the DinMeter bezel by 1 mm and holds it; the battery sits behind the body. Units mm.
Axes: x = long side, y = up, z = depth from the front face backwards (right-handed, so seen from the front +x is on the LEFT: the knob end is -x).
DinMeter sizes are from the M5Stack drawing K134-din_meter_asm_v1.pdf: bezel 53 x 30 x 2.5, body 45.6 x 22.2 x 20.4 behind it, knob dia 12, 8.6 proud.
USB-C: in the END face at the knob end (the drawing's end view shows the receptacle there, long axis along the 22.2 mm height; the owner confirmed
the side on his DinMeter v1.1, 30.12.2026). Its centre is about 10.6 mm behind the bezel (scaled from the drawing, +-0.7 mm; the slot is oversize).
The slot in the long side of the DinMeter body, seen on the owner's photo, is an empty window for the mounting bracket, not the USB.
Battery (owner's photos): a 602025 cell (6 x 20 x 25 mm, 250 mAh) on the back at the knob end, a little sunk into the body; the DC terminal and the
two Grove sockets stand about 3 mm proud at the other end. So the room behind the body is one full-footprint space, REAR deep."""
import sys, json, numpy as np, manifold3d as mf, trimesh
MIRROR_USB = 'mirror' in sys.argv
BEZ_L, BEZ_W, BEZ_T, BEZ_R = 53.0, 30.0, 2.5, 3.0
BODY_L, BODY_W, BODY_D = 45.6, 22.2, 20.4
PLAY = 0.2                      # clearance per side
LIP_T, LIP_OVER = 1.2, 1.0      # front lip thickness, overlap on the bezel edge
REAR = 5.2                      # room behind the body over its whole footprint: the 602025 cell sits in the body and stands 4.4 mm proud (owner photo, scaled), sockets 3.3 mm
BAT_T = REAR
BACK = 3.0                      # back wall, holds two magnets
WALL = 1.8                      # wall around the bezel, long sides
WALL_END = 2.2                  # at the two ends; the thin M2 screws fit between the body and this wall, under the bezel overhang
R_OUT, R_FRONT = 6.0, 2.0       # corners seen from the front, soft front edge
Z_SW, SW_X, SW_Y = 20.4, 5.0, 7.0   # the back sweeps in from this depth like an ellipse: by SW_X at the ends, SW_Y at the long sides
SEAM = 0.5                      # shadow line along the joint of the halves, width and depth
MAG_D, MAG_T, MAG_X = 10.3, 2.2, 11.0   # 2 magnets 10 x 2 in the back wall, from inside
SIDE_MAG_X = 15.0               # side magnets: clear of the screw heads
SIDE_SKIN = 0.8                 # 2 more magnets 10 x 2 in a long side wall, put in from INSIDE like the back ones; this skin stays outside
SIDE_MAG_TOP = 'sidetop' in sys.argv   # default: the bottom long side (the screw-head side); 'sidetop' puts them in the top side
USB_Z_BEHIND, USB_Y, USB_Zs = 10.6, 14.0, 9.0   # slot for the plug overmould in the knob-end wall: centre behind the bezel, size along y and z
SCR_X, PILOT, CLEAR, CB_D, CB_H = 25.2, 1.7, 2.4, 4.2, 3.4   # M2 x 25 self-tapping into the top half

pl, pw = BEZ_L + 2 * PLAY, BEZ_W + 2 * PLAY
OL, OW = pl + 2 * WALL_END, pw + 2 * WALL
z_bez0 = LIP_T; z_bez1 = LIP_T + BEZ_T + 0.1
z_body1 = z_bez1 + BODY_D + REAR
z_bat1 = z_body1
DEPTH = z_bat1 + BACK
def rbox(l, w, r, z0, z1, seg=48):
    r = min(r, l / 2 - 0.01, w / 2 - 0.01)
    cs = mf.CrossSection.square([l - 2 * r, w - 2 * r], True).offset(r, mf.JoinType.Round, 2.0, seg)
    return cs.extrude(z1 - z0).translate([0, 0, z0])
def shell(d=0.0):                                                       # d = inset all round (for the shadow line)
    prof = [(R_FRONT * (1 - np.cos(q)), R_FRONT * (1 - np.sin(q)), None) for q in np.linspace(0, np.pi / 2, 14)]    # z, inset
    lv = [(z, i, i, max(R_OUT - i, 1.0)) for z, i, _ in prof]
    for q in np.linspace(0, np.pi / 2, 40):
        k = 1 - np.cos(q); lv.append((Z_SW + (DEPTH - Z_SW) * np.sin(q), SW_X * k, SW_Y * k, R_OUT - 1.0 * k))
    pts = []
    for z, ix, iy, r in lv:
        hx, hy, r = OL / 2 - ix - d, OW / 2 - iy - d, max(r - d, 0.5)
        for sx, sy, q0 in ((1, 1, 0), (-1, 1, np.pi / 2), (-1, -1, np.pi), (1, -1, 1.5 * np.pi)):
            for q in np.linspace(q0, q0 + np.pi / 2, 20):
                pts.append((sx * (hx - r) + r * np.cos(q), sy * (hy - r) + r * np.sin(q), z))
    return mf.Manifold.hull_points(np.array(pts))
case = shell()
case -= (case - shell(SEAM)) ^ mf.Manifold.cube([200, SEAM, 200], True)                                    # shadow line at the joint
case -= rbox(pl - 2 * LIP_OVER, pw - 2 * LIP_OVER, BEZ_R - LIP_OVER + PLAY, -1, z_bez0 + 0.01)          # window in the lip
CH = 0.8                                                                                                # the window opens outwards: a chamfer into the lip
case -= mf.Manifold.batch_hull([rbox(pl - 2 * LIP_OVER + 2 * e, pw - 2 * LIP_OVER + 2 * e, BEZ_R - LIP_OVER + PLAY + e, z, z + 0.001) for e, z in ((0, CH), (CH + 0.1, -0.1))])
case -= rbox(pl, pw, BEZ_R + PLAY, z_bez0, z_bez1)                                                       # bezel groove
case -= rbox(BODY_L + 2 * PLAY, BODY_W + 2 * PLAY, 1.0, z_bez1 - 0.01, z_body1)                          # body
for sx in (-1, 1):                                                                                      # magnets
    case -= mf.Manifold.cylinder(MAG_T + 0.01, MAG_D / 2, MAG_D / 2, 64).translate([sx * MAG_X, 0, z_bat1 - 0.01])
side_s = 1 if SIDE_MAG_TOP else -1; side_z = 14.0   # on the flat part of the side
for sx in (-1, 1):                                                                                      # side magnets, axis along y
    y_in, y_skin = BODY_W / 2 + PLAY - 0.01, OW / 2 - SIDE_SKIN                                          # inner wall face .. skin
    c = mf.Manifold.cylinder(y_skin - y_in, MAG_D / 2, MAG_D / 2, 64).rotate([-90, 0, 0])                  # along +y from y = 0
    case -= c.translate([sx * SIDE_MAG_X, y_in if SIDE_MAG_TOP else -y_skin, side_z])
usb_z = LIP_T + BEZ_T + USB_Z_BEHIND; usb_s = 1 if MIRROR_USB else -1   # -x = the knob end
ovl = lambda y, z, l: mf.CrossSection.square([z - 7, y - 7], True).offset(3.5, mf.JoinType.Round, 2.0, 64).extrude(l).rotate([0, 90, 0])
case -= ovl(USB_Y, USB_Zs, 20).translate([OL / 2 - 10 if usb_s > 0 else -OL / 2 - 10, 0, usb_z])           # USB-C plug
scr_z = 22.0   # behind the USB slot, beside the space behind the body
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
         BEZ=[BEZ_L, BEZ_W, BEZ_T], BODY=[BODY_L, BODY_W, BODY_D], REAR=REAR, SCR_X=SCR_X, USB=[USB_Y, USB_Zs], LIP=[LIP_T, LIP_OVER],
         MAG=[MAG_D, MAG_T, MAG_X], SIDE_MAG=[SIDE_SKIN, side_s, side_z, SIDE_MAG_X], vol_top=tt.volume / 1000, vol_bot=tb.volume / 1000)
json.dump(P, open('params.json', 'w'), indent=1)
print(f"case {OL:.1f} x {OW:.1f} x {DEPTH:.1f} (+ knob 8.6) | top {tt.volume/1000:.1f} cm3 wt {tt.is_watertight} | bottom {tb.volume/1000:.1f} cm3 wt {tb.is_watertight}")
bx = BODY_L / 2 + PLAY
print(f"side magnets: {'top' if SIDE_MAG_TOP else 'bottom'} long side, x +-{SIDE_MAG_X}, z {side_z:.1f}; gap to the screw-head recess along x {SCR_X-CB_D/2-(SIDE_MAG_X+MAG_D/2):.2f}; skin outside {SIDE_SKIN}, pocket {OW/2-SIDE_SKIN-BODY_W/2-PLAY:.1f} deep from inside, closed by the DinMeter body")
print(f"screws x +-{SCR_X}, z {scr_z:.1f}: wall to the body space {SCR_X-CLEAR/2-bx:.2f}, to the end face {OL/2-SCR_X-CLEAR/2:.2f}, to the USB slot along z {scr_z-CLEAR/2-(usb_z+USB_Zs/2):.2f}, to the back face {DEPTH-scr_z-CB_D/2:.2f}")
print(f"usb slot {USB_Y} (y) x {USB_Zs} (z) in the {'far' if MIRROR_USB else 'knob'} end, z {usb_z-USB_Zs/2:.1f}..{usb_z+USB_Zs/2:.1f}, tunnel {OL/2-bx:.1f} long; room behind the body {REAR}; back wall {BACK}; long wall {OW/2-(BODY_W/2+PLAY):.1f}")

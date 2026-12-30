"""Handheld case for the battery DinMeter remote (Wrangler Air). Two halves split at the mid plane (y = 0), 2 x M2 x 16 into M2 x 4 heat-set brass inserts.
Shape: flat facets and 45 degree bevels (machined-metal look), jogged grooves and slanted cuts; every outer face is a 45 degree overhang or better when printed on its long side.
Usage: python3 make_remote_case.py [mirror] [sidetop]   (mirror = USB-C slot at the other end; sidetop = side magnets in the top side)
Magnets, all 10 x 2 mm discs: two in the back wall (put in from inside before closing, 0.8 mm skin outside), two in a long side wall
(also from inside, 0.8 mm skin outside, glued to the pocket floor; the DinMeter body then closes the pockets).
The front lip overlaps the DinMeter bezel by 1 mm and holds it; the battery sits behind the body. Units mm.
Axes: x = long side, y = up, z = depth from the front face backwards (right-handed, so seen from the front +x is on the LEFT: the knob end is -x).
DinMeter sizes are from the M5Stack drawing K134-din_meter_asm_v1.pdf: bezel 53 x 30 x 2.5 with R5 corners (measured on the vector drawing, 1:1), body 45.6 x 22.2 x 20.4 behind it, knob dia 12, 8.6 proud.
USB-C: in the END face at the knob end (the drawing's end view shows the receptacle there, long axis along the 22.2 mm height; the owner confirmed
the side on his DinMeter v1.1, 30.12.2026). Its centre is about 10.6 mm behind the bezel (scaled from the drawing, +-0.7 mm; the slot is oversize).
The slot in the long side of the DinMeter body, seen on the owner's photo, is an empty window for the mounting bracket, not the USB.
Battery (owner's photos): a 602025 cell (6 x 20 x 25 mm, 250 mAh) on the back at the knob end, a little sunk into the body; the DC terminal and the
two Grove sockets stand about 3 mm proud at the other end. So the room behind the body is one full-footprint space, REAR deep."""
import sys, json, numpy as np, manifold3d as mf, trimesh
MIRROR_USB = 'mirror' in sys.argv
BEZ_L, BEZ_W, BEZ_T, BEZ_R = 53.0, 30.0, 2.5, 5.0
BODY_L, BODY_W, BODY_D = 45.6, 22.2, 20.4
PLAY = 0.2                      # clearance per side
LIP_T, LIP_OVER = 1.2, 1.0      # front lip thickness, overlap on the bezel edge
REAR = 5.2                      # room behind the body over its whole footprint: the 602025 cell sits in the body and stands 4.4 mm proud (owner photo, scaled), sockets 3.3 mm
BAT_T = REAR
BACK = 3.0                      # back wall, holds two magnets
WALL = 1.8                      # wall around the bezel, long sides
WALL_END = 2.2                  # at the two ends; the thin M2 screws fit between the body and this wall, under the bezel overhang
C_OUT, C_BACK = 4.2, 2.5         # corner cut of the outline (octagon): over the depth, on the back face
BEV_F, BEV_B = 1.5, 7.0         # 45 degree bevels: front edge, back edge
GRV_W, GRV_D = 1.2, 0.8         # decorative grooves
SEAM = 0.5                      # shadow line along the joint of the halves, width and depth
MAG_D, MAG_T, MAG_X = 10.3, 2.2, 11.0   # 2 magnets 10 x 2 in the back wall, from inside
SIDE_MAG_X = 15.0               # side magnets: clear of the screw heads
SIDE_SKIN = 0.8                 # 2 more magnets 10 x 2 in a long side wall, put in from INSIDE like the back ones; this skin stays outside
SIDE_MAG_TOP = 'sidetop' in sys.argv   # default: the bottom long side (the screw-head side); 'sidetop' puts them in the top side
USB_Z_BEHIND, USB_Y, USB_Zs = 10.6, 14.0, 9.0   # slot for the plug overmould in the knob-end wall: centre behind the bezel, size along y and z
SCR_X, CLEAR, CB_D, SEAT_Y = 25.95, 2.4, 4.2, 12.1   # M2 x 16; the head sits on y = -SEAT_Y, in the corner facet; x = the middle of the end wall
INS_D, INS_L, INS_HOLE, INS_LIP, INS_LIP_D = 3.2, 4.0, 7.0, 0.4, 3.8   # heat-set insert ruthex RX-M2x4 (outer 3.6, hole 3.2, min wall 1.3), pressed in from the split face of the top half; the shallow lip takes the squeezed-out plastic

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
    pts = []
    for z, i, c in ((0, BEV_F, C_OUT - 0.4), (BEV_F, 0, C_OUT), (DEPTH - BEV_B, 0, C_OUT), (DEPTH, BEV_B, C_BACK)):
        hx, hy = OL / 2 - i - d, OW / 2 - i - d
        for sx in (-1, 1):
            for sy in (-1, 1): pts += [(sx * (hx - c), sy * hy, z), (sx * hx, sy * (hy - c), z)]
    return mf.Manifold.hull_points(np.array(pts, float))
def groove(lines, w=None):                                              # 2D: thick polylines
    w = w or GRV_W; cs = mf.CrossSection()
    for ln in lines:
        for a, b in zip(ln[:-1], ln[1:]):
            c = [mf.CrossSection.circle(w / 2, 8).translate(p) for p in (a, b)]
            cs += mf.CrossSection.batch_hull(c)
    return cs
case = shell()
case -= (case - shell(SEAM)) ^ mf.Manifold.cube([200, SEAM, 200], True)                                    # shadow line at the joint
def win(e, z0, z1):                                                     # window with cut corners like the outline, grown by e
    hx, hy, c = pl / 2 - LIP_OVER + e, pw / 2 - LIP_OVER + e, 3.0 + 0.586 * e
    return mf.CrossSection([[(hx - c, -hy), (hx, -hy + c), (hx, hy - c), (hx - c, hy), (-hx + c, hy), (-hx, hy - c), (-hx, -hy + c), (-hx + c, -hy)]]).extrude(z1 - z0).translate([0, 0, z0])
case -= win(0, -1, z_bez0 + 0.01)                                                                        # window in the lip
CH = 0.7                                                                                                # it opens outwards: a bevel into the lip
case -= mf.Manifold.batch_hull([win(0, CH, CH + 0.001), win(CH + 0.1, -0.1, -0.099)])
case -= rbox(pl, pw, BEZ_R + PLAY, z_bez0, z_bez1)                                                       # bezel groove
room = rbox(BODY_L + 2 * PLAY, BODY_W + 2 * PLAY, 1.0, z_bez1 - 0.01, z_body1)                          # body
bx_, by_, cc = BODY_L / 2 + PLAY, BODY_W / 2 + PLAY, 2.5                                                # behind the body the room has cut corners, to keep the wall under the back bevel
oct_ = mf.CrossSection([[(bx_ - cc, -by_), (bx_, -by_ + cc), (bx_, by_ - cc), (bx_ - cc, by_), (-bx_ + cc, by_), (-bx_, by_ - cc), (-bx_, -by_ + cc), (-bx_ + cc, -by_)]])
room -= mf.Manifold.cube([200, 200, 20], True).translate([0, 0, z_bez1 + BODY_D + 0.6 + 10]) - oct_.extrude(60)
case -= room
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
    case -= cyl(CB_D, OW / 2 - SEAT_Y + 0.01, -OW / 2 - 0.01)   # head recess
    case -= cyl(INS_D, INS_HOLE, 0.0)                          # insert hole in the top half, the rest of the depth is room for the screw tip and melted plastic
    case -= cyl(INS_LIP_D, INS_LIP, 0.0)
# --- grooves -------------------------------------------------------------------------------------------
def on_back(cs): return cs.extrude(GRV_D + 1).translate([0, 0, DEPTH - GRV_D])
def on_side(cs, s): # 2D (x, z) on the long side s = +1 top, -1 bottom
    return cs.extrude(GRV_D + 1).rotate([90, 0, 0]).translate([0, OW / 2 + 1 if s > 0 else -OW / 2 + GRV_D, 0])
def on_far(cs):      # 2D (y, z) on the end without USB
    m = cs.extrude(GRV_D + 1).rotate([90, 0, 90])
    return m.translate([OL / 2 - GRV_D, 0, 0]) if usb_s < 0 else m.translate([-OL / 2 - 1, 0, 0])
slash = lambda x, y0, y1, n, p, k=0.6: [[(x + i * p, y0), (x + i * p + k * (y1 - y0), y1)] for i in range(n)]
case -= on_back(groove([[(-19.5, -2.5), (-19.5, 5.2), (-17.3, 7.4), (-3.5, 7.4), (-1.9, 5.8), (6.2, 5.8), (7.8, 7.4), (12.5, 7.4)],
                        [(19.5, 2.5), (19.5, -5.2), (17.3, -7.4), (3.5, -7.4), (1.9, -5.8), (-6.2, -5.8), (-7.8, -7.4), (-12.5, -7.4)]]))
case -= on_back(groove(slash(15.0, 6.2, 8.2, 3, 2.0) + slash(-20.2, -8.2, -6.2, 3, 2.0), 0.9))
for s in (-1, 1):
    if s == side_s: case -= on_side(groove(slash(-6.0, 10.5, 17.5, 4, 2.6), 1.1), s)                       # between the side magnets
    else: case -= on_side(groove([[(-20, 6), (-20, 17.5), (-17.5, 20), (-7, 20), (-4.5, 17.5), (4.5, 17.5), (7, 20), (17.5, 20), (20, 17.5), (20, 6)]])
                          + groove(slash(-6.0, 7.0, 13.0, 4, 2.6), 1.1), s)
case -= on_far(groove(slash(-9.0, 7.5, 13.5, 2, 2.6) + slash(2.8, 7.5, 13.5, 2, 2.6), 1.1))
half = mf.Manifold.cube([200, 100, 200], True)
top = case ^ half.translate([0, 50, 0]); bot = case ^ half.translate([0, -50, 0])
def save(m, name):
    o = m.to_mesh(); t = trimesh.Trimesh(o.vert_properties[:, :3], o.tri_verts); t.export(name); return t
tt, tb, tc = save(top, 'remote_case_top.stl'), save(bot, 'remote_case_bottom.stl'), save(case, 'remote_case_assembled.stl')
P = dict(OL=OL, OW=OW, DEPTH=DEPTH, z_bez0=z_bez0, z_bez1=z_bez1, z_body1=z_body1, z_bat1=z_bat1, usb_z=usb_z, usb_s=usb_s, scr_z=scr_z,
         BEZ=[BEZ_L, BEZ_W, BEZ_T], BODY=[BODY_L, BODY_W, BODY_D], REAR=REAR, SCR_X=SCR_X, SEAT_Y=SEAT_Y, INS=[INS_D, INS_L, INS_LIP], USB=[USB_Y, USB_Zs], LIP=[LIP_T, LIP_OVER],
         MAG=[MAG_D, MAG_T, MAG_X], SIDE_MAG=[SIDE_SKIN, side_s, side_z, SIDE_MAG_X], vol_top=tt.volume / 1000, vol_bot=tb.volume / 1000)
json.dump(P, open('params.json', 'w'), indent=1)
print(f"case {OL:.1f} x {OW:.1f} x {DEPTH:.1f} (+ knob 8.6) | top {tt.volume/1000:.1f} cm3 wt {tt.is_watertight} | bottom {tb.volume/1000:.1f} cm3 wt {tb.is_watertight}")
bx = BODY_L / 2 + PLAY
print(f"side magnets: {'top' if SIDE_MAG_TOP else 'bottom'} long side, x +-{SIDE_MAG_X}, z {side_z:.1f}; gap to the screw-head recess along x {SCR_X-CB_D/2-(SIDE_MAG_X+MAG_D/2):.2f}; skin outside {SIDE_SKIN}, pocket {OW/2-SIDE_SKIN-BODY_W/2-PLAY:.1f} deep from inside, closed by the DinMeter body")
print(f"screws x +-{SCR_X}, z {scr_z:.1f}: wall to the body space {SCR_X-CLEAR/2-bx:.2f}, to the end face {OL/2-SCR_X-CLEAR/2:.2f}, to the USB slot along z {scr_z-CLEAR/2-(usb_z+USB_Zs/2):.2f}, to the back face {(DEPTH-BEV_B-scr_z)-CB_D/2:.2f} (to the bevel)")
print(f"insert hole {INS_D} x {INS_HOLE}: wall inside {SCR_X-INS_D/2-bx:.2f}, outside {OL/2-SCR_X-INS_D/2:.2f} (min 1.3), to the USB slot {scr_z-INS_D/2-(usb_z+USB_Zs/2):.2f}; M2 x 16 ends at y {16-SEAT_Y:.1f}, thread engaged {16-SEAT_Y-INS_LIP:.1f} of {INS_L}")
print(f"usb slot {USB_Y} (y) x {USB_Zs} (z) in the {'far' if MIRROR_USB else 'knob'} end, z {usb_z-USB_Zs/2:.1f}..{usb_z+USB_Zs/2:.1f}, tunnel {OL/2-bx:.1f} long; room behind the body {REAR}; back wall {BACK}; long wall {OW/2-(BODY_W/2+PLAY):.1f}")

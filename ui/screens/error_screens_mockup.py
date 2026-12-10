"""Full-screen error mock-ups for firmware 0.8.3 (landscape 240x135, portrait 135x240), FreeSans like the firmware.
Adafruit GFX fonts are converted at 141 dpi: 9 pt = 17.6 px em, 12 pt = 23.5, 18 pt = 35."""
from PIL import Image, ImageDraw, ImageFont
FS = '/usr/share/fonts/truetype/freefont/'
f = lambda pt, b=True: ImageFont.truetype(FS + ('FreeSansBold.ttf' if b else 'FreeSans.ttf'), round(pt * 141 / 72))
RED, AMB = (210, 20, 20), (255, 150, 0)
# (title, explanation lines, colour, what the cycle did)
E = [
 ("CONNECT HOSES", ["Air only in the manifold,", "no wheels on the line.", "Compressor not started."], AMB),
 ("HOSE OFF?", ["Pressure fell while", "pumping. Check hoses", "and chucks."], AMB),
 ("WHEEL OFF?", ["Line fills faster than", "at the start. A chuck", "came off a valve."], AMB),
 ("VENT TOO FAST", ["Air leaves faster than", "learned. Check hoses", "and chucks."], AMB),
 ("COMPRESSOR ON", ["Runs without the", "controller. AUX2 on?", "Else a relay is stuck."], RED),
 ("OVER 3.0 BAR", ["Line above the cap.", "Compressor stopped,", "check the target."], RED),
 ("SENSOR", ["No signal from the", "pressure sensor. Check", "the sensor cable."], RED),
 ("VALVE OPEN", ["Pressure falls with the", "valve shut. Valve stuck", "or leaking."], RED),
 ("NO RISE", ["No rise in 60 s.", "Leak or compressor", "not running."], AMB),
 ("LOW VOLTAGE", ["Below 11.5 V while", "pumping. Start the", "engine, then retry."], AMB),
]
def tw(d, s, fo): return d.textbbox((0, 0), s, font=fo)[2]
def screen(title, lines, col, portrait):
    W, H = (135, 240) if portrait else (240, 135)
    im = Image.new('RGB', (W, H), col); d = ImageDraw.Draw(im)
    fg = (0, 0, 0) if col == AMB else (255, 255, 255)
    # title: biggest bold that fits, two lines in portrait if needed
    words = title.split(' '); tl = [title]; fo = f(9)
    for pt in (12, 9):
        fo = f(pt)
        if tw(d, title, fo) <= W - 10: tl = [title]; break
        if portrait and len(words) > 1 and max(tw(d, w, fo) for w in words) <= W - 4: tl = words; break
    y = 6 if not portrait else 14
    # warning triangle
    cx = W // 2; tri = [(cx, y), (cx - 13, y + 22), (cx + 13, y + 22)]
    d.polygon(tri, outline=fg, width=3); d.text((cx, y + 15), '!', font=f(9), fill=fg, anchor='mm')
    y += 28
    for t in tl: d.text((W // 2, y), t, font=fo, fill=fg, anchor='mt'); y += d.textbbox((0, 0), t, font=fo)[3] + 4
    y += 4 if not portrait else 14
    body = f(9, False)
    if portrait:  # rewrap to the narrow width
        txt = ' '.join(lines).split(' '); lines2 = []; cur = ''
        for w_ in txt:
            c = (cur + ' ' + w_).strip()
            if tw(d, c, body) <= W - 10: cur = c
            else: lines2.append(cur); cur = w_
        lines2.append(cur); lines = lines2
    for t in lines: d.text((W // 2, y), t, font=body, fill=fg, anchor='mt'); y += 17
    # bottom hint bar
    d.rectangle([0, H - 16, W, H], fill=(0, 0, 0)); d.text((W // 2, H - 8), 'press: OK', font=ImageFont.truetype(FS + 'FreeSans.ttf', 12), fill=(255, 255, 255), anchor='mm')
    return im
def sheet(portrait, fn, cols):
    S = 2; tiles = [screen(*e, portrait).resize(((135 if portrait else 240) * S, (240 if portrait else 135) * S), Image.NEAREST) for e in E]
    w, h = tiles[0].size; pad = 16; rows = (len(tiles) + cols - 1) // cols
    out = Image.new('RGB', (cols * (w + pad) + pad, rows * (h + pad) + pad), (40, 40, 40))
    for i, t in enumerate(tiles): out.paste(t, (pad + (i % cols) * (w + pad), pad + (i // cols) * (h + pad)))
    out.save(fn)
sheet(False, 'error_screens_landscape.png', 4); sheet(True, 'error_screens_portrait.png', 5)

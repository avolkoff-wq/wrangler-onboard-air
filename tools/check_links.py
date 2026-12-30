#!/usr/bin/env python3
"""Checks that the three programs still fit together (docs/links.md): the main firmware (firmware/wrangler_air), the
remote (firmware/remote) and the phone app (android). Run by the git pre-commit hook (.githooks) and by GitHub Actions
on every push. Plain Python 3, no packages. Exit 1 with a list of what does not match.

What it checks:
  1. sound ids: every id the main unit publishes (sound.h mark) is played by the remote and the app, with the same notes
  2. INPUT codes: every code the remote or the app writes is handled by the main unit (ble.h InputCb)
  3. STATE bytes: the remote and the app read no byte the main unit does not write
  4. copied code: the PURGE picture (ui_draw.h / render.h) and the card places (ui_carousel.h car::slot / lmenu.h slot)
  5. menu pictures: every menu entry of the main unit has a picture in the app (MenuIcons.kt)
  6. versions: one number for the main unit, the remote and the app; docs/links.md names it
"""
import re, sys, pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
MAIN, REMOTE, APP = ROOT / "firmware/wrangler_air", ROOT / "firmware/remote/wrangler_remote", ROOT / "android/app/src/main/java/air/wrangler"
bad = []
def read(p): return (p if isinstance(p, pathlib.Path) else ROOT / p).read_text(encoding="utf-8")
def fail(msg): bad.append(msg)
def strip_comments(s): return re.sub(r"//[^\n]*", "", s)

# ---------- 1. sounds ----------
main_ids = set()
for f in MAIN.glob("*.h"):
    for m in re.finditer(r"\bmark\(([^;]*?)\);", strip_comments(read(f))):
        main_ids |= {int(x) for x in re.findall(r"\b(\d+)\b", m.group(1))}
rs = strip_comments(read(REMOTE / "rsound.h"))
body = rs[rs.index("inline void sndId"):]
remote_notes = {}
for m in re.finditer(r"((?:case \d+:\s*)+)(.*?)break;", body, re.S):
    ids = [int(x) for x in re.findall(r"case (\d+):", m.group(1))]
    act = m.group(2)
    rep = re.search(r"sndRepeat\(\{(\d+),\s*(\d+),\s*(\d+)\},\s*(\d+)\)", act)
    notes = [tuple(map(int, rep.groups()[:3]))] * int(rep.group(4)) if rep else [tuple(map(int, n)) for n in re.findall(r"\{(\d+),\s*(\d+),\s*(\d+)\}", act)]
    for i in ids: remote_notes[i] = notes
remote_notes[1] = [(2600, 15, 0)]; remote_notes[2] = [(3500, 45, 0)]   # the remote makes tick and click itself (sndTick / sndClick)
ap = read(APP / "Sounds.kt")
app_notes = {}
for m in re.finditer(r"^\s*(\d+) to (.*?),\s*(?://.*)?$", ap, re.M):
    one = [tuple(map(int, n)) for n in re.findall(r"N\((\d+), (\d+), (\d+)\)", m.group(2))]
    k = re.match(r"List\((\d+)\)", m.group(2))
    app_notes[int(m.group(1))] = one * int(k.group(1)) if k else one
for i in sorted(main_ids):
    if i not in remote_notes: fail(f"sound id {i}: the main unit plays it (mark), the remote does not (rsound.h sndId)")
    if i not in app_notes: fail(f"sound id {i}: the main unit plays it (mark), the app does not (Sounds.kt)")
    if i in remote_notes and i in app_notes and remote_notes[i] != app_notes[i]:
        fail(f"sound id {i}: remote {remote_notes[i]} != app {app_notes[i]}")

# ---------- 2. INPUT codes ----------
ble = strip_comments(read(MAIN / "ble.h"))
icb = ble[ble.index("class InputCb"):ble.index("inline ServerCb")]
handled = {int(x) for x in re.findall(r"case (\d+):", icb)}
sent = {}
def codes(expr):   # an int, or the two values of a ternary "cond ? a : b"
    t = re.search(r"\?\s*(\d+)\s*:\s*(\d+)\s*$", expr.strip())
    return [int(t.group(1)), int(t.group(2))] if t else [int(x) for x in re.findall(r"^\s*(\d+)\s*$", expr)]
for m in re.finditer(r"rlink::send\(([^,]+),", strip_comments(read(REMOTE / "wrangler_remote.ino"))):
    for x in codes(m.group(1)): sent.setdefault(x, "remote")
for f in APP.glob("*.kt"):
    for m in re.finditer(r"\bsend\(([^()]*)\)", read(f)):
        for x in codes(m.group(1).replace(" else ", " : ").replace("if (", "? ")): sent.setdefault(x, "app " + f.name)
for code, who in sorted(sent.items()):
    if code not in handled: fail(f"INPUT {code}: sent by the {who}, not handled by the main unit (ble.h InputCb)")

# ---------- 3. STATE bytes ----------
n = int(re.search(r"constexpr size_t STATE_N = (\d+);", ble).group(1))
pack = ble[ble.index("inline size_t pack("):ble.index("return STATE_N;")]
written = set()
for m in re.finditer(r"b\[(\d+)\]", pack): written.add(int(m.group(1)))
for m in re.finditer(r"p16\((\d+)", pack): written |= {int(m.group(1)), int(m.group(1)) + 1}
for m in re.finditer(r"p32\((\d+)", pack): written |= set(range(int(m.group(1)), int(m.group(1)) + 4))
for m in re.finditer(r"p16\(42 \+ 2 \* i", pack): written |= set(range(42, 58))
proto = strip_comments(read(REMOTE / "proto.h"))
ps = proto[proto.index("inline bool parseState"):]
ps = ps[:ps.index("\n}\n")]
for i in {int(x) for x in re.findall(r"b\[(\d+)\]", ps)}:
    if i not in written: fail(f"STATE byte {i}: read by the remote (proto.h parseState), not written by the main unit (ble.h pack)")
    if i >= n: fail(f"STATE byte {i}: read by the remote, STATE_N is {n}")
bk = read(APP / "Ble.kt")
dec = bk[bk.index("fun decodeState"):] if "fun decodeState" in bk else bk
dec = dec[:dec.index("\n    }\n") if "\n    }\n" in dec else len(dec)]
for m in re.finditer(r"\b(u8|s16|u32)\((\d+)\)", dec):
    w = {"u8": 1, "s16": 2, "u32": 4}[m.group(1)]
    for i in range(int(m.group(2)), int(m.group(2)) + w):
        if i not in written: fail(f"STATE byte {i}: read by the app (Ble.kt decodeState {m.group(0)}), not written by the main unit")

# ---------- 4. copied code ----------
def body_of(text, start, end_pat, after=None):
    a = text.index(start, text.index(after) if after else 0); b = text.index(end_pat, a)
    return text[a:b]
def norm(s): return [l.strip() for l in strip_comments(s).splitlines() if l.strip() and "Mute" not in l]
mp = body_of(read(MAIN / "ui_draw.h"), "const float s = w / 52.0f", "\n}\n", "void drawPurgeIcon(")
rp = body_of(read(REMOTE / "render.h"), "const float s = w / 52.0f", "\n}\n", "void drawPurgeIcon(")
if norm(mp) != norm(rp): fail("PURGE picture: ui_draw.h drawPurgeIcon and remote render.h drawPurgeIcon differ (copy one into the other)")
nums = lambda s: re.findall(r"-?\d+", strip_comments(s))
ms = body_of(read(MAIN / "ui_carousel.h"), "inline R slot(int k, int n)", "\n}\n")
ls = body_of(read(REMOTE / "lmenu.h"), "inline R slot(bool wide, int k, int n)", "\n}\n")
if nums(ms) != nums(ls): fail("card places: main ui_carousel.h car::slot and remote lmenu.h slot have different numbers")
mpn = re.search(r"inline R panel\(\) \{ return portrait\(\) \? R\{([^}]*)\} : R\{([^}]*)\}", read(MAIN / "ui_carousel.h"))
rpn = re.search(r"inline R panel\(bool wide\) \{ return wide \? R\{([^}]*)\} : R\{([^}]*)\}", read(REMOTE / "lmenu.h"))
if not mpn or not rpn or (mpn.group(2), mpn.group(1)) != (rpn.group(1), rpn.group(2)):
    fail("panel place: main ui_carousel.h car::panel and remote lmenu.h panel differ")

# ---------- 5. menu pictures in the app ----------
ino = read(MAIN / "wrangler_air.ino")
menu = re.search(r"const char\* const MENU\[\] = \{(.*?)\};", ino, re.S).group(1)
labels = [l for l in re.findall(r'"([^"]*)"', menu) if l]
icons = read(APP / "MenuIcons.kt")
for l in labels:
    if f'"{l}" ->' not in icons and f'"{l}",' not in icons and l not in ("EXIT", "RESET ALL"):
        fail(f'menu entry "{l}": no picture in the app (MenuIcons.kt draw), the phone shows a blank card')

# ---------- 6. versions ----------
fw = re.search(r'#define FW_VERSION "([^"]+)"', read(MAIN / "config.h")).group(1)
rf = re.search(r'#define RFW_VERSION "([^"]+)"', read(REMOTE / "rconfig.h")).group(1)
av = re.search(r'versionName = "([^"]+)"', read("android/app/build.gradle.kts")).group(1)
if not (fw == rf == av): fail(f"versions: one number for all three (owner): main {fw} (config.h FW_VERSION), remote {rf} (rconfig.h RFW_VERSION), app {av} (build.gradle.kts versionName)")
links = read("docs/links.md")
cur = re.search(r"Current set: firmware (\S+), remote (\S+), app (\S+)", links)
if not cur or cur.groups() != (fw, rf, av):
    fail(f"docs/links.md 'Current set' line must read: Current set: firmware {fw}, remote {rf}, app {av}")

if bad:
    print("check_links: the three programs do not fit together:")
    for b in bad: print("  - " + b)
    print("see docs/links.md")
    sys.exit(1)
print(f"check_links: ok (firmware {fw}, remote {rf}, app {av}; sounds {len(main_ids)}, inputs {len(sent)}, STATE {n} bytes)")

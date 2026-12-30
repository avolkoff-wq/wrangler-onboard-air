#!/usr/bin/env python3
"""Main unit + hand remote on one computer: back up the main unit, flash it, bind the remote, check the link.

  python3 bench/flash_and_bind.py            # all steps
  python3 bench/flash_and_bind.py --no-flash # only bind and check (both already on the right firmware)

Needs pyserial (PlatformIO's python has it) and esptool (PlatformIO's tool-esptool). Both DinMeters on USB. Which is
which comes from the USB command `id` (role=MAIN / role=REMOTE), never from the port name: ports swap on reconnect.
The remote must already run its firmware (firmware/remote); this script never writes the remote.

Steps:
  1. find both, print their MAC and version
  2. back up the main unit: the whole 8 MB flash and the NVS settings (0x9000, 0x5000) to ~/Projects/m5-stock-backup
  3. flash firmware/bin/wrangler_air.bin at 0x10000 (+ boot_app0): settings, presets and bonds stay
  4. on the main unit over USB: MENU > CONNECT > BLUETOOTH, BT ON if off, BIND REMOTE
  5. wait until the remote says bound=1 link=1, then check REMOTE SOUND from the main menu (off, then on again)
Nobody may turn the knobs meanwhile: the menu is driven by USB commands.
"""
import glob, os, subprocess, sys, time, datetime, pathlib
import serial

ROOT = pathlib.Path(__file__).resolve().parent.parent
ESPTOOL = os.path.expanduser("~/.platformio/packages/tool-esptool/esptool")
BOOT_APP0 = os.path.expanduser("~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin")
BACKUP = pathlib.Path.home() / "Projects/m5-stock-backup"

def say(*a): print(*a, flush=True)
def esptool(port, *args):
    r = subprocess.run([ESPTOOL, "--chip", "esp32s3", "-p", port, *args], capture_output=True, text=True)
    if r.returncode: say(r.stdout[-800:], r.stderr[-800:]); sys.exit(f"esptool {' '.join(args[:1])} failed on {port}")
    return r.stdout

class Dev:
    def __init__(self, port):
        self.port = port; self.p = serial.Serial(port, 115200, timeout=0.2); time.sleep(0.4); self.p.read(100000)
    def cmd(self, c, wait=0.3):
        self.p.read(100000); self.p.write((c + "\n").encode()); time.sleep(wait)
        return self.p.read(100000).decode(errors="replace")
    def close(self): self.p.close()

def find():
    main = remote = None
    for port in sorted(glob.glob("/dev/cu.usbmodem*")):
        try:
            d = Dev(port); t = d.cmd("id", 0.5); d.close()
        except Exception as e:
            say(f"{port}: {e}"); continue
        line = next((l for l in t.splitlines() if "role=" in l), t.strip()[:80])
        say(f"{port}: {line}")
        if "role=REMOTE" in t: remote = port
        elif "role=MAIN" in t or "unknown command" in t: main = port   # "unknown command": a main unit before 0.8.8
    return main, remote

def mac(port): return next(l.split()[-1] for l in esptool(port, "read-mac").splitlines() if l.startswith("MAC"))

def ui(d):
    t = d.cmd("ui", 0.3).splitlines()
    a = [l for l in t if l.startswith("UI,")][-1].split(","); b = [l for l in t if l.startswith("UI2,")]
    b = b[-1].split(",") if b else ["", "0", "-1"]
    return dict(scr=int(a[2]), pos=int(a[3]), menu=int(b[1]), grp=int(b[2]))

def to_pos(d, target):   # step until the menu cursor is there, checking each step
    for _ in range(30):
        x = ui(d)
        if x["pos"] == target: return
        d.cmd("right" if x["pos"] < target else "left", 0.25)
    sys.exit(f"cannot reach menu position {target}: {ui(d)}")

def home(d):
    for _ in range(6):
        if ui(d)["scr"] == 0: return
        d.cmd("hold", 0.6)

def menu_entry(d, group, item):   # from the main screen: the MENU card, the top level, a group, an entry; checked at each step
    # 30.12, bench: the menu reopens where it was left (inside a group), and blind steps pressed BT ON. Every step is
    # read back from `ui` (screen, group, position) before the next one; anything unexpected stops the script.
    home(d)
    for _ in range(14):
        if ui(d)["menu"]: break
        d.cmd("right", 0.15)
    d.cmd("press", 0.9); x = ui(d)
    if x["scr"] != 1: sys.exit(f"the menu did not open: {x}")
    if x["grp"] != -1:                     # inside a group: its last card is BACK
        for _ in range(15): d.cmd("right", 0.2)
        d.cmd("press", 0.9); x = ui(d)
        if x["grp"] != -1: sys.exit(f"not on the top level: {x}")
    to_pos(d, group); d.cmd("press", 0.9)
    if ui(d)["grp"] < 0: sys.exit(f"group {group} did not open: {ui(d)}")
    to_pos(d, item); d.cmd("press", 0.9)

def remote_status(r):   # link= is the remote's state number: 0 searching, 1 connecting, 2 linked
    t = r.cmd("status", 0.4)
    line = next((l for l in t.splitlines() if l.startswith("# REMOTE")), "")
    return dict(kv.split("=", 1) for kv in line[2:].split() if "=" in kv), line

def main():
    flash = "--no-flash" not in sys.argv
    m, r = find()
    if not m: sys.exit("no main unit on USB (id: role=MAIN)")
    if not r: sys.exit("no remote on USB (id: role=REMOTE)")
    mm, rm = mac(m), mac(r)
    say(f"main {m} MAC {mm}   remote {r} MAC {rm}")

    if flash:
        BACKUP.mkdir(parents=True, exist_ok=True)
        stamp = datetime.datetime.now().strftime("%Y%m%d_%H%M")
        tag = mm.replace(":", "")
        full, nvs = BACKUP / f"main_{tag}_{stamp}_8MB.bin", BACKUP / f"main_{tag}_{stamp}_nvs.bin"
        say(f"backup: {full.name} (about a minute)")
        esptool(m, "-b", "921600", "read-flash", "0", "0x800000", str(full))
        esptool(m, "-b", "921600", "read-flash", "0x9000", "0x5000", str(nvs))
        say(f"backup done; restore: esptool --chip esp32s3 -p <port> write-flash 0 {full}")
        app = ROOT / "firmware/bin/wrangler_air.bin"
        say(f"flash {app.name} at 0x10000")
        esptool(m, "-b", "921600", "write-flash", "0xe000", BOOT_APP0, "0x10000", str(app))
        time.sleep(7)
        m2, _ = find()
        m = m2 or m

    d, rr = Dev(m), Dev(r)
    say("main:", next((l for l in d.cmd("id", 0.5).splitlines() if "role=" in l), "?"))
    bt = next((l for l in d.cmd("status", 0.6).splitlines() if l.startswith("# BT")), "")
    say("main", bt)
    st, line = remote_status(rr)
    if st.get("bound") == "1" and st.get("link") == "2":
        say("already bound and linked:", line)
    else:
        menu_entry(d, 4, 0)                       # CONNECT > BLUETOOTH
        if ui(d)["scr"] != 15: sys.exit(f"not on the BLUETOOTH screen: {ui(d)}")
        if "# BT off" in bt: d.cmd("press", 1.2); say("BT switched on")
        d.cmd("right", 0.15); d.cmd("right", 0.15); d.cmd("press", 0.8)   # BIND REMOTE: the 60 s window
        say("BIND REMOTE open, waiting for the remote")
        t0 = time.time()
        while time.time() - t0 < 70:
            st, line = remote_status(rr)
            if st.get("bound") == "1" and st.get("link") == "2": break
            time.sleep(2)
        say("remote:", line)
        if not (st.get("bound") == "1" and st.get("link") == "2"): sys.exit("the remote did not bind: see its screen and the main unit's log")
        home(d)
    say("main", next((l for l in d.cmd("status", 0.6).splitlines() if l.startswith("# BT")), ""))

    # REMOTE SOUND from the main menu: SETUP (top 2) > REMOTE SOUND (5); the remote prints "# sound=N (main menu)"
    time.sleep(6)                                  # the remote reports its sound every 5 s: the main menu must know it
    for want in ("0", "1"):
        menu_entry(d, 2, 5); time.sleep(1.5)
        t = rr.p.read(100000).decode(errors="replace")
        ok = f"sound={want} (main menu)" in t
        say(f"REMOTE SOUND -> {want}: {'ok' if ok else 'NOT SEEN'}")
        home(d)
    say("done. REMOTE OFF (CONNECT > REMOTE OFF) is left to try by hand: it switches the remote off.")

if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Writes firmware/bin/manifest.txt for a release: the version and, per file, its size and SHA-256. The remote (CHECK
UPDATE, firmware/remote/wrangler_remote/rota.h) and the app (Versions) read it from
https://github.com/<repo>/releases/latest/download/manifest.txt, decide what is newer and check every download.

  version=1.1.0
  wrangler_air.bin <bytes> <sha256>
  wrangler_remote.bin <bytes> <sha256>
  wrangler_knob.bin <bytes> <sha256>
  WranglerAir.apk <bytes> <sha256>

Run after building all three (the version is the one number of docs/links.md, taken from config.h), then upload
manifest.txt with the other assets (AGENTS.md section 2).
"""
import hashlib, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
ver = re.search(r'#define FW_VERSION "([^"]+)"', (ROOT / "firmware/wrangler_air/config.h").read_text()).group(1)
files = [ROOT / "firmware/bin/wrangler_air.bin", ROOT / "firmware/bin/wrangler_remote.bin", ROOT / "firmware/bin/wrangler_knob.bin",
         ROOT / "android/bin/WranglerAir.apk"]   # wrangler_knob.bin: remote 2 (1.2.0)
lines = [f"version={ver}"]
for f in files:
    if not f.exists(): sys.exit(f"missing {f.relative_to(ROOT)}: build all three first")
    d = f.read_bytes()
    lines.append(f"{f.name} {len(d)} {hashlib.sha256(d).hexdigest()}")
out = ROOT / "firmware/bin/manifest.txt"
out.write_text("\n".join(lines) + "\n")
print(out.read_text(), end="")

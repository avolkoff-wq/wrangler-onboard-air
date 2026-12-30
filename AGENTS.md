# Rules for AI agents (Claude, Codex, Cursor, Copilot, any other)

This repository is **public**. Everything you commit is readable by anyone, forever,
even after it is deleted from a later commit. Follow these rules exactly.
If a rule blocks the task, stop and ask the owner. Do not work around it.

## 1. Never commit build outputs or binaries

- Do **not** `git add` anything under `firmware/bin/` or `android/bin/`, or any
  `*.bin`, `*.apk`, `*.aab`, `*.elf`, `*.hex`, `*.uf2`, `*.zip`. They are in `.gitignore`.
- Do **not** use `git add -f` to force them in.
- Build outputs live only on the local disk. Scripts such as `bench/bench_ota.py`
  still read `firmware/bin/wrangler_air.bin` locally, so build into that path as before.
- Ready-made binaries are published only as **GitHub Release assets** (see section 2).
- New large files that are not code (STL, PDF, video, big PNG/HTML renders over ~1 MB):
  ask the owner before committing.

## 2. Binary releases

One release per build of all three programs. Since 1.0.0 the main unit, the remote and the app carry one version
number (`FW_VERSION`, `RFW_VERSION`, `versionName`; `tools/check_links.py` enforces it). Tag = `v<number>`, title
"Wrangler Air <number>".

Assets always keep these exact names, so the links
`https://github.com/avolkoff-wq/wrangler-onboard-air/releases/latest/download/<name>`
in the READMEs keep working:

| Asset | What |
|---|---|
| `wrangler_air_full.bin` | bootloader + partitions + app, flash at 0x0 |
| `wrangler_air.bin` | app only, OTA / flash at 0x10000 |
| `WranglerAir.apk` | Android app, signed with the Mac debug key (build only on the Mac) |
| `wrangler_remote_full.bin` | the remote, bootloader + its own partitions (`partitions_remote.csv`) + app, flash at 0x0 |
| `wrangler_remote.bin` | the remote, app only, flash at 0x10000 or its own update |
| `wrangler_knob_full.bin` / `wrangler_knob.bin` | remote 2 (Waveshare ESP32-S3-Knob-Touch-LCD-1.8, `pio run -e knob`): full at 0x0 / app only |
| `manifest.txt` | `python3 tools/make_manifest.py` after building all three: version, size and SHA-256 of each file; the remote and the app update from it |

New version (commit and push the source first, then):

```
gh release create v1.0.0 --target main --title "Wrangler Air 1.0.0" \
  --notes "what changed" \
  firmware/bin/wrangler_air_full.bin firmware/bin/wrangler_air.bin firmware/bin/wrangler_remote_full.bin \
  firmware/bin/wrangler_remote.bin firmware/bin/wrangler_knob_full.bin firmware/bin/wrangler_knob.bin \
  android/bin/WranglerAir.apk firmware/bin/manifest.txt
```

A change in only one of the three still gets a new number for all three and a new release with all four assets
(the number names the build). Releases before 1.0.0 are kept, titled "Archive: ..." and marked pre-release.

Never delete or re-tag an existing release unless the owner asks.

## 3. Never commit secrets

- No Wi-Fi SSIDs/passwords, API keys, tokens, BLE PINs that are not defaults,
  keystores (`*.jks`, `*.keystore`, `debug.keystore`), `local.properties`, `.env`, `tools/.ble_args`.
- Put secrets in a gitignored local file and document only the *name* of the setting.
- GitHub secret scanning and push protection are on. If a push is rejected for a secret,
  **do not bypass it**. Remove the secret from the commit and tell the owner.
  If a secret has already been pushed, tell the owner at once: it must be rotated,
  deleting it from the code is not enough.

## 4. Git workflow

- Before committing, run `git status` and `git diff --staged` and check that every file is intended.
  Stage files by name. Do not use `git add -A` / `git add .` blindly.
- Small, focused commits with a message saying what and why.
- Never `git push --force`, never rewrite published history (`rebase`, `filter-repo`, `reset` on pushed
  commits), never delete branches or tags, unless the owner explicitly asks for that exact action.
- Pull before you start (`git pull --rebase`). The owner also commits from the Mac.
- If `git user.name` / `user.email` is not set, do not invent one; ask the owner or use the
  identity your tool provides.

## 5. Three programs, one system

The main unit (`firmware/wrangler_air`), the remote (`firmware/remote`) and the phone app (`android`) share a
Bluetooth protocol, some code and some copies. Before changing one of them read `docs/links.md`: it lists what the
change touches in the other two. `tools/check_links.py` checks it; it runs in the pre-commit hook
(`git config core.hooksPath .githooks` once per clone) and on GitHub on every push. Do not bypass it (`--no-verify`):
fix the other program, or say why not. Bumping a version means updating the "Current set" line in `docs/links.md`.

## 6. Docs

- Keep the existing language of each file (most docs are Russian, `docs/decisions.md` too).
- When a release changes how to flash or install, update `firmware/README.md` / `android/README.md`.

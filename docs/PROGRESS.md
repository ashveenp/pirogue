# Pirogue: progress

Last updated: 2026-12-11 (setup session).

## Setup: done

- Repository laid out: `base/` (fm1-base, pinned at 146c05c; bsp at eb01a61), `app/` (copy of the template), `docs/`, `scripts/`.
- Build tools installed: JieLi toolchain, three AC79 SDK files, Pillow, Emscripten 6.0.10. `scripts/cloud_setup.sh` repeats it on a fresh machine.
- `app/fm1.toml` and `app/app.h` set for PIROGUE: `id_prefix = "FM-1_73"`, `ble = false`, `ble_central = false`, `companion = true`, GPL-3.0-only, author Ashveen.
- `LICENSE` (GPL-3.0) and `LICENSING.md` added. Nothing is ported from Felucca yet.
- `CLAUDE.md` written.

## What works

- Firmware builds as Pirogue: `app/build/pirogue.fwsc`, 88,540 B of flash, 27,972 B of 98,304 B RAM, all build checks ok. Not installed anywhere.
- Host simulator builds. `basic.txt`, `companion.txt` and `screens.txt` all pass.
- Browser emulator builds and loads. Published to the `gh-pages` branch: https://ashveenp.github.io/pirogue/emu/ (works once Pages is switched on, see below).

## Test change made on purpose

- `app/tests/basic.txt` was adapted for Pirogue with Ashveen's agreement: it now expects the name PIROGUE, and the template's Bluetooth checks are removed because `ble = false`. All three test scripts pass.

## Next: milestone 1 (Skeleton)

The app renamed PIROGUE, every control wired to something visible, all screens drawn (unbuilt features say SOON), one analog voice playing from the keys.
Begin with a plan and wait for the go-ahead.

## Ashveen must do by hand

1. Switch on GitHub Pages (Settings, Pages, deploy from branch `gh-pages`, folder `/ (root)`), then open https://ashveenp.github.io/pirogue/emu/.
2. Paste `scripts/cloud_setup.sh` into the cloud environment's setup script, so new sessions start with the tools installed.
3. Keep `pkgman.jieliapp.com`, `jl-update.oss-cn-shenzhen.aliyuncs.com` and `gitee.com` in the environment's allowed domains.

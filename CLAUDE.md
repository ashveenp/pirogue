# Pirogue: instructions for every session

## What this is

Pirogue is firmware for the M-VAVE FM-1 synthesizer: a sequencer-first groovebox built around one sound, warm, detuned,
worn-out electronic music, where four global tape controls (WOW, FLUTTER, FILTER, SAT) move the whole mix from clean to a cassette found in a loft.
It has 8 tracks (5 drum tracks, 3 melodic) chained into songs, with the keys playing a lead line on top. Everything
is synthesized, and there are no samples.

`docs/SPEC.md` is the plan. `docs/PROGRESS.md` is the current state. Read both at the start of a session.

`docs/BOC_NOTES.md` holds the notes on the Boards of Canada sound that guide Pirogue's taste. Read it whenever a decision
about sound or style must be made: presets, kits, the tape controls, effects, default settings, scales and chords, demo patterns.

## Layout

- `base/`: fm1-base (github.com/charlesvestal/fm1-base), a git submodule pinned to one commit. Its own submodule is `base/bsp`.
- `app/`: Pirogue itself (started from `base/template/`): `app.c`, `app.h`, `fm1.toml`, `words.tsv`, `tests/`, `docs/` (screenshots in `img/`; `MANUAL.md` there is still the template's manual until milestone 11).
- `docs/`: `SPEC.md`, `PROGRESS.md`, `BOC_NOTES.md`, `MILESTONE3_TESTS.md` (the listening checklist for milestone 3).
- `scripts/`: `cloud_setup.sh` (installs the tools on a fresh machine), `publish_emulator.sh`.
- `LICENSE` (GPL-3.0), `LICENSING.md` (third-party and ported code).

## Build and test

Run from the repository root. `source ~/.pirogue_env` first in a fresh shell (it sets `JIELI_TOOLCHAIN`, `AC79_SDK` and
Emscripten). If the tools are missing, run `bash scripts/cloud_setup.sh`.

```bash
python3 base/tools/build.py app                # firmware: app/build/pirogue.fwsc (never installed by us)
python3 base/tools/build.py app --host         # host simulator: app/build/host/pirogue_host
for t in app/tests/*.txt; do app/build/host/pirogue_host $t app/build/host; done   # host tests; any "FAIL" line is a failure
python3 base/tools/build.py app --web          # browser emulator: app/build/emu/
./scripts/publish_emulator.sh                  # builds the emulator and pushes it to the gh-pages branch
```

The emulator is at https://ashveenp.github.io/pirogue/emu/ once GitHub Pages is on. Publish it at the end of every milestone.

## Rules

- Licence is GPL-3.0-only. Code ported from Felucca (github.com/hugelton/Felucca) keeps its original headers and is listed in `LICENSING.md`.
- Never edit files in `base/`. Update the submodule only when Ashveen asks.
- Never install anything on hardware. Development and checks happen in the host simulator and the browser emulator only.
- One milestone per session (see `docs/SPEC.md`, Milestones).
- Start every milestone with a plan and wait for Ashveen's go-ahead before writing code.
- The render must work on one core and on two (`plat_cpu2_set` can fail; `cpu2_fallback = true`).
- Projects are saved only on SAVE, never on knob turns. The one exception is the session-restore slot (SPEC, What is stored), written only when the sequencer is stopped and quiet, with every write checked.
- Follow the interface rules in `docs/SPEC.md` (Interface rules) on every screen and control.
- When a design decision is settled with Ashveen, write it into `docs/SPEC.md` straight away, then commit and push it. Do not leave a decision only in the conversation.
- `app/tests/basic.txt` was adapted once for Pirogue (name, no Bluetooth), with Ashveen's agreement.
- Do not edit the template's tests or code to make something pass without asking, unless the change follows directly from a Pirogue decision.
- Commit on the session's branch; push; do not open a pull request unless asked.

## Working with Ashveen

Ashveen is a beginner at programming and git. Explain in plain language and define each technical word the first time. Ask before
anything that is hard to undo. Describe sound changes in musical terms (darker, wobblier, rounder), not only in numbers.
At the end of every milestone, publish the emulator and ask Ashveen to listen to it, saying what to try and what to listen for.

## Saving quota

Do not read all of `base/`. Read only the files the task needs (start from `base/template/README.md` and
`base/README.md`'s tables; use search). Keep sessions short and focused on one milestone.

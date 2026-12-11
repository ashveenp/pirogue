# Pirogue: progress

Last updated: 2026-12-11 (milestone 1).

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

## Milestone 1 (Skeleton): done

The app is PIROGUE, every control does something visible, every screen is drawn, and the keys play one analog voice.

- **Voice:** four at once (a fifth takes the oldest). Two saw waves `DETUNE` apart (WAVE morphs them toward a triangle) plus a sub-octave sine, through a resonant two-pole low-pass filter that an envelope opens (FILTER ENV), an attack/decay/sustain/release envelope, portamento (slide between notes), vibrato, a per-voice pitch drift, and a stereo spread (each note has its own place). Four presets: TAPE KEYS (a pluck), WARM PAD (slow bloom, wide), SOFT BASS (sub octave, a little slide), DUST LEAD (resonant, gliding, wobbling).
- **AGE (first taste, the full tape stage is milestone 5):** it does five things now. The voices drift further apart; the whole mix wobbles together (a slow wow and a faster flutter); every note gets its own tuning error (up to 20 cents either way at 100); the filter darkens by up to 1.5 octaves; and the mix goes through a soft clip with a tape-like hiss that grows with AGE (none at 0, faint at 50, plain at 100). Measured in the host simulator: at 0 the pitch is steady and the silence is digital silence; at 100 repeated notes are out by up to 30 cents and a long note wanders about 70. The hiss is noise band-limited to roughly 300 Hz to 2 kHz (80% of its energy is below 2 kHz), and its level breathes slowly with the wow; its first version was differenced white noise, which was too bright. It is gated by the notes (silent when nothing plays, in within about 10 ms of a note, out in about a quarter of a second after the last voice ends, so it is gone about a second and a half after you let go). Its level follows AGE to the power 2.8, so the middle of the dial stays quiet. At the emulator's default volume it measures about -73 dB at AGE 25, -57 dB at 50, -47 dB at 75 and -40 dB at 100. The knob steps are 5 per detent on 0..100 values and 4 on 0..127 values (20 and 32 detents end to end). Before this the step was 1, so a few clicks of the emulator's wheel moved AGE by only a few units, which was the main reason it seemed to do nothing. The earlier drift was also about 40 times too small (the random walk was smoothed so much that its depth hardly showed).
- **Screens:** HOME, STEP, SOUND (EDIT, ENV, LFO), FX (SENDS, SETTINGS), GLOBAL (TIME, MORE, CPU), SCALE, SONG, SAVE, ARP. Screenshots of each are in `app/docs/img/`.
- **Controls as built:** SEQ toggles PLAY and STEP mode. HOME pressed twice opens SONG. SEL is the spec's SCL (scale). On HOME, SELECT picks the track and PRESET picks the pattern; on other screens SELECT turns the pages and PRESET changes the preset. In STEP mode the white keys toggle steps (hold one and turn K1 to K4 for note, velocity, probability, timing; editing a step switches it on), black keys 1 to 8 pick the track, 9, 10, 11 copy, paste, clear. PLAY starts a silent playhead that follows TEMPO. PLAY held and REC says TAPE STOP SOON. REC arms (a light, nothing records yet). ALGO says FM SOON. ARP says SOON.
- **Live now:** DETUNE, CUTOFF, WAVE, LEVEL, ATTACK, DECAY, SUSTAIN, RELEASE, DRIFT RATE, DRIFT DEPTH, PORTAMENTO, VIBRATO, FILTER ENV, RESONANCE, SUB, SPREAD (a fourth TONE page on SOUND), TEMPO (the playhead) and AGE. Everything else you can turn is stored and shown with an orange SOON.
- **Patterns:** 16 patterns of 8 tracks of 16 steps are held in memory (10 KB of RAM). They make no sound and are not saved until milestone 8.

### Which build is this?

HOME shows a build stamp at the top right, for example `M1.7 DEC11 15:53`: a revision I bump by hand, then the moment that build was compiled (UTC). The CPU page (GLOBAL, page 3) shows it larger. The compile time is used because fm1-base's own build fingerprint is not compiled into the browser build (it showed `0000` there). If the stamp in the emulator is not the one named in the latest message, the browser is showing a cached copy: hard-refresh (Ctrl+Shift+R, or Cmd+Shift+R on a Mac) or open the page in a private window. Note that every publish recompiles, so the time changes each time; the revision is what I name in messages, and the time is a check against it.

### What SAVE keeps for now

Only the octave and the MELODY track's preset, in the template's 8-byte settings record, so `companion.txt` is unchanged. The project (patterns, sounds, globals) needs new store objects and flash offsets, which come with milestone 8.

### Tests

- `app/tests/skeleton.txt` (new, 82 checks): every screen button, SELECT pages, all knobs on HOME and on parameter pages, track and pattern choice, transport and the tape stop gesture, STEP mode (steps, held-step editing, copy/paste/clear, keys silent), four-voice polyphony and the steal, level and headroom, OCT- + OCT+ held together.
- `app/tests/basic.txt`: three lines changed because of Pirogue decisions (PRESET on HOME is now the pattern, so `tap EDIT` first; the spoken screen text; ARP says SOON).
- `app/tests/screens.txt`: rewritten to take one picture of every screen; the three template names are kept.
- `companion.txt`: unchanged, passes.

### Build

Firmware builds, all checks ok: 102,944 B of flash, 40,788 B of 98,304 B RAM (up from 28 KB because of the patterns). `fm1.toml`'s `screenshot` path now points at `app/docs/img/screen-playing.png` (it was relative to the wrong folder).

## Milestone 2 (Sequencer and drums): built, waiting for Ashveen's ears

**The clock.** It counts samples inside the audio code, so the beat does not wobble with the screen. At 90 BPM a sixteenth note is 7350 samples. SWING delays every second step (58% means a pair of steps is split 58/42). Each step looks one step ahead, so a nudge (TIMING, plus or minus 50% of a step) can place a hit early or late. PROBABILITY is rolled once when the hit is scheduled. TIMING DRIFT (GLOBAL, MORE) adds a random lateness that grows with AGE, so a worn tape plays a little looser. A hit lands within one 32-sample chunk (0.7 ms) of its exact time.

**Track lengths.** SELECT on the STEP screen sets the selected track's length from 1 to 16. Tracks of different lengths drift against each other (polymeter). The cells past a track's length are dim on HOME and STEP.

**Pattern changes.** PRESET on HOME picks the pattern. While playing, the change waits for the next bar line (step 16).

**Transport.** PLAY starts from step 1 and stops cleanly (held song notes are released, keys you hold keep playing). The playhead on HOME and STEP is the real one, per track.

**The four drums** are small voices of my own, outside the six analog voices. They are tuned to be soft, dull and dusty: gentle attacks, sample-and-hold grit on the snare's noise, a two-pole drum bus filter at 5.2 kHz that closes to 2.8 kHz as AGE rises, and a soft clip. Each has TUNE, DECAY, TONE and LEVEL on the SOUND screen (EDIT button).

| Track | Sounds (K1 on a held step) | What it is |
| --- | --- | --- |
| KICK | DEEP, SHRT | a sine that sinks from about 100 Hz to 47 Hz, soft at the front |
| SNARE | FULL, GHST | gritty noise over a short low body; GHST is a quiet ghost note |
| HATS | CLSD, OPEN | dull metal and noise; a closed hit cuts an open one |
| PERC | RIM, CLAP, TOM, SHKR, BELL | five small sounds, one per step |

Measured in the host (peak in dBFS, time to fall 20 dB and 40 dB, brightness): kick deep -20.3, 750 ms, 1360 ms, 113 Hz; kick short -20.4, 320 ms, 570 ms; snare full -22.5, 180 ms, 490 ms, 3.8 kHz; snare ghost -28; closed hat -32, 41 ms, 115 ms, 4.4 kHz; open hat 136 ms, 415 ms; rim 46 ms; clap 160 ms; tom 355 ms; shaker -31; bell 620 ms, 1590 ms.

**Bass, chords and melody steps play** with their own presets, on the six analog voices (up from four). They can still steal voices from each other and from the keys. Chords play single notes until milestone 4.

**The starter beat** is in pattern 1: kick on 1, 8 and 11, snare on 5 and 13 (a little late), closed hats on the even steps with an open one on 16, a rim and a bell with probability, a C minor bass line, two pad notes and a sparse melody. Patterns are not saved until milestone 8, so reloading the emulator brings the starter beat back and loses your edits.

**What changed in the screens.** The STEP screen shows each track's length, drum sound names in the cells and on K1, and auditions a step when you switch it on or turn K1. SWING and TIMING DRIFT are live. The BROADCAST track still shows the melodic pages (milestone 7 gives it its own).

### Tests
`app/tests/sequencer.txt` (new) checks the clock with AGE at 0 so nothing is random: swing 58% and 50% gaps to within one chunk, the 4% nudge, a kick at 0% probability never playing, a 3-step hat track against 16-step ones (8 hits in 11 steps), a pattern change waiting for the bar line, the transport stopping, tails dying out, and peak level between -30 and -1 dBFS. `skeleton.txt` changed because of Pirogue decisions: it now selects an empty pattern before the STEP checks (pattern 1 holds the starter beat), the polyphony test uses six voices, and a step you switch on is auditioned. `basic.txt` and `companion.txt` are untouched in this milestone.

### Build
Firmware image 117,860 B, RAM .data+.bss 41,804 B of 98,304, pool 73,816 B of 344,064; all size and register checks pass. The host's render takes about 0.1% of real time (a host CPU number, not a device one).

### Known gaps
- Drum voices all render on the one core; the second core and CPU measurements belong to milestone 3.
- BROADCAST has no sound yet.
- The kit is called DUST, and PRESET on a drum track says so. More kits arrive in milestone 9.
- Playing hits are fired at 32-sample resolution, so two hits meant to be together can be up to 0.7 ms apart.

## Next: milestone 3 (FM engine, voice reserves, second core)

Begin with a plan and wait for the go-ahead.

## Ashveen must do by hand

1. Switch on GitHub Pages (Settings, Pages, deploy from branch `gh-pages`, folder `/ (root)`), then open https://ashveenp.github.io/pirogue/emu/.
2. Paste `scripts/cloud_setup.sh` into the cloud environment's setup script, so new sessions start with the tools installed.
3. Keep `pkgman.jieliapp.com`, `jl-update.oss-cn-shenzhen.aliyuncs.com` and `gitee.com` in the environment's allowed domains.

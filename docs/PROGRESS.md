# Pirogue: progress

Last updated: 2026-12-12 (milestone 3, revision 3.10).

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

## Milestone 2 (Sequencer and drums): done (Ashveen heard it and loved the starter beat and the DUST drums)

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

## Milestone 3 (FM engine, voice reserves, second core): built, waiting for Ashveen's ears

**The pool.** Eight melodic voices, each reserved for a track: BASS 1, CHORDS 4, MELODY 2, LIVE LEAD 1. A track takes a free voice of its own reserve, else the quietest one that is already letting go, else its oldest; it never touches another reserve. The keys (and MIDI in) are now the LIVE LEAD: one voice, the last key wins, and it plays the selected track's sound. Before this the keys shared six voices with the song and could cut it off. CHORDS still plays single notes (chord mode is milestone 4), but its four voices are reserved and tested.

**The FM engine is my own** (nothing ported from Felucca, so `LICENSING.md` is unchanged). Six operators; an operator is a sine wave, and the ones that are not carriers (the sounding ones) bend the phase of the carriers or of each other. There are 16 wirings (one tall stack, pairs, fans, a bank of six added sines and so on) and a feedback choice for each, which makes 32 algorithms. Each operator has a frequency ratio, a level and its own ring time, so a modulator can die away quickly while its carrier rings on. On the SOUND screen an FM track shows BRIGHTNESS (how hard the benders bend), METAL (pushes the benders off the harmonics: more bell), FEEDBACK, LEVEL; the same ENV and LFO pages as analog; and a TONE page of MOD DECAY, DARK (a one-pole low-pass, which AGE closes further), SUB and SPREAD. The per-voice drift, the per-note tuning error and AGE's wobble work on FM voices exactly as on analog ones. Four FM presets for now (the library is milestone 9): MUSIC BOX (preset 5), LOFT EP (6), SCHOOL BELL (7), ROUND BASS (8). They follow the four analog presets in the PRESET knob.

**ALGO knob.** One row of positions: ANALOG, then FM algorithm 1 to 32. Turning right from analog goes to the track's last FM preset; turning left below algorithm 1 goes back to the last analog preset. The track's engine, preset and algorithm are shown at the top right of the SOUND screen (for example `MELODY SCHOOL BELL FM3`).

**The second core.** The render is now two passes. The control pass (events, the clock, which voice gets which note and from which 32-sample chunk, the shared wobble) runs on the first core. The sound pass renders the drums and voices 0 to 3 on the first core, and voices 4 to 7 as a job on the second core, into a buffer of its own; the first core waits and adds the two. If the second core does not start or drops a job, the first core does the job itself (`cpu2_fallback = true`). The drums now start on their chunk from a short queue, the way voices do. A note that starts inside a block starts at its own chunk, so timing is as before (within 0.7 ms).

**One core.** On one core the pool is capped at six voices: BASS 1, CHORDS 3, MELODY 1, LIVE LEAD 1 (the 4th CHORDS and 2nd MELODY voices are not handed out). In the starter beat the pad's tails overlap the next bar's pad notes from the second bar on, so on one core the oldest pad tail is cut when a fourth is wanted. Everything else is the same.

**The CPU page** (GLOBAL, page 3) now has a CORES switch (2 or 1; for comparing, not saved) and shows the cores in use, the voices sounding and the render's load as a share of a block. In the emulator that load is the host computer's, not the unit's: the real load can only be measured on the unit, and nothing here is installed on hardware.

### What I checked
- Starter beat against a recording of the same 15 seconds from milestone 2: peak 3757 against 3773, level (rms) 1376 against 1368, brightness 0.048 against 0.046. The notes sit in different voice slots, so it is not bit for bit, but it is the same sound.
- FM notes measured in the host (F4, 349 Hz, AGE 50): MUSIC BOX has partials at 1, 3 and 5 times the note plus a few inharmonic ones from METAL, and falls 20 dB in about 0.9 s; SCHOOL BELL has its minor third (412 Hz) and rings for seconds; LOFT EP swells slightly as the bend dies (a property of FM, kept); ROUND BASS has its sub octave at 174 Hz.
- On the host, a full pool of FM voices takes about 1.5 times the render time of the same pool in analog (0.3% against 0.2% of real time, a host number).

### Tests
`app/tests/voices.txt` (new): the starter beat's output hash on two cores; a CHORDS flood holding at exactly four voices while BASS, the LEAD and everything else are untouched; the LEAD playing over the full song; FM preset loading; the ALGO knob; every one of the 32 algorithms sounding and none clipping. `app/tests/cores1.txt` (new): the same hash with one core (equal to the two-core one: the first 3.7 s of the starter beat are sample for sample the same), and CHORDS holding at three voices. `skeleton.txt`: two changes that follow from this milestone's decisions: ALGO is the engine now (it used to say FM SOON), and the keys are one voice (the six-voice polyphony check is gone). `screens.txt` takes two more pictures (the FM pages). `basic.txt`, `companion.txt` and `sequencer.txt` are untouched.

### Build
Firmware image 124,596 B, RAM .data+.bss 48,956 B of 98,304, pool 73,816 B of 344,064; all size and register checks pass, and "the second core" is listed among the built-in parts. `fm1.toml` gets `cpu2 = true` and `cpu2_fallback = true`.

### Known gaps
- Nothing here has run on a second core for real (the host runs the job inline), so the split's actual speed-up is unknown until someone measures on the unit.
- A voice that is stolen while it sounds starts its new note without a fade; the envelope carries on from where it was, so there is no click, but an FM note that was ringing out restarts its operators from the top.
- The keys are mono (spec: LIVE LEAD is mono). MIDI in plays the same single voice for now.
- BROADCAST has no sound yet; chord mode, scales and REC are milestone 4.

## Revision 3.1: AGE is replaced by four tape controls

Asked for by Ashveen after listening to M3.0. There is no AGE knob any more and no hiss.

- **The TAPE page** (GLOBAL, second of four: TIME, TAPE, MORE, CPU) has **WOW**, **FLUTTER**, **FILTER** and **SAT**, each 0 to 100, default 50, five to a click. WOW is the slow pitch wobble of the whole mix, and the per-voice drift and each note's own mistuning follow it. FLUTTER is the faster, smaller wobble (about 7 Hz). FILTER closes the voices' filters and the drum bus: higher is darker, like a worn tape. SAT is the soft clip of the mix.
- **Curves.** Each control keeps the curve it had inside the old AGE, so all four at 50 sounds like the old AGE 50 (measured on the starter beat: peak 3747 against 3757, level 1385 against 1376, brightness the same) without the hiss. Up to 60 nothing changes. Above 60 each control climbs half as fast, so 100 is where the old AGE 80 was: this is the answer to "above 80 is almost unusable".
- **What 100 does, each on its own (a held DUST LEAD note):** WOW 100 widens the pitch swing from about 11 to 27 cents standard deviation (the 11 is the preset's own vibrato), FLUTTER 100 adds about plus or minus 6 cents at 7 Hz (subtle by design, a shimmer), FILTER 100 takes the centre of the sound from 2.9 kHz to 1.5 kHz, SAT 100 is 4 dB louder and crumblier.
- **HOME:** K1 is TEMPO now (it was AGE). The big dial is gone, and the tape values are not shown on HOME at all (3.2): the track lanes got the room, taller and more spread out.
- **Moved:** TIMING DRIFT no longer depends on AGE; it is its own control, default 10 (the old default of 20 times AGE 50 gave the same feel). The FX SETTINGS page's first, unbuilt parameter is called DRUM CRUNCH now (it was TAPE).
- **Not changed:** the DUST drums (the drum bus filter follows FILTER with the same formula, so it sounds as before at the default). DRUM AGE is still a SOON parameter.
- **Tests:** `tape.txt` (new): the four knobs and their ends, no hiss (silence is exactly silent with everything at 100), a held note at the top of every control neither vanishes nor clips. Changes that follow from this decision: `skeleton.txt` (the boot defaults, GLO now has four pages, HOME K1 is tempo), `sequencer.txt` (it sets the four controls and timing drift to 0 so that nothing is random), `basic.txt` (the screen reader's HOME line says TEMPO 90 where it said AGE 50), `voices.txt` and `cores1.txt` (the CPU page is the fourth page, and the output hash changed because the hiss is gone; it is still the same on one core and two), `screens.txt` (a picture of the TAPE page).
- **Left for milestone 5:** a real tape stage (this is still the simple version), DRUM AGE live, perhaps dropouts as a fifth control.

## Revision 3.4: one round knob for every knob

Every parameter is now drawn as a round knob in the same style: a continuous thick arc over 270 degrees (from the bottom left, over the top, to the bottom right) with round ends, a dark track behind it, the filled part in teal and the number in the middle. K1 and K2 sit on top, K3 and K4 below, on every parameter page (sound pages of all tracks and the drums, FX, TAPE, SCALE, TIME, MORE, CPU). A choice of words (the scale page) puts the word under the name. Unbuilt parameters are dim with an orange SOON tag. A page that has no neighbours hides its tab bar. HOME has four small knobs of the same style (TEMPO, SWING, ECHO, REVERB) and no longer shows the tape values. The CPU page keeps its text to the right of the CORES knob. Only the drawing changed; all 8 test scripts pass and the firmware builds.

## Revision 3.5: a clean HOME

HOME no longer has knobs. Its eight lanes are taller, and it shows the tempo, the pattern, the build stamp and the selected track. Tempo and swing are on GLOBAL (TIME page). The echo and reverb sends are on FX (SENDS page, per melodic track, not built yet). The two global echo and reverb values that only HOME used are gone. Tests changed because of this decision: `skeleton.txt` (HOME knobs do nothing), `tape.txt` (HOME K1 check removed), `sequencer.txt` (swing is set on GLOBAL), `basic.txt` (the screen reader's HOME line is now TEMPO and PATTERN). All 8 scripts pass.

## Revision 3.6: six shapes instead of 32 algorithms

Measured first: rendering the same note on all 32 algorithms with each FM preset showed that the 16 odd/even feedback twins differ by about 0.3 dB (inaudible), and that the 16 wirings fall into four tight groups (1 to 4 dB inside a group, 10 to 25 dB between groups). The ALGO knob is now one row of six: EMBER (the analog engine, was ANALOG), then the FM shapes DEW (three pairs: tines), PEWTER (one tall stack: metal), HAZE (six carriers, one slow bender: smeared sines), RESIN (one carrier, five benders: thick) and MOIRE (two close carriers sharing benders: beating). Each shape has its own ratios, levels and ring times, so switching shape gives a finished instrument; the preset's macros (brightness, drift, envelope) stay. Moving to a shape other than the preset's own loads that shape's own sound, and the header then shows only the shape name. Two new FM presets, ATTIC CHOIR (HAZE) and TWO RADIOS (MOIRE), so every shape has a preset: PRESET now has 10 positions. SCHOOL BELL and ROUND BASS moved to PEWTER and RESIN and were re-voiced to stay close to their old spectra (SCHOOL BELL keeps its minor third at about 418 Hz; ROUND BASS keeps its sub and fundamental, a little brighter and buzzier). MUSIC BOX and LOFT EP are unchanged. Tests changed because of this decision: `voices.txt` (shapes, and every FM preset sounds), `skeleton.txt` (the ALGO row), and the expect hook `alg` became `shape`. The starter beat is bit-identical to before. All 8 scripts pass and the firmware builds.

## Revision 3.7: families, five presets each, TONE on SEL, SCALE on GLO

Sound selection is now two steps. ALGO picks the family (EMBER, DEW, PEWTER, HAZE, RESIN, MOIRE); PRESET steps through the five presets of that family only and stops at both ends. Each track remembers the last preset it used in each family, so turning ALGO away and back returns to it (no more unnamed hybrids). The sound pages show a selector bar (family with arrows, preset name, five dots) and the track name. There are 30 presets (all temporary except the original ones, to be replaced in milestone 9): EMBER TAPE KEYS, WARM PAD, SOFT BASS, DUST LEAD, HOLLOW FIFTHS; DEW MUSIC BOX, LOFT EP, WIND-UP, PORCH LIGHT, SUNDAY SCHOOL; PEWTER SCHOOL BELL, TIN CAN, RADIATOR, FOG BELL, LEVEL CROSSING; HAZE ATTIC CHOIR, PILOT LIGHT, HYMN BOOK, WET GLASS, SLOW VHS; RESIN ROUND BASS, TAR, FLY IN THE LAMP, WAX LEAD, KNOCKING PIPE; MOIRE TWO RADIOS, SLOW TIDE, DOUBLE VISION, REED PAIR, SEASICK PAD. Each family has one wiring; a preset has its own operator ratios, levels and ring times. Measured: every preset peaks between -21 and -25 dBFS, and the ones that first had slow sub-audio rumble (modulator ratios near the carrier's) were re-tuned.

Design principle added: never more than four pages on a screen, and pages follow the order of the buttons. SOUND pages are EDIT, TONE (the SEL button), ENV, LFO. GLO has TIME (tempo, swing, DRUM AGE, timing drift), TAPE, SCALE (moved here from its own screen; still SOON) and SYSTEM (MIDI channel, clock, cores, and the load text). The old MORE and CPU pages are gone. Tests changed because of these decisions: `voices.txt` (families, PRESET inside a family, every one of the 30 presets sounds), `skeleton.txt` (buttons and pages), `sequencer.txt` (timing drift is on TIME), `cores1.txt` and `voices.txt` (CORES is K3 on SYSTEM), `screens.txt`. The starter beat is bit-identical. All 8 scripts pass and the firmware builds.

## Revision 3.8: three more patterns

Patterns 2, 3 and 4 hold music now (pattern 5 on is empty). A track's sound belongs to the track, not the pattern, so the table says which sounds each pattern was written for. Pattern 1 (the starter beat) is unchanged.

| Pattern | Idea | MELODY | CHORDS | BASS |
| --- | --- | --- | --- | --- |
| 2 | Bells and fifths, C minor, ten-note melody over the whole bar | MUSIC BOX (DEW) | ATTIC CHOIR (HAZE) | ROUND BASS (RESIN) |
| 3 | Sus chords (G sus4 then F sus2) and the 4-3-1 shape; the melody is 15 steps long and slides against the bar | DUST LEAD (EMBER) | WARM PAD (EMBER) | SOFT BASS (EMBER) |
| 4 | Slow fifths and sixths (D, C), a seven-note bell riff, sparse drums | SCHOOL BELL (PEWTER) | TWO RADIOS (MOIRE) | TAR (RESIN) |

Tests that wanted an empty pattern now use pattern 5. Build stamp M3.8.

## Revision 3.9: the interface for the new design (docs and screens only, no new sound)

The plan changed after Ashveen's review, and the screens now show it. What moved:

- **Eight tracks:** KICK, SNARE, HATS, PERC1, PERC2, BASS, CHORDS, LEAD (MELODY was renamed LEAD, BROADCAST is gone, PERC is split). Drum voices are 5. PERC1: RIM, CLAP, TOM LO, SHKR, TOM HI. PERC2: BELL, STATIC, WHISTLE, BEEP, DROPOUT. The old sounds keep their numbers, so patterns 1 to 4 are as before, except that their bell hits moved to PERC2. TOM HI is the tom a fifth and a bit higher. STATIC, WHISTLE, BEEP and DROPOUT are silent until milestone 4.
- **Starter beat:** unchanged to the sample (the output hash is the same).
- **DRUM AGE is gone.** TIME has three knobs (TEMPO, SWING, TIMING DRIFT); TIMING DRIFT is now K3.
- **FX has a third page, PUNCH-IN**, with TAPE STOP (SOON).
- **STEP screen:** a melodic track with nothing held shows GATE (K1, SOON) and, on CHORDS, "chord of a step" (SOON).
- **Not changed (milestone 5):** the voice pool still gives the lead track 2 voices and the one-core cap is still 6.
- **Tests:** track numbers shifted in `skeleton`, `voices`, `cores1`, `screens`, `sequencer` and `basic`; a new `tracks.txt` covers PERC1, PERC2, GATE, TIME and PUNCH-IN. Docs: SPEC 0.4, new milestone list, CLAUDE.md, BOC_NOTES. Build stamp M3.9.

The three demo patterns (revision 3.8) now use the new track order. Suggested sounds: BASS = track 6, CHORDS = 7, LEAD = 8.

## Revision 3.10: the interface follows SPEC 0.6 (no new sound)

Asked for by Ashveen before he had heard M3.9: rebuild the interface to the rules settled in the Skiff talk. Interface and sequencer only; the output hash of the starter beat is unchanged (523034701, on two cores and on one), so M3.9 and M3.10 sound the same.

- **Undo.** SAVE held for half a second undoes the last edit, up to six in a row; a tap of SAVE still saves (now on release). It covers toggling a step, a held step's knob turns, paste, clear and track length, and holding a step and turning its knobs is one level, as is a run of length turns. Before an edit the one track it changes is copied (about 100 bytes), so six levels cost under 1 KB. There is no redo, and the history is not saved. An undo from another pattern says where ("UNDO P5 KICK"); with nothing left it says "NOTHING TO UNDO".
- **SELECT picks tracks on the STEP screen, and the length is K2.** With no step held, K1 is GATE (still SOON) on melodic tracks and K2 sets the track's length on every track.
- **The PLAY or STEP mark** stays in the top right while a message is showing (it used to be covered). Long messages shrink to fit beside it.
- **Step conditions.** On a held step the probability knob (K3) goes from 100 % down to 0 % and then on through 1:2, 2:2, 1:4, 2:4, 3:4 and 4:4. A conditional step says so on its cell and in the held panel ("CONDITION 1:2"). A track's pass number is the steps played so far divided by its length. A step has a probability or a condition, never both.
- **Messages:** a failed save now says "COULD NOT SAVE, PRESS SAVE AGAIN". `words.tsv` has the new screen text.
- **Tests:** `interface.txt` (new, 94 checks): SELECT and K2, every kind of undo and its depth, the six-level limit, tap against hold of SAVE, the knob's whole range including a fast spin, and conditions in the clock over five bars (3, 5, 7, 10 and 13 hits). `sequencer.txt` changed in one place because of this decision: the length is set with K2, not SELECT. All ten scripts pass.
- **Build:** M3.10; image 126,476 B, RAM .data+.bss 51,764 B of 98,304 B (steps grew by one byte each, undo adds under 1 KB), all checks ok.
- **Not built, still to come:** mutes and the PLAY-held panic (milestone 5), session restore, the format version and the can't-undo dialogs (milestone 10), the help overlay (11). The half-second hold is a guess to be judged by thumb.

## Notes from the M-VAVE forum (V16 release notes, read 12 December 2026)

Nothing forces a change. Taken into the plan: the PLAY-held panic and real-time erase (milestone 5), CC7 relative to MASTER and careful flash saves (milestone 9). Also worth knowing: stock V16 runs 20 FM voices across 8 parts, so our caps (6 or 7 voices, 5 drums) are probably cautious, but nothing is measured; users report clicks on fast-attack FM sounds (watch MUSIC BOX and LOFT EP when notes overlap), and several ask for patterns that remember their sounds (not built).

## Milestone 3 is not signed off yet

Ashveen is still testing build M3.9 (families, presets, voice reserves, one core versus two, the four tape controls, patterns 1 to 4, the eight-track screens). Fix what he finds before starting milestone 4. The checklist is `docs/MILESTONE3_TESTS.md`. The design talk he wanted first took place on 12 December 2026 (see below).

## Design talk, 12 December 2026: ideas taken from Skiff

Ashveen and I went through Skiff's manual and design notes (github.com/illuminus5/skiff) and settled 16 points. Docs only, no code changed. Everything is written into SPEC.md (new Interface rules section, the controls table, sequencing, effects, what is stored, decisions, milestones) and CLAUDE.md's save rule was reworded.

Where each lands: milestone 4 gets the snare's FLAM variant. Milestone 5 gets TAKE (notes only) and track mutes (PLAY held + black key, at the bar line), and may be split in two when planned. A new milestone 5b gets undo (six levels, SAVE held), the PLAY or STEP mark on every screen, SELECT picking tracks (track length moves to a knob) and step conditions on the probability knob (all built in revision 3.10, below). Milestone 9 gets the WOW and FILTER throws and DUB. Milestone 10 gets the session-restore slot, a format version on everything stored, song end LOOP or ONCE with REST, and the can't-undo dialogs. Milestone 11 gets the HOME-held help overlay. Rules that apply from now on: messages name the way out, and colour or lights are never the only signal.

Housekeeping, 12 December 2026: SPEC 0.6 and CLAUDE.md were checked against the build and brought up to date (AGE wording, the claim that EMBER and the drums were ported from Felucca, preset counts, stale page and milestone references).

## Next: milestone 4 (Drums)

Begin with a plan and wait for the go-ahead: PERC2's four noise snippets (static, whistle, beep, dropout) and anything else the five drum tracks need. Then 5 (chords, note length, live lead), 6 (patterns keep their sounds), 7 (arpeggiator), 8 (tape, small), 9 (effects with punch-in FX), 10 (storage and songs), 11 (content).

## Ashveen must do by hand

1. Switch on GitHub Pages (Settings, Pages, deploy from branch `gh-pages`, folder `/ (root)`), then open https://ashveenp.github.io/pirogue/emu/.
2. Paste `scripts/cloud_setup.sh` into the cloud environment's setup script, so new sessions start with the tools installed.
3. Keep `pkgman.jieliapp.com`, `jl-update.oss-cn-shenzhen.aliyuncs.com` and `gitee.com` in the environment's allowed domains.

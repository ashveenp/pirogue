# PIROGUE: specification (draft 0.3)

## What it is

Pirogue is a sequencer-first groovebox for the M-VAVE FM-1, built around one sound: warm, slightly detuned,
worn-out electronic music in the spirit of late-90s Scottish downtempo, the sound of educational films played from
a tired projector. You program patterns on 8 tracks (4 drums, 3 melodic, 1 texture) and chain them into songs. While
a song plays, the keys can play a lead line on top. Degradation is the instrument's resting state, not an effect: four
global tape controls (WOW, FLUTTER, FILTER, SAT) move the whole mix from a clean recording to a cassette found in a loft. Everything is
synthesized; there are no samples in v1.

## Platform and licence

- Built on fm1-base (github.com/charlesvestal/fm1-base, MPL-2.0), included as a git submodule in `base/` and pinned
  to one commit. The app lives in `app/`, started from a copy of `base/template/`.
- The app's licence is **GPL-3.0-only** (`licence = "GPL-3.0-only"` in `app/fm1.toml`), so it may port code from
  Felucca (github.com/hugelton/Felucca, GPL-3.0-only): its FM, analog, drum, sequencer and effect code. Ported files
  keep their copyright headers; LICENSING.md lists them. fm1-base's own files stay MPL-2.0.
- Name on the screen and in `fm1.toml`: `PIROGUE`. Its own `id_prefix` (not the template's `FM-1_11`).
- No Bluetooth, no WiFi, no SD card (`ble = false`): the build then needs none of JieLi's closed libraries.
- Development and verification happen in the host simulator and the browser emulator only. **Pirogue is not
  installed on hardware in v1.**

## Design principles

1. **Nothing is perfectly in tune or on time.** Every melodic voice drifts in pitch on its own slow random walk, and
   steps can sit slightly off the grid. Regular LFOs sound like a chorus pedal; random walks sound like tape.
2. **The tape controls tie everything together.** Four global controls on the GLO page (WOW, FLUTTER, FILTER, SAT) set how worn the whole instrument sounds. There is no single AGE knob and no hiss.
3. **Slow, dark and round by default.** Default tempo 90 BPM with swing, filters half closed, reverb long and dark.
   A new project should sound right before anything is changed.
4. **Sequencer first, live lead second.** Programming patterns is the main way to work. A live lead over playback is
   supported and never steals voices from the song.
5. **The CPU budget is the hard limit.** Sized so the render fits comfortably on two cores and still works on one.

## Tracks

| # | Track | Engine | Voices | Notes |
| --- | --- | --- | --- | --- |
| 1 | KICK | drum voice | 1 | long, soft, low |
| 2 | SNARE | drum voice | 1 | mostly filtered noise, lots of room |
| 3 | HATS | drum voice | 1 | closed and open share the voice (open cut by closed) |
| 4 | PERC | drum voice | 1 | rim, clap, tom, shaker, bell (per-step choice) |
| 5 | BASS | FM or analog | mono | from the shared pool, never stolen |
| 6 | CHORDS | FM or analog | up to 4 | chord mode: one step = one voiced chord |
| 7 | MELODY | FM or analog | up to 2 | bells, keys, leads |
| 8 | BROADCAST | texture generator | 1 | synthesized found sound (see below) |
| L | LIVE LEAD | the selected track's | mono | the keys play the selected track's sound over playback (see below) |

Melodic voices come from one pool of **8**: BASS 1, CHORDS 4, MELODY 2, LIVE LEAD 1. Each track has a fixed reserve,
so no track steals from another. Drums and BROADCAST use their own light voices outside the pool.

**The LIVE LEAD** has no sound of its own: the keys play the sound of whichever track is selected. On BASS, CHORDS
or MELODY they play that track's preset, single notes, on the LIVE LEAD's reserved voice, so playing never cuts off
the song. On a drum track the keys play that drum (pitched across the keyboard). On BROADCAST they play its current
texture. REC records into the selected track.

## Sound

### Engines

- **FM (6 operators, five shapes)**, written for Pirogue: bells, music boxes, mallets, electric pianos, round
  basses, glassy leads. The shapes are DEW (small sweet tines), PEWTER (dull metal), HAZE (smeared sines), RESIN (thick, buzzy)
  and MOIRE (two voices beating).
- **Analog (oscillators, filter, envelopes), called EMBER**, ported from Felucca: detuned pads (two saw/pulse oscillators, low-pass
  filter, slow envelopes), thin monophonic leads with portamento, soft basses.
- **Drums**, ported from Felucca's drum voices, tuned for soft, dull, heavy sounds.
- **BROADCAST:** a small generator: test tones (sines at fixed frequencies), shortwave whistles (slowly swept sines
  with noise), radio static (filtered noise with crackle), numbers-station beeps, a detuned music-box arpeggio. Each
  step picks a texture and a pitch.

### Per-voice drift

Every melodic voice has its own pitch random walk: rate 0..100, depth 0..50 cents, scaled by WOW. Notes in a chord
drift apart and back. The drift continues across notes so a held pad never settles.

### Track sound parameters (per melodic track)

Engine and preset; for analog: oscillator mix, detune, filter cutoff and resonance, filter envelope amount, amp
attack / decay / sustain / release, portamento; for FM: shape, the preset's operator levels exposed as two
macros (BRIGHTNESS, METAL), amp envelope. Shared: drift depth, chorus send, echo send, reverb send, pan, level.
Exact ranges are for the code to fix; every parameter maps to 0..127 for MIDI CC.

### Effects

| Effect | Where | Cost note |
| --- | --- | --- |
| Tape | instrument bus (melodic tracks, LIVE LEAD, BROADCAST, effect returns), always on | wow and flutter (pitch wobble of the whole mix), saturation, a darkening low-pass; driven by the four tape controls. Occasional dropouts are a candidate fifth control |
| Drum tape | drum bus, always on | the same stage, lighter: DRUM AGE is the fraction of the tape controls the drums get (not live yet; for now the drum bus follows FILTER in full) |
| Drum crunch | drum bus | sample-rate and bit reduction, compression, low-pass; amount per kit |
| Chorus | send | Juno-style, two modulated short delays |
| Echo | send | mono, at half sample rate, each repeat darker and more worn; up to about 1 s (about 44 KB) |
| Reverb | send | long and dark, feedback-delay network at reduced rate; the most expensive effect |
| Reverse | echo mode | the echo buffer played backwards for reversed swells |

### The tape controls (GLO page, TAPE)

Four controls, each 0..100, all global, all defaulting to 50. They replace the single AGE control of the first draft (and
the hiss): that one control did too many things at once, and its top was almost unusable.

| Control | What it does |
| --- | --- |
| WOW | the whole mix wobbles slowly in pitch, like a tape that has been stretched; each voice also drifts further from the others and each note is a little more out of tune (up to 20 cents) |
| FLUTTER | a faster, smaller pitch wobble (about 7 Hz, up to 6 cents) |
| FILTER | the voices' filters and the drum bus close: higher means more of the top is rolled off, as on a worn tape |
| SAT | the mix is pushed into a soft clip: warmer, then crumblier |

Each control keeps its own curve. Up to 60 the value is used as it is; above 60 it climbs half as fast, so 100 sounds like
what the old AGE 80 did. At 0 the four are clean, in tune and full bandwidth. TIMING DRIFT (MORE page) is a plain control of
its own and no longer depends on them. **DRUM AGE** (0..100 %, default 30 %) stays in the spec as the fraction of the four
controls the drums get; it is not live yet (the drum bus follows FILTER in full, as the DUST kit was tuned that way).
Drum crunch (the sampler character) is separate and set per kit.

### Sound library (v1 content)

- About 32 melodic presets in five families: PADS, LEADS, BELLS, KEYS, BASS.
- 4 drum kits, each a full set of drum voice settings plus its crunch amount. Working names: DUST, BASEMENT,
  CASSETTE, SCHOOLROOM.
- 8 BROADCAST textures.

Preset and kit names are original. No track titles or album names from any artist.

## Sequencing and time

- 8 tracks, 16 steps per pattern, each track with its own length (1..16) for polymeter.
- Per step: on/off, note (melodic tracks), chord type (CHORDS: minor 7, minor 9, major 7, major 9, sus2, sus4, add9,
  power), velocity, probability (0..100 %), micro-timing (-50..+50 % of a step), and for drums the sound variant.
- 16 patterns per project; a song is a chain of up to 64 pattern entries with repeat counts.
- Tempo 40..160 BPM, default 90. Swing 50..75 %, default 58 %. Global timing drift 0..100 (default 10).
- Scale setting (root and scale) for the keys and for note entry; MELODY and BASS can follow it.
- Live recording (REC): notes played on the keys go into the selected melodic track, quantized to steps with
  micro-timing kept.
- Clock: sample-counting in the render. MIDI clock in (follow) and out.
- Tape stop: a gesture that slows the whole mix to a halt over about a second, then stops the transport.

## Controls

Two modes: PLAY (keys play) and STEP (keys edit steps). SEQ toggles between them.

| Control | PLAY mode | STEP mode |
| --- | --- | --- |
| 27 keys | play the selected track's sound (LIVE LEAD) | white keys: steps 1..16 on/off; hold a step + turn knobs: edit that step |
| Black keys | play notes | first 8: select track 1..8; last 3: copy, paste, clear |
| OCT− / OCT+ | octave of the keys | octave for note entry |
| OCT− + OCT+ held | left to fm1-base's reserved gestures | same |
| PLAY | start / stop transport | same |
| PLAY held + REC | tape stop | same |
| REC | arm live recording to the selected track | same |
| SEQ | to STEP mode | to PLAY mode |
| HOME | home screen | home screen |
| EDIT | the selected track's sound, first page (macros and level) | step edit page for the held step |
| SEL | the TONE page of the selected track's sound (the second page) | same |
| ENV / LFO | envelope / drift and modulation of the selected track (the third and fourth pages) | same |
| FX | effect sends and effect settings | same |
| ARP | arpeggiator on the selected melodic track | same |
| GLO | global: TIME (tempo, swing, DRUM AGE, timing drift), TAPE, SCALE (root, scale, follow, chord types), SYSTEM (MIDI, clock, cores, load) | same |
| SAVE | save the project (confirm screen) | same |
| SELECT | page / parameter group | same |
| ALGORITHM | the family: one row, EMBER (analog), then the FM shapes DEW, PEWTER, HAZE, RESIN, MOIRE; a track returns to the preset it last used in that family | same |
| PRESETS | the five presets of the current family; on HOME: pattern | same |
| KNOB 1..4 | the current page's parameters (HOME has no knobs; tempo and swing are on GLO, sends on FX) | per-step values while a step is held |
| MASTER | volume (platform) | same |

Key velocity and pressure (`APP_TOUCH`) are used for the LIVE LEAD and for REC.

## Screens

All 240 × 240, dark background, a faded 70s palette (warm browns, mustard, dusty teal, faded orange), soft text.

- **HOME:** PIROGUE, transport state, tempo, current pattern and song position, 8 track lanes as small step rows
  with the playhead. Nothing else: no knobs on HOME.
- **STEP:** the selected track's 16 steps large, with note or chord labels and probability shown as dimming; the
  held step's values when editing.
- **TRACK SOUND (EDIT / SEL / ENV / LFO):** four pages in the order of the buttons (EDIT, TONE, ENV, LFO), four knobs each, and above them a selector bar: family (ALGORITHM) with arrows, preset (PRESETS) and five dots for its place among the five.
- **FX:** sends and the settings of tape, chorus, echo, reverb, drum crunch.
- **GLO:** four pages: TIME, TAPE (wow, flutter, filter, sat), SCALE, SYSTEM (MIDI channel, clock, cores, and the render load).
- **Design principle:** never more than four pages on a screen, and pages follow the order of the buttons that open them.
- **SONG:** the pattern chain, editable.
- **SAVE / LOAD:** project slots.
- **CPU:** the measured render load, reachable from GLO, for development.

The screen reader's words (`words.tsv`) are kept up to date with the screens.

## What is stored

- Projects: 16 patterns, the song chain, the 8 tracks' sounds, global settings, as store objects (`APP_STORE_MAP`).
  v1 offers 4 project slots.
- Settings: last project, MIDI settings.
- Projects are listed in `APP_FILE_OBJS`, so the companion page can back them up to a computer and restore them.
- Built-in presets, kits and textures are generated tables in flash, not store objects.
- Saving only on SAVE, never on knob turns.

## MIDI

- In (USB and TRS): notes to the selected track (as the keys) on one channel, to tracks on per-track channels (off by default); CC to
  track parameters and the tape controls; clock and start / stop.
- Out (USB): clock and start / stop; optionally the LIVE LEAD's notes.

## Budgets

- The template build on this platform (no Bluetooth) uses about 89 KB of flash, 28 KB of 96 KB RAM and 74 KB of
  336 KB pool: the room for Pirogue is large.
- Second core on (`cpu2 = true`, `cpu2_fallback = true`): the melodic voices are split between the two cores,
  effects on the first. The render must still work on one core (`plat_cpu2_set` failing), with fewer voices.
- Melodic pool of 8 voices at once, drums and BROADCAST outside it.
- If over budget: reverb quality drops first, then CHORDS goes to 3 voices.
- Real load can only be measured on the unit. Until then: the build's size and RAM checks, the host simulator's
  render timing, and listening in the emulator for dropouts.

## Testing

- Host simulator scripts in `app/tests/` (fm1-base's format, as `base/template/tests/basic.txt`): every control on
  the controls table, every screen, saving across a power cycle, MIDI in and out, the sound.
- Screenshots of every screen for the manual (`tests/screens.txt`).
- The browser emulator (`tools/build.py app --web`) published to the repository's GitHub Pages after each
  milestone. This is where every listening test happens.

## Decisions taken

- 16 steps per pattern in v1.
- The LIVE LEAD plays the selected track's sound.
- Drums get a fraction of the tape controls (DRUM AGE, default 30 %; not live yet).
- AGE is decomposed into four controls on a TAPE page (WOW, FLUTTER, FILTER, SAT); no master AGE knob, no hiss (decided with Ashveen, milestone 3.1).
- Testing in the browser emulator only, no `.rfm1` build in v1.
- The FM engine is written for Pirogue, not ported from Felucca: six operators, five named shapes (revision 3.6: measured, the 32 algorithms were only about 5 different sounds), each a wiring plus its own ratios, levels and ring times; FEEDBACK is a single knob.
- On one core the melodic pool is capped at six voices (BASS 1, CHORDS 3, MELODY 1, LIVE LEAD 1).
- A stolen voice is not faded; the envelope carries on, so there is no click.

## Out of scope for v1

- Bring-your-own samples. Planned for v2, over USB with the companion services (no hardware mod), possibly the SD
  card later. BROADCAST is designed as the track that will play them.
- Bluetooth, WiFi, the SD card, audio input (the FM-1 has none), the `.rfm1` build for host apps.
- Installing on hardware, release signing, firmware hub listing.

## Milestones

Each milestone ends with the host tests passing, the emulator published, and docs/PROGRESS.md updated.

1. **Skeleton:** the app renamed PIROGUE, every control wired to something visible, all screens drawn (unbuilt
   features say SOON), one analog voice playing from the keys.
2. **Sequencer and drums:** the clock, 8 tracks, step entry, transport, swing, micro-timing, probability, patterns;
   the four drum voices and one kit.
3. **Melodic engines:** analog and FM with the 8-voice pool and per-track reserves, per-voice drift; the second core.
4. **Chords and the live lead:** chord mode on CHORDS, scales, the LIVE LEAD over playback, REC.
5. **Tape:** the master tape stage behind the four tape controls (the controls and their basic effect exist since 3.1), DRUM AGE live, dropouts if wanted.
6. **Effects:** drum crunch, chorus, echo (with reverse), reverb.
7. **BROADCAST:** the texture generator and its 8 textures.
8. **Storage and songs:** projects, the song chain, MIDI in and clock, companion backup.
9. **Content:** the presets, the 4 kits, a demo project, the manual.

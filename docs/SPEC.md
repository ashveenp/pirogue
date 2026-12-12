# PIROGUE: specification (draft 0.6)

## What it is

Pirogue is a sequencer-first groovebox for the M-VAVE FM-1, built around one sound: warm, slightly detuned,
worn-out electronic music in the spirit of late-90s Scottish downtempo, the sound of educational films played from
a tired projector. You program patterns on 8 tracks (5 drum tracks, 3 melodic) and chain them into songs. While
a song plays, the keys can play a lead line on top. Degradation is the instrument's resting state, not an effect: four
global tape controls (WOW, FLUTTER, FILTER, SAT) move the whole mix from a clean recording to a cassette found in a loft. Everything is
synthesized.

## Platform and licence

- Built on fm1-base (github.com/charlesvestal/fm1-base, MPL-2.0), included as a git submodule in `base/` and pinned
  to one commit. The app lives in `app/`, started from a copy of `base/template/`.
- The app's licence is **GPL-3.0-only** (`licence = "GPL-3.0-only"` in `app/fm1.toml`), so it may port code from
  Felucca (github.com/hugelton/Felucca, GPL-3.0-only): its FM, analog, drum, sequencer and effect code. Ported files
  keep their copyright headers; LICENSING.md lists them. So far nothing is ported: the FM, analog and drum voices are all written for Pirogue. fm1-base's own files stay MPL-2.0.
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

## Interface rules

Settled with Ashveen on 12 December 2026, after reading the manual and design notes of Skiff (github.com/illuminus5/skiff,
another firmware for the FM-1). We borrow ideas, not code. Every screen and every control follows these rules, and each
rule carries its reason.

1. An action that undo can reverse happens at once, with no dialog. An action that cannot be reversed (saving over a
   project, loading over unsaved work, clearing a whole pattern or the song, resetting settings) opens a dialog in plain
   words that says what will be lost, and its default answer is CANCEL. Reason: a dialog on every small clear gets in the
   way of playing, and a double tap by accident must never destroy work.
2. Undo is six levels deep, on SAVE held (a tap of SAVE still opens the save confirmation). It covers step edits, copy,
   paste, clear, and track length. It does not cover sound knobs, tempo or the tape controls, which are easy to turn back
   by ear. Each level keeps only the one track that changed, so it costs almost no memory. The history is lost at
   power-off. One gesture is one level: holding a step key and turning its knobs counts once, and so does a run of length
   turns. Each hold of SAVE (about half a second) undoes one level. There is no redo in v1.
3. Each encoder (the endless dials) means one kind of thing everywhere. ALGORITHM is the family of sound. PRESETS is what
   is inside the current thing: the preset on a parameter screen, the pattern on HOME. SELECT moves along the screen's
   list: the pages on a parameter screen, the tracks on HOME and on the STEP screen. Setting a track's length therefore
   leaves SELECT and moves to K2 on the STEP screen. Reason: a beginner should not have to remember which screen
   changes what an encoder does.
4. The mode of the keys is always visible. SEQ stays a plain toggle between PLAY and STEP (no hold-to-peek), and every
   screen shows a PLAY or STEP mark in the same corner.
5. Never lose a jam. The last session is restored at power-on, from a slot that is written only when the sequencer is
   stopped and quiet, never on a knob turn (see What is stored).
6. Every refusal or error says what happened and what to do next, in a musician's words, with no codes, in two short
   lines at most, for example "COULD NOT SAVE, TRY ANOTHER SLOT". The screen reader's wording (`words.tsv`) carries the
   same text.
7. Colour and lights are never the only signal. Every state that matters (the mode, a muted track, SOON, an error) also
   has a word or a shape. The faded palette stays; there are no themes and no LARGE mode in v1.
8. Help on demand: HOME held shows what the four knobs, the three encoders and the keys do on the current screen and
   mode, and it goes away on release. It is built late (milestone 11), after the screens have settled.
9. Everything stored carries a format version (see What is stored).
10. Never more than four pages on a screen, and the pages follow the order of the buttons that open them (decided in
   revision 3.7).

## Tracks

| # | Track | Engine | Voices | Notes |
| --- | --- | --- | --- | --- |
| 1 | KICK | drum voice | 1 | long, soft, low |
| 2 | SNARE | drum voice | 1 | mostly filtered noise, lots of room; per-step choice: FULL, GHST (a quiet ghost note), FLAM (a quiet grace hit just before the main one, about 15 ms early, tuned by ear) |
| 3 | HATS | drum voice | 1 | closed and open share the voice (open cut by closed) |
| 4 | PERC1 | drum voice | 1 | rim, clap, tom low, shaker, tom high (per-step choice) |
| 5 | PERC2 | drum voice | 1 | bell, then four short noise snippets: static, whistle, beep, dropout (per-step choice) |
| 6 | BASS | FM or analog | mono | from the shared pool, never stolen |
| 7 | CHORDS | FM or analog | up to 4 | each step holds a root and a chord type (a chord of up to 4 notes) |
| 8 | LEAD | FM or analog | mono | bells, keys, leads |
| L | LIVE LEAD | the selected track's | mono | the keys play the selected track's sound over playback (see below) |

Melodic voices come from one pool of **8**: BASS 1, CHORDS 4, LEAD 1, LIVE LEAD 1 (the design; today the pool still gives the lead track 2, until milestone 5). Each track has a fixed reserve,
so no track steals from another. The drums use their own light voices outside the pool.

**The LIVE LEAD** has no sound of its own: the keys play the sound of whichever track is selected. On BASS, CHORDS
or LEAD they play that track's preset, single notes, on the LIVE LEAD's reserved voice, so playing never cuts off
the song. On a drum track the keys play that drum (pitched across the keyboard). REC records into the selected track.

**Sharing.** A drum track owns one voice and its steps pick a variant (the sounds a track shares, as PERC1 and PERC2
do), so a track plays one sound at a time and drum voices never use the melodic pool. There are 5 drum voices.

**Steps, not a piano roll.** Every track has 16 steps and its own length (1..16, so tracks drift against each other).
A melodic step holds one note (CHORDS: a root and a chord type), a velocity, a probability and a timing offset. How long
a note is held is the track's **GATE**: from a short value up to 16 steps, or **TIE**, where each note is held until the
next one plays (on a mono track that is legato, and PORTAMENTO becomes audible). The gate is one setting per track, on the
STEP screen. CHORDS keeps 4 voices at most; a chord of five notes drops its fifth. The one-core cap is 7 voices (BASS 1, CHORDS 4, LEAD 1, LIVE LEAD 1).

**Patterns keep their sounds.** A song is an ordered list of patterns, so each pattern stores the sound of every track:
for BASS, CHORDS and LEAD the family, preset and all sound knobs (the four pages and the sends); for each drum track
TUNE, DECAY, TONE and LEVEL. A pattern change waits for the bar line, and the new pattern's sounds take over at the same
moment. Turning a sound knob edits only the pattern you are in. Global, never per pattern: tempo, swing, timing drift and the four
tape controls (the cassette is one machine), and the one-core cap. Open points, decided when it is built: whether a ringing
note changes timbre at the bar line or is allowed to finish in its old sound; how a new pattern starts (the default sounds, or a
copy of the one before); a whole-pattern copy that takes the sounds with it (the black-key copy and paste work on one track's steps); whether scale and root are per pattern.

## Sound

### Engines

- **FM (6 operators, five shapes)**, written for Pirogue: bells, music boxes, mallets, electric pianos, round
  basses, glassy leads. The shapes are DEW (small sweet tines), PEWTER (dull metal), HAZE (smeared sines), RESIN (thick, buzzy)
  and MOIRE (two voices beating).
- **Analog (oscillators, filter, envelopes), called EMBER**, written for Pirogue: detuned pads (two saw/pulse oscillators, low-pass
  filter, slow envelopes), thin monophonic leads with portamento, soft basses.
- **Drums**, small voices written for Pirogue, tuned for soft, dull, heavy sounds.
- **Noise snippets (PERC2):** short one-shot sounds in the drum voice: static (filtered noise with crackle), a shortwave
  whistle (a swept sine with noise), a numbers-station beep, a tape dropout (hiss that cuts out). With the bell they are
  PERC2's five sounds. Long drones and held textures are not part of this design.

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
| Tape | instrument bus (melodic tracks, LIVE LEAD, effect returns), always on | wow and flutter (pitch wobble of the whole mix), saturation, a darkening low-pass; driven by the four tape controls. Occasional dropouts are a candidate fifth control |
| Drum tape | drum bus, always on | the drum bus follows FILTER in full and SAT acts on the whole mix; there is no separate drum fraction |
| Drum crunch | drum bus | sample-rate and bit reduction, compression, low-pass; amount per kit |
| Punch-in FX | whole mix, while a button is held | momentary effects; the first is TAPE STOP (the mix slows to a halt over about a second, then the transport stops: melodic voices sag in pitch, the drums slow and close their filter). The same page later gets WOW THROW and FILTER THROW (the tape control is pushed to its top while the button is held and glides back over about a bar on release; the saved setting never changes) and DUB (the echo's feedback is raised to just below runaway so the repeats swell and darken, then trail off on release; capped and tested for runaway) |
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
what the old AGE 80 did. At 0 the four are clean, in tune and full bandwidth. TIMING DRIFT (GLO, TIME page) is a plain control of
its own and no longer depends on them. There is no DRUM AGE (removed in revision 3.9): the drum bus follows FILTER in full, as the DUST kit was tuned that way.
Drum crunch (the sampler character) is separate and set per kit.

### Sound library (v1 content)

- 30 melodic presets in six families of five (EMBER, DEW, PEWTER, HAZE, RESIN, MOIRE; revision 3.7). Most are
  temporary and get replaced or tuned in milestone 11.
- 4 drum kits, each a full set of drum voice settings plus its crunch amount. Working names: DUST, BASEMENT,
  CASSETTE, SCHOOLROOM.

Preset and kit names are original. No track titles or album names from any artist.

## Sequencing and time

- 8 tracks, 16 steps per pattern, each track with its own length (1..16) for polymeter.
- Per step: on/off, note (melodic tracks), chord type (CHORDS: minor 7, minor 9, major 7, major 9, sus2, sus4, add9,
  power), velocity, probability (0..100 %), micro-timing (-50..+50 % of a step), and for drums the sound variant.
- Step conditions share the probability knob (K3 on a held step): the knob's range continues past 0 % into six exact
  conditions, 1:2, 2:2, 1:4, 2:4, 3:4 and 4:4. A step marked 2:4 plays only on the second of every four passes through its
  track. Each track counts its own passes, so conditions combine with the track lengths. Probability is random and
  conditions are exact; together they make a short loop feel long. A step has a probability or a condition, never both (a
  condition means it always plays on its pass). Passes are counted from PLAY: a track's pass number is the steps played so
  far divided by its length, so a pattern change does not restart the count. The knob counts every click: 5 % a click down
  to 0 %, then one condition a click.
- 16 patterns per project; a song is a chain of up to 64 pattern entries with repeat counts.
- Tempo 40..160 BPM, default 90. Swing 50..75 %, default 58 %. Global timing drift 0..100 (default 10).
- Scale setting (root and scale) for the keys and for note entry; LEAD and BASS can follow it.
- Live recording (REC): notes played on the keys go into the selected melodic track, quantized to steps with
  micro-timing kept. **Real-time erase** while recording: hold a key and press a button (to be chosen), and that note is removed at the playhead's step.
- **Panic:** holding PLAY alone for about a second stops the transport and clears every sounding note, as on the stock firmware
  (V16 does the same on PLAY/STOP). Tape stop stays on PLAY held + REC. Pressing REC or a black key while PLAY is held
  cancels the panic.
- **TAKE (recording after the fact):** while the song plays, the unit remembers your last pass on the keys (about one
  pattern's length, a few dozen notes). A TAKE gesture, chosen when milestone 5 is planned, writes those notes into the
  selected track under the same rules as REC, quantized to steps with micro-timing kept. Notes only: knob moves are not
  recorded in v1.
- **Mutes:** PLAY held + black key 1..8 mutes or unmutes that track. The change waits for the next bar line. A melodic note
  that is already sounding rings out instead of being cut, and a muted drum track keeps stepping silently so it returns in
  time. A muted lane is dimmed on HOME and also marked, not by colour alone. Mutes are performance state: never saved in
  patterns or projects, and a restored session starts with everything unmuted.
- **Song end:** the chain either loops (the default) or plays once and stops, with tails ringing out. A REST entry is a
  silent stretch of the chain that uses no pattern.
- **Open point, for milestone 10: do tracks restart when the pattern changes?** The clock counts steps from PLAY, and a bar
  is only 16 of those steps (there is no bar counter). A track plays step `count % its length`, so a track of another length
  drifts against the rest, and a pattern change (at a multiple of 16) does not restart anyone: a 15-step track carries on
  from where it was in the new pattern. That keeps the tape-loop drift alive across changes, but in a song chain each entry
  would start its odd-length tracks in a phase that depends on how long the song has been playing. To decide with the chain:
  carry on (the current behaviour, and the leaning), restart every track at step 1 on each entry, or a choice per entry.
  Step conditions count passes the same way, so they follow whichever is chosen.
- Clock: sample-counting in the render. MIDI clock in (follow) and out.
- Tape stop: a punch-in FX (see Effects) that slows the whole mix to a halt over about a second, then stops the transport.

## Controls

Two modes: PLAY (keys play) and STEP (keys edit steps). SEQ toggles between them.

| Control | PLAY mode | STEP mode |
| --- | --- | --- |
| 27 keys | play the selected track's sound (LIVE LEAD) | white keys: steps 1..16 on/off; hold a step + turn knobs: edit that step |
| Black keys | play notes | first 8: select track 1..8; last 3: copy, paste, clear |
| OCT− / OCT+ | octave of the keys | octave for note entry |
| OCT− + OCT+ held | left to fm1-base's reserved gestures | same |
| PLAY | start / stop transport | same |
| PLAY held alone (about a second) | panic: stop and silence every sounding note (milestone 5) | same |
| PLAY held + REC | tape stop (a punch-in FX; the gesture may change when REC is built) | same |
| PLAY held + black key 1..8 | mute or unmute that track (at the next bar line) | same |
| REC | arm live recording to the selected track | same |
| SEQ | to STEP mode | to PLAY mode |
| HOME | home screen. Held: help for the current screen | same |
| EDIT | the selected track's sound, first page (macros and level) | step edit page for the held step (the chord type of a CHORDS step lives here) |
| SEL | the TONE page of the selected track's sound (the second page) | same |
| ENV / LFO | envelope / drift and modulation of the selected track (the third and fourth pages) | same |
| FX | effect sends and effect settings | same |
| ARP | arpeggiator on the selected melodic track and the live keys (milestone 7) | same |
| GLO | global: TIME (tempo, swing, timing drift), TAPE, SCALE (root, scale, follow, chord types), SYSTEM (MIDI, clock, cores, load) | same |
| SAVE | tap: save the project (confirm screen). Held: undo (six levels) | same |
| SELECT | move along the screen's list: pages on parameter screens, tracks on HOME and on the STEP screen | same |
| ALGORITHM | the family: one row, EMBER (analog), then the FM shapes DEW, PEWTER, HAZE, RESIN, MOIRE; a track returns to the preset it last used in that family | same |
| PRESETS | the five presets of the current family; on HOME: pattern | same |
| KNOB 1..4 | the current page's parameters (HOME has no knobs; tempo and swing are on GLO, sends on FX) | per-step values while a step is held; with nothing held, K1 is GATE (soon) and K2 the track's length |
| MASTER | volume (platform) | same |

Key velocity and pressure (`APP_TOUCH`) are used for the LIVE LEAD and for REC.

## Screens

All 240 × 240, dark background, a faded 70s palette (warm browns, mustard, dusty teal, faded orange), soft text.

- **HOME:** PIROGUE, transport state, tempo, current pattern and song position, 8 track lanes as small step rows
  with the playhead (KICK, SNRE, HATS, PRC1, PRC2, BASS, CHRD, LEAD). Nothing else: no knobs on HOME.
- **STEP:** the selected track's 16 steps large, with note or chord labels and probability shown as dimming; the
  held step's values when editing. With nothing held, a melodic track shows its settings: GATE (K1) and, on CHORDS, the chord of a step. Both say SOON for now. The track's LENGTH (1..16) is on K2, beside GATE on K1, because SELECT no longer sets it.
- **TRACK SOUND (EDIT / SEL / ENV / LFO):** four pages in the order of the buttons (EDIT, TONE, ENV, LFO), four knobs each, and above them a selector bar: family (ALGORITHM) with arrows, preset (PRESETS) and five dots for its place among the five.
- **FX:** three pages: SENDS, SETTINGS (tape, chorus, echo, reverb, drum crunch) and PUNCH-IN (TAPE STOP; later the throws and DUB).
- **GLO:** four pages: TIME, TAPE (wow, flutter, filter, sat), SCALE, SYSTEM (MIDI channel, clock, cores, and the render load).
- The Interface rules above apply to every screen: at most four pages, a PLAY or STEP mark in the same corner, and HOME
  held for help.
- **SONG:** the pattern chain, editable.
- **SAVE / LOAD:** project slots.
- **CPU:** the measured render load, reachable from GLO, for development.

The screen reader's words (`words.tsv`) are kept up to date with the screens.

## What is stored

- Projects: 16 patterns, the song chain, the 8 tracks' sounds, global settings, as store objects (`APP_STORE_MAP`).
  v1 offers 4 project slots.
- Settings: last project, MIDI settings.
- Projects are listed in `APP_FILE_OBJS`, so the companion page can back them up to a computer and restore them.
- Built-in presets and kits are generated tables in flash, not store objects.
- Projects are saved only on SAVE, never on knob turns.
- Session restore: one separate slot holds where you were (patterns, sounds, global settings), not a named project. It is
  written only when the sequencer is stopped and has been quiet for about 2 seconds, at most about every 20 seconds, and
  never on a knob turn. It is restored at power-on. Mutes and the undo history are not part of it. Every write is checked,
  and the new copy replaces the last good one only when it is complete, so a failed flash write (some units fail them)
  never leaves half a session.
- Every stored project and the restore slot begin with a format version. A project from a newer version than the firmware
  knows is refused with a message that says what to do, and an older one is converted. A restore slot with the wrong
  version is quietly dropped, because it is only a convenience copy.

## MIDI

- In (USB and TRS): notes to the selected track (as the keys) on one channel, to tracks on per-track channels (off by default); CC to
  track parameters and the tape controls; clock and start / stop.
- **CC7 (volume) never bypasses the MASTER knob:** it scales the level relative to where the knob is, so a stray CC7 cannot make the
  output jump (the stock V16 firmware does, and users complain). CC11 (expression) is welcome later; CC121 resets only expression.
- Out (USB): clock and start / stop; optionally the LIVE LEAD's notes.

## Budgets

- The template build on this platform (no Bluetooth) uses about 89 KB of flash, 28 KB of 96 KB RAM and 74 KB of
  336 KB pool: the room for Pirogue is large.
- Second core on (`cpu2 = true`, `cpu2_fallback = true`): the melodic voices are split between the two cores,
  effects on the first. The render must still work on one core (`plat_cpu2_set` failing), with fewer voices.
- Melodic pool of 8 voices at once (the design needs 7), the 5 drum voices outside it. The live lead already renders on the second core when there is one.
- If over budget: reverb quality drops first, then CHORDS goes to 3 voices (a chord loses its fifth).
- Real load can only be measured on the unit. Until then: the build's size and RAM checks, the host simulator's
  render timing, and listening in the emulator for dropouts.

## Testing

- Host simulator scripts in `app/tests/` (fm1-base's format, as `base/template/tests/basic.txt`): every control on
  the controls table, every screen, saving across a power cycle, MIDI in and out, the sound.
- Screenshots of every screen for the manual (`app/tests/screens.txt`).
- The browser emulator (`tools/build.py app --web`) published to the repository's GitHub Pages after each
  milestone. This is where every listening test happens.

## Decisions taken

- 16 steps per pattern in v1.
- The LIVE LEAD plays the selected track's sound.
- No DRUM AGE: the drum bus follows FILTER and SAT as they are (revision 3.9).
- There is no TEXTURE or BROADCAST track and no piano roll (revision 3.9). Noise snippets live in PERC2; step lengths come from a per-track GATE with TIE.
- Eight tracks: KICK, SNARE, HATS, PERC1, PERC2, BASS, CHORDS, LEAD. Drum tracks share a voice per track and pick a variant per step.
- CHORDS: the chord type is set per step, up to 4 voices.
- The arpeggiator comes in milestone 7, TAPE STOP is a punch-in FX in milestone 9, and patterns keep their sounds in milestone 6.
- AGE is decomposed into four controls on a TAPE page (WOW, FLUTTER, FILTER, SAT); no master AGE knob, no hiss (decided with Ashveen, milestone 3.1).
- Testing in the browser emulator only, no `.rfm1` build in v1.
- The FM engine is written for Pirogue, not ported from Felucca: six operators, five named shapes (revision 3.6: measured, the 32 algorithms were only about 5 different sounds), each a wiring plus its own ratios, levels and ring times; FEEDBACK is a single knob.
- On one core the melodic pool is capped at six voices (BASS 1, CHORDS 3, LEAD 1, LIVE LEAD 1) today. With LEAD at one voice and CHORDS at four, the design needs 7, and the cap becomes 7 in milestone 5 (a guess until someone measures a real unit).
- A stolen voice is not faded; the envelope carries on, so there is no click.
- Interface rules (12 December 2026, see Interface rules): undo on SAVE held; instant when undoable and a cancel-by-default
  dialog when not; ALGORITHM = family, PRESETS = what is inside, SELECT = move along the list; a PLAY or STEP mark on every
  screen with SEQ staying a pure toggle (a hold-to-peek was considered and not taken); session restore; messages that name
  the way out; colour and lights never the only signal; HOME held for help; a format version on everything stored.
- Playing and sequencing additions (12 December 2026): track mutes on PLAY held + black key, at the bar line; TAKE, notes
  only; step conditions on the probability knob; FLAM as a snare variant (the percussion tracks have no spare slot yet);
  WOW and FILTER throws and DUB among the punch-in FX (a FLUTTER throw was considered and left out: FLUTTER's top is only
  about 6 cents at 7 Hz, so a throw would barely be heard); song end LOOP or ONCE, and REST.
- Revision 3.10 built rule 2 to 4 and the conditions: SAVE held for half a second undoes one level (no redo), SELECT picks
  tracks on the STEP screen and the length is K2, the PLAY or STEP mark stays visible while a message is up, and
  conditions sit on K3 of a held step.
- Considered and left out of v1: ratchets (rapid repeats inside one step), recording knob moves (automation), a piano roll,
  a song list per track, colour themes and a LARGE mode, a web editor, and Skiff's number of engines. Pirogue is one
  instrument with one sound, not a general tool.

## Out of scope for v1

- Samples of any kind: no import, no sample playback, and no design work toward them in this version.
- Bluetooth, WiFi, the SD card, audio input (the FM-1 has none), the `.rfm1` build for host apps.
- Installing on hardware, release signing, firmware hub listing.

## Milestones

Each milestone ends with the host tests passing, the emulator published, and docs/PROGRESS.md updated.

1. **Skeleton:** the app renamed PIROGUE, every control wired to something visible, all screens drawn (unbuilt
   features say SOON), one analog voice playing from the keys.
2. **Sequencer and drums:** the clock, 8 tracks, step entry, transport, swing, micro-timing, probability, patterns;
   the drum voices and one kit.
3. **Melodic engines (built through revision 3.9, awaiting Ashveen's sign-off):** analog and FM with the 8-voice pool and per-track reserves, per-voice drift; the second core;
   the four tape controls; six families of five presets; the eight-track interface (PERC1, PERC2, LEAD), with the unbuilt parts marked SOON.
4. **Drums:** PERC2's four noise snippets (static, whistle, beep, dropout), the snare's FLAM variant, and whatever else the five drum tracks need.
5. **Chords, note length and the live lead:** the chord type per step (up to 4 voices), GATE and TIE per track, the SCALE page live
   (root, scale, follow, and the chord type a new step gets), the LIVE LEAD over playback, REC with real-time erase and TAKE, the PLAY-held panic, track mutes (PLAY held + black key), the one-core cap of 7. This is a large milestone; when it is planned it may be split in two.

5b. **Editing aids (built in revision 3.10):** undo (six levels, SAVE held), the PLAY or STEP mark on every screen, SELECT picking tracks on HOME and
   STEP while track length moves to a knob, and step conditions on the probability knob.

6. **Patterns keep their sounds:** each pattern stores its tracks' sounds and loads them at the bar line; the demo patterns 2 to 4 ship with
   the sounds suggested for them; whole-pattern copy. Placed before saving so the project format includes it.
7. **Arpeggiator:** on the selected melodic track and the live keys.
8. **Tape:** what is left of the master tape stage: dropouts as a possible fifth control, "powder" compression, grain.
   Small; it may be folded into milestone 9.
9. **Effects:** drum crunch, chorus, echo (with reverse), reverb, and the punch-in FX, starting with TAPE STOP, then the WOW and FILTER throws and DUB.
10. **Storage and songs:** projects, the song chain (with song end LOOP or ONCE, and REST; and the open point on restarting tracks at a pattern change), MIDI in and clock (CC7 relative to MASTER), companion backup, the session-restore slot, a format version on everything stored, and the can't-undo dialogs (cancel by default). Saving to flash can fail on some units (stock V16 reports): check every write, show a clear error, never leave a half-written project.
11. **Content:** the presets, the 4 kits, a demo project, the manual, and the HOME-held help overlay.

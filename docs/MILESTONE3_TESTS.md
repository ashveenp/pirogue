# Milestone 3: what to test before it is signed off

Build under test: M3.10 (the stamp is at the top right of the emulator; hard-refresh with Ctrl+Shift+R if it is older).
M3.10 sounds exactly like M3.9 (the same output, checked); it only changes the interface, see section 10.
Emulator: https://ashveenp.github.io/pirogue/emu/

Tick each box. Anything that sounds wrong is a finding: note the track, preset and knob positions, and it becomes a small
fix before milestone 4 starts. Tracks are numbered 1 to 8 as on HOME: KICK, SNARE, HATS, PERC1, PERC2, BASS, CHORDS, LEAD.

## 1. Start-up and the starter beat

- [ ] The stamp says M3.10. HOME shows 8 lanes (KICK, SNRE, HATS, PRC1, PRC2, BASS, CHRD, LEAD) and no knobs. K1 to K4 do nothing on HOME.
- [ ] PLAY starts the starter beat exactly as in milestone 2: loose, dusty, 90 BPM, C minor bass, the pad, the three-note lead.
- [ ] PLAY again stops it. Nothing keeps ringing.

## 2. The six families and 30 presets

On the LEAD track (SELECT on HOME), press EDIT.

- [ ] ALGO through EMBER, DEW, PEWTER, HAZE, RESIN, MOIRE. Play a few notes at each stop. Each should sound like a different kind of instrument. Report any two neighbours that blur. The arrows beside the family name dim at both ends.
- [ ] PRESET steps through five presets inside the family and stops at both ends. It never changes the family.
- [ ] Pick the third preset of DEW, turn ALGO to PEWTER and back: you land on that same preset.
- [ ] BASS, CHORDS and LEAD keep their own choices. Change LEAD; BASS is untouched.
- [ ] Step through all 30 presets at the same playing strength. None jumps out in volume.
- [ ] The presets I am least sure of: WIND-UP, TIN CAN and KNOCKING PIPE (very short, may sound brittle); FOG BELL and SLOW VHS (ring very long); HAZE and MOIRE presets must not have a slow rumble under the note.
- [ ] Character: EMBER warm, detuned, slowly drifting; DEW small, sweet, tine-like; PEWTER dull metal and clang; HAZE many smeared sines; RESIN thick and buzzy; MOIRE two close voices beating slowly.

## 3. The sound pages

Press the four buttons on each melodic track. The order is EDIT, SEL (TONE), ENV, LFO; the button of the current page lights; SELECT cycles in the same order.

- [ ] EMBER: EDIT has DETUNE, CUTOFF, WAVE, LEVEL. TONE has FILTER ENV, RESONANCE, SUB, SPREAD. ENV has ATTACK, DECAY, SUSTAIN, RELEASE. LFO has DRIFT RATE, DRIFT DEPTH, PORTAMENTO, VIBRATO.
- [ ] FM families: EDIT has BRIGHTNESS (how glassy), METAL (how bell-like and off-pitch), FEEDBACK, LEVEL. TONE has MOD DECAY, DARK, SUB, SPREAD. ENV and LFO as above.
- [ ] Every knob does something audible. Sweep each slowly; report any that does nothing, clicks or sounds harsh at an extreme.
- [ ] METAL on HAZE and MOIRE over its whole range: no slow rumble.
- [ ] Drum tracks have one sound page of four knobs: TUNE (pitch), DECAY, TONE, LEVEL. Check all five, including PERC1 and PERC2.

## 4. Voice pool and reserves

- [ ] With the beat playing, hold keys: the bass and the pad keep going.
- [ ] The keys are one voice at a time: a chord plays only the last note.
- [ ] In STEP mode fill most of the CHORDS track and press PLAY. The bass line and the live lead stay put; only the pad loses notes.
- [ ] A stolen pad note does not click. (A bell tail may cut off abruptly; known.)
- [ ] Change the BASS preset while the beat plays: only the bass changes.

## 5. One core and two

GLO, SYSTEM page (the fourth), K3 is CORES.

- [ ] Set it to 2, then to 1. The beat sounds the same except for the pad in bar 2 and later: on one core one pad tail is cut short.
- [ ] Nothing crackles or drops out after switching.
- [ ] Remember: the load figure is the computer's, not the unit's.

## 6. The tape controls

GLO, then SELECT to the TAPE page. Defaults are 50. Set the other three to 0 and sweep one at a time over the beat and over a held pad.

- [ ] WOW: a slow seasick lean in pitch, and each voice drifts apart (try ATTIC CHOIR or WARM PAD). At 100 clearly seasick but musical.
- [ ] FLUTTER: a fast, subtle shimmer (try MUSIC BOX or PORCH LIGHT). If it is inaudible at 100, say so.
- [ ] FILTER: a lid coming down, about 1.2 octaves darker at 100, on the voices and on the drums (listen to the hats).
- [ ] SAT: warmth, then a little crumble, about 4 dB louder at 100 (listen to chords and drums).
- [ ] All four at 0: clean and in tune. All four at 100: heavily worn but not unusable (the old AGE problem).
- [ ] TIMING DRIFT (GLO, TIME, K3, default 10): turn it up and the beat gets looser.

## 7. The demo patterns

On HOME, PRESET picks the pattern. Sounds belong to the track for now, so set them by hand: BASS is track 6, CHORDS track 7, LEAD track 8.

- [ ] Pattern 1: the starter beat, default sounds.
- [ ] Pattern 2 (bells and fifths): LEAD on DEW MUSIC BOX, CHORDS on HAZE ATTIC CHOIR, BASS on RESIN ROUND BASS.
- [ ] Pattern 3 (sus chords, 4-3-1 shape): EMBER DUST LEAD, WARM PAD, SOFT BASS. The lead is 15 steps against a 16-step bar and drifts out of phase.
- [ ] Pattern 4 (slow sixths): LEAD on PEWTER SCHOOL BELL, CHORDS on MOIRE TWO RADIOS, BASS on RESIN TAR.
- [ ] Pattern 5 onward are empty.
- [ ] Changing pattern while playing waits for the bar line and never glitches or leaves a note hanging.

## 8. The interface

- [ ] Knobs are thick arcs with the value inside: empty at 0, full at 100, continuous from lower left. Unbuilt values are dim with an orange SOON tag.
- [ ] GLO has four pages: TIME (TEMPO, SWING, TIMING DRIFT), TAPE, SCALE (all SOON), SYSTEM.
- [ ] FX has three pages: SENDS, SETTINGS, PUNCH-IN. All SOON.
- [ ] STEP mode (SEQ): white keys toggle steps 1 to 16; hold a step and turn K1 to K4 for note, velocity, probability and timing; SELECT picks the track and K2 sets its length (nothing held); black keys 1 to 8 pick the track; 9, 10, 11 copy, paste, clear.
- [ ] Drum steps: K1 picks the sound. PERC1 has RIM, CLAP, TOML, SHKR, TOMH. PERC2 has BELL, then STAT, WHIS, BEEP, DROP, which are silent and say SOON for now.
- [ ] A melodic track in STEP mode with nothing held shows the GATE and chord panels, both SOON.
- [ ] SAVE keeps only the octave and the LEAD track's preset.

## 9. Not testable here

The real unit's CPU load, the real second-core speed-up, and the real second-core fault case. The one-core cap is a guess.
The forum's V16 release notes (docs/PROGRESS.md) suggest the unit can run more voices than our caps, but nothing is measured.

## 10. The new interface (M3.10)

Select the KICK track in STEP mode (SEQ). Nothing here changes how anything sounds.

- [ ] SELECT picks the track on the STEP screen. With no step held, K2 sets LENGTH and K1 says GATE SOON. Shorten a track and the cells past the end go dim.
- [ ] The mode mark (PLAY MODE or STEP MODE, top right) is there on every screen, and stays while a message such as TRACK KICK or SAVED is showing.
- [ ] Undo: toggle a few steps, then hold SAVE for about half a second: the last edit goes away and the header says UNDO KICK. Hold again for the one before. Six at most. A quick tap of SAVE saves and undoes nothing. Tell me if the half second feels too long or too short.
- [ ] One gesture is one undo: hold a step key and turn its knobs, then undo once: the step is back as it was before you touched it.
- [ ] Clear (black key 11) and paste (10) can be undone too.
- [ ] Step conditions: hold a step, turn K3 down past 0%: CONDITION 1:2, 2:2, 1:4, 2:4, 3:4, 4:4. Turn back up and it returns to 0%. The cell shows the condition. Put 1:2 on a kick and play: it sounds on every other bar. 1:4 once in four bars, 4:4 only on the fourth.
- [ ] Conditions with a track of another length: a 15-step track with 1:2 steps counts its own passes, so it drifts against the others.
- [ ] Any screen where a message is long (for example after a failed save) stays readable beside the mode mark.

## Done when

The family sweep sounds like six different instruments; no preset clicks, rumbles or jumps in loudness; the bass and the live
lead are never cut; each tape control does what section 6 says; no screen misbehaves. Findings become small fixes, then
milestone 3 is signed off and milestone 4 (drums) starts with a plan.

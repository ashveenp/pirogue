/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 Ashveen */
/* PIROGUE, milestone 1 (Skeleton): started from fm1-base's template. Every control does something visible, every
 * screen is drawn (what is not built yet says SOON), and the keys play one analog voice (four at once): two detuned
 * saw waves, a low-pass filter, an envelope and a slow pitch drift. Part of the unity build (device/unity.c,
 * host/plat_host.c), after the platform: gfx.c and announce.c are in scope. */
#include "fastmath.h"

/* which build this is: a revision I bump by hand, and the moment the file was compiled (UTC, from the compiler's own
 * date and time, so every build target has it and every build differs). Shown on HOME and on the CPU page. */
#define APP_REV "M2.0"
static void build_text(char *t)
{
    static const char D[] = __DATE__, T[] = __TIME__;     /* "Dec 11 2026", "22:14:05" */
    const char *r = APP_REV;
    uint32_t i = 0, k;
    while (*r)
        t[i++] = *r++;
    t[i++] = ' ';
    t[i++] = D[0];                                      /* the month, DEC: the compiler writes Dec */
    t[i++] = (char)(D[1] - 32);
    t[i++] = (char)(D[2] - 32);
    if (D[4] != ' ')
        t[i++] = D[4];
    t[i++] = D[5];
    t[i++] = ' ';
    for (k = 0; k < 5u; k++)
        t[i++] = T[k];
    t[i] = 0;
}

/* ------------------------------------------------------------- settings --- */
/* What SAVE keeps in this milestone: the octave and the MELODY track's preset. The rest of the project (patterns, the
 * tracks' sounds, the globals) is kept in memory only until milestone 8. The record is the template's, byte for byte. */
#define SET_MAGIC 0x54504C31u            /* "TPL1": the settings record; another magic loads defaults */
typedef struct {
    uint32_t magic;
    int8_t octave;                       /* -2 .. +2 */
    uint8_t wave;                        /* the MELODY track's preset, 0 .. NPRESET-1 */
    uint8_t ble_off;                     /* unused (no Bluetooth); 0 */
    uint8_t rsv[1];
} settings_t;
static settings_t set;
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */

/* ----------------------------------------------------------------- tables --- */
#define NTRK 8
#define NPAT 16
#define NSTEP 16
#define NPRESET 4
#define NSND 20                          /* a melodic track's parameters: 16 for the sound (four pages), 4 for the sends */
#define NG 17                            /* the global parameters */

static const char *const TRK_NAME[NTRK] = {"KICK", "SNARE", "HATS", "PERC", "BASS", "CHORDS", "MELODY", "BROADCAST"};
static const char *const TRK_SHORT[NTRK] = {"KICK", "SNRE", "HATS", "PERC", "BASS", "CHRD", "MELO", "BCST"};
static const char *const ROOT_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const SCALE_NAME[8] = {"MAJOR", "MINOR", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYDIAN", "MINOR PENT", "CHROMATIC"};
static const char *const CLOCK_NAME[3] = {"OFF", "IN", "OUT"};
static const char *const ONOFF_NAME[2] = {"OFF", "ON"};
static const char *const CHORD_NAME[8] = {"MIN7", "MIN9", "MAJ7", "MAJ9", "SUS2", "SUS4", "ADD9", "POWER"};

/* the faded palette: warm browns, mustard, dusty teal, faded orange */
#define C_BG RGB(26, 20, 16)
#define C_PANEL RGB(44, 34, 27)
#define C_RULE RGB(74, 58, 45)
#define C_MUTE RGB(132, 112, 90)
#define C_TEXT RGB(218, 200, 170)
#define C_MUSTARD RGB(212, 162, 48)
#define C_ORANGE RGB(206, 108, 60)
#define C_TEAL RGB(84, 140, 136)
static const uint16_t TRK_COL[NTRK] = {RGB(176, 106, 60), RGB(206, 108, 60), RGB(212, 162, 48), RGB(176, 110, 104),
                                       RGB(84, 140, 136), RGB(116, 170, 150), RGB(150, 160, 96), RGB(160, 140, 190)};

/* a parameter: its name, range, whether it already does something, and its words (enumerations) */
typedef struct {
    const char *name;
    uint8_t lo, hi, live;
    const char *const *words;
} par_t;
typedef struct {
    const char *name;
    uint8_t n;                           /* parameters on the page (0: the page is only SOON) */
    par_t p[4];
} page_t;

static const page_t SOUND_PG[4] = {
    {"EDIT", 4, {{"DETUNE", 0, 127, 1, 0}, {"CUTOFF", 0, 127, 1, 0}, {"WAVE", 0, 127, 1, 0}, {"LEVEL", 0, 127, 1, 0}}},
    {"ENV", 4, {{"ATTACK", 0, 127, 1, 0}, {"DECAY", 0, 127, 1, 0}, {"SUSTAIN", 0, 127, 1, 0}, {"RELEASE", 0, 127, 1, 0}}},
    {"LFO", 4, {{"DRIFT RATE", 0, 127, 1, 0}, {"DRIFT DEPTH", 0, 127, 1, 0}, {"PORTAMENTO", 0, 127, 1, 0}, {"VIBRATO", 0, 127, 1, 0}}},
    {"TONE", 4, {{"FILTER ENV", 0, 127, 1, 0}, {"RESONANCE", 0, 127, 1, 0}, {"SUB", 0, 127, 1, 0}, {"SPREAD", 0, 127, 1, 0}}},
};
static const page_t DRUM_PG[1] = {
    {"DRUM", 4, {{"TUNE", 0, 127, 1, 0}, {"DECAY", 0, 127, 1, 0}, {"TONE", 0, 127, 1, 0}, {"LEVEL", 0, 127, 1, 0}}},
};
static const page_t FX_PG[2] = {
    {"SENDS", 4, {{"CHORUS", 0, 127, 0, 0}, {"ECHO", 0, 127, 0, 0}, {"REVERB", 0, 127, 0, 0}, {"PAN", 0, 127, 0, 0}}},
    {"SETTINGS", 4, {{"TAPE", 0, 127, 0, 0}, {"CHORUS RATE", 0, 127, 0, 0}, {"ECHO TIME", 0, 127, 0, 0}, {"REVERB SIZE", 0, 127, 0, 0}}},
};
static const page_t GLO_PG[3] = {
    {"TIME", 4, {{"TEMPO", 40, 160, 1, 0}, {"SWING", 50, 75, 1, 0}, {"AGE", 0, 100, 1, 0}, {"DRUM AGE", 0, 100, 0, 0}}},
    {"MORE", 3, {{"TIMING DRIFT", 0, 100, 1, 0}, {"MIDI CHANNEL", 1, 16, 0, 0}, {"CLOCK", 0, 2, 0, CLOCK_NAME}}},
    {"CPU", 0, {{0}}},
};
static const page_t SCALE_PG[1] = {
    {"SCALE", 4, {{"ROOT", 0, 11, 0, ROOT_NAME}, {"SCALE", 0, 7, 0, SCALE_NAME}, {"FOLLOW", 0, 1, 0, ONOFF_NAME}, {"CHORD", 0, 7, 0, CHORD_NAME}}},
};

enum { SC_HOME, SC_STEP, SC_SOUND, SC_FX, SC_GLO, SC_SONG, SC_SAVE, SC_SCALE, SC_ARP, NSC };
static const char *const SCR_NAME[NSC] = {"HOME", "STEP", "SOUND", "FX", "GLOBAL", "SONG", "SAVE", "SCALE", "ARP"};
static const uint8_t SCR_PAGES[NSC] = {1, 1, 4, 2, 3, 1, 1, 1, 1};
enum { G_TEMPO, G_SWING, G_AGE, G_DAGE, G_TDRIFT, G_MIDICH, G_CLOCK, G_FX0, G_ROOT = 11, G_SCALE, G_FOLLOW, G_CHORD,
       G_ECHO, G_REVERB };

/* the four analog presets every melodic track can load, in the order of the pages: DETUNE CUTOFF WAVE LEVEL, ATTACK
 * DECAY SUSTAIN RELEASE, DRIFT RATE DRIFT DEPTH PORTAMENTO VIBRATO, FILTER ENV RESONANCE SUB SPREAD, then the sends
 * CHORUS ECHO REVERB PAN */
static const struct {
    const char *name;
    uint8_t p[NSND];
} PRESET[NPRESET] = {
    /* a pluck: the filter snaps open on the note and closes again, like an electric piano that has been left out */
    {"TAPE KEYS", {24, 36, 55, 100, 6, 60, 34, 52, 40, 30, 0, 0, 96, 30, 0, 55, 30, 20, 40, 64}},
    /* slow in, slow out, wide: the filter opens over most of a second and the voices drift apart */
    {"WARM PAD", {70, 40, 80, 100, 92, 100, 100, 100, 35, 55, 0, 18, 60, 18, 0, 110, 55, 30, 85, 64}},
    /* round, with a sub octave under it and a little slide between notes */
    {"SOFT BASS", {10, 30, 100, 110, 4, 48, 55, 36, 20, 10, 40, 0, 70, 40, 100, 0, 0, 0, 10, 64}},
    /* thin and vocal: a resonant saw that glides and wobbles */
    {"DUST LEAD", {38, 60, 0, 90, 20, 60, 75, 66, 60, 48, 70, 55, 40, 85, 20, 70, 20, 45, 50, 64}},
};

/* ----------------------------------------------------------------- state --- */
typedef struct {
    uint8_t on, note, vel, prob;
    int8_t micro;
} step_t;
static step_t pat[NPAT][NTRK][NSTEP];    /* not saved until milestone 8 */
static step_t clip[NSTEP];
static uint8_t plen[NPAT][NTRK];             /* each track's length in steps, 1..16, per pattern */
static uint8_t snd[3][NSND];             /* BASS, CHORDS, MELODY */
static uint8_t pre[3];                   /* each one's preset */
static uint8_t g[NG];                    /* the globals, by G_* */

static void preset_load(int32_t mt, int32_t p)
{
    uint32_t i;
    pre[mt] = (uint8_t)p;
    for (i = 0; i < NSND; i++)
        snd[mt][i] = PRESET[p].p[i];
}

static void steps_init(void)
{
    static const uint8_t DEF_NOTE[NTRK] = {0, 0, 0, 0, 36, 60, 72, 60};
    uint32_t p, t, s;
    for (p = 0; p < NPAT; p++)
        for (t = 0; t < NTRK; t++)
            for (s = 0; s < NSTEP; s++) {
                step_t *st = &pat[p][t][s];
                st->on = 0;
                st->note = DEF_NOTE[t];
                st->vel = 100;
                st->prob = 100;
                st->micro = 0;
            }
    for (p = 0; p < NPAT; p++)
        for (t = 0; t < NTRK; t++)
            plen[p][t] = 16;
    {   /* pattern 1 starts as a slow, loose, dusty beat so PLAY sounds like something at once */
        static const struct { uint8_t t, s, note, vel, prob; int8_t micro; } B[] = {
            {0, 0, 0, 112, 100, 0}, {0, 7, 0, 88, 100, 4}, {0, 10, 0, 100, 100, 0},
            {1, 4, 0, 104, 100, 6}, {1, 12, 0, 108, 100, 8}, {1, 15, 1, 70, 50, 0},
            {2, 0, 0, 92, 100, 0}, {2, 2, 0, 58, 100, 10}, {2, 4, 0, 82, 100, 0}, {2, 6, 0, 56, 100, 12},
            {2, 8, 0, 90, 100, 0}, {2, 10, 0, 60, 100, 8}, {2, 12, 0, 80, 100, 0}, {2, 14, 0, 54, 90, 12},
            {2, 15, 1, 66, 60, 0},
            {3, 11, 0, 80, 60, 0}, {3, 13, 4, 70, 40, 0},
            {4, 0, 36, 100, 100, 0}, {4, 7, 39, 90, 100, 0}, {4, 10, 34, 96, 100, 0},
            {5, 0, 63, 80, 100, 0}, {5, 8, 67, 70, 100, 0},
            {6, 3, 79, 84, 80, 0}, {6, 10, 75, 76, 70, 0}, {6, 14, 74, 70, 60, 0},
        };
        for (s = 0; s < sizeof B / sizeof B[0]; s++) {
            step_t *st = &pat[0][B[s].t][B[s].s];
            st->on = 1;
            st->note = B[s].note;
            st->vel = B[s].vel;
            st->prob = B[s].prob;
            st->micro = B[s].micro;
        }
    }
}

static void globals_init(void)
{
    static const uint8_t D[NG] = {90, 58, 50, 30, 20, 1, 0, 50, 50, 50, 50, 0, 1, 0, 0, 20, 35};
    uint32_t i;
    for (i = 0; i < NG; i++)
        g[i] = D[i];
}

/* ------------------------------------------------------------------ voice --- */
/* six analog voices: two saw waves (WAVE morphs them towards a triangle), DETUNE apart, through two one-pole
 * low-pass filters, with an attack-decay-sustain-release envelope and a pitch drift (a slow random walk, wider as
 * AGE goes up). The keys, MIDI in and the sequencer start them; the audio interrupt plays them. */
#define HISS_GAIN 0.15f
/* ---------------------------------------------------------------- engine --- */
/* Sound: six analog voices (BASS, CHORDS and MELODY steps and the keys all use them), four drum voices of their own,
 * and a clock that counts samples. Everything below runs in the audio interrupt; the main loop talks to it through
 * the event ring (notes, previews, start and stop) and a few volatile numbers. */
#define NVOICE 6
#define NDRUM 4
#define CHUNK 32u                            /* samples between the clock's looks, the pitch and the filter's updates */

typedef struct {
    int32_t note;                        /* -1: free */
    float vel, ph1, ph2, phs, env, lp1, lp2, drift, pitch, pan, off;   /* off: this note's own tuning error, in cents */
    int32_t gate_left;                   /* samples until the gate closes; -1: a key holds it; 0: closed or not timed */
    uint8_t gate, stage, mt;             /* mt: whose sound (0 BASS, 1 CHORDS, 2 MELODY); stage 0 attack, 1 decay and sustain */
    uint32_t age;
} voice_t;
static voice_t vc[NVOICE];
static uint32_t vc_clock;
static float last_pitch[3] = {60.0f, 60.0f, 60.0f};   /* the note before, per track: where a glide starts */
static volatile int32_t voice_note = -1;     /* the note pressed last, -1 when it is released (shown) */
static float gain_now;                       /* gain_now glides to MASTER: no step at a block's edge */
static volatile uint8_t play_mt;             /* the melodic track whose sound the keys play (0..2) */
static uint32_t rnd = 0x1234567u;

/* the main loop's requests wait in a small ring for the audio interrupt (so the two never touch a voice together) */
enum { EV_KEY, EV_AUDITION, EV_START, EV_STOP };
typedef struct {
    int16_t note;                        /* EV_KEY: -1 lets every key's note go; EV_AUDITION: the step's note or sound */
    uint8_t vel, kind, trk;
} nev_t;
static nev_t evq[32];
static volatile uint8_t ev_w, ev_r;

static void ev_push(uint32_t kind, uint32_t trk, int32_t note, uint32_t vel)
{
    uint8_t w = ev_w, n = (uint8_t)((w + 1u) & 31u);
    if (n == ev_r)
        return;
    evq[w].note = (int16_t)note;
    evq[w].vel = (uint8_t)vel;
    evq[w].kind = (uint8_t)kind;
    evq[w].trk = (uint8_t)trk;
    ev_w = n;
}
static void note_on(int32_t note, uint32_t vel)
{
    voice_note = note;
    ev_push(EV_KEY, play_mt, note, vel);
}
static void note_off(int32_t note)
{
    if (voice_note == note)
        voice_note = -1;
    ev_push(EV_KEY, play_mt, note, 0);
}
static void all_notes_off(void)              /* the keys' notes only: the song goes on */
{
    voice_note = -1;
    ev_push(EV_KEY, 0, -1, 0);
}

static void voice_on(int32_t note, uint32_t vel, uint32_t mt, int32_t gate_samples)   /* audio interrupt */
{
    uint32_t i, pick = 0, best = 0xFFFFFFFFu;
    voice_t *vo;
    for (i = 0; i < NVOICE; i++)             /* a free voice, else the quietest released one, else the oldest */
        if (vc[i].note < 0) {
            pick = i;
            best = 0;
            break;
        }
    if (best) {
        for (i = 0; i < NVOICE; i++) {
            uint32_t score = (vc[i].gate ? 0x80000000u : 0u) + vc[i].age;
            if (score < best) {
                best = score;
                pick = i;
            }
        }
    }
    vo = &vc[pick];
    vo->note = note;
    vo->mt = (uint8_t)mt;
    vo->vel = 0.15f + 0.85f * (float)vel / 127.0f;
    vo->gate = 1;
    vo->gate_left = gate_samples;
    vo->stage = 0;
    vo->age = ++vc_clock;
    vo->pitch = snd[mt][10] ? last_pitch[mt] : (float)note;   /* PORTAMENTO: slide from the last note */
    vo->pan = fm_sinf((float)note * 2.4f);   /* each note has its own place between left and right */
    rnd = rnd * 1664525u + 1013904223u;      /* AGE: no two notes are quite in tune, up to 20 cents at 100 */
    vo->off = (((float)(rnd >> 8) / 8388608.0f) - 1.0f) * (float)g[G_AGE] * 0.2f;
    last_pitch[mt] = (float)note;
}
static void voice_off(int32_t note)                  /* audio interrupt: a key let go */
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++)
        if (vc[i].note == note && vc[i].gate && vc[i].gate_left < 0)
            vc[i].gate = 0;
}

static volatile uint32_t midi_last, midi_last_port, midi_count;   /* the last message in (kept), and how many */
static void midi_in(void)                    /* audio interrupt: the packets that came in */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24;
        if (st != 0xF8u && st != 0xFEu) {    /* (clock and active sensing would flood the screen) */
            midi_last = pkt;
            midi_last_port = (uint32_t)port;
            midi_count++;
        }
        if ((st & 0xF0u) == 0x90u && d2) {
            voice_note = (int32_t)d1;
            voice_on((int32_t)d1, d2, play_mt < 3u ? play_mt : 2u, -1);
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            if (voice_note == (int32_t)d1)
                voice_note = -1;
            voice_off((int32_t)d1);
        }
    }
}

static float time_coef(uint32_t p)           /* one-pole step per sample for an envelope time: 4 ms .. 3 s */
{
    float t = 0.004f * fm_exp2f((float)p / 127.0f * 9.5f);
    return 1.0f - fm_exp2f(-1.442695f / (t * 44100.0f));
}

/* one analog track's sound, worked out once a block from its parameters */
typedef struct {
    float ka, kd, kr, sus, lvl, w, r_up, r_dn, ddepth, drate, dnorm, vib_c, kres, fenv, sublvl, spread, cut, kp, gcomp;
} sp_t;
static void sp_make(sp_t *o, const uint8_t *sp, float age)
{
    o->ka = time_coef(sp[4]);
    o->kd = time_coef(sp[5]);
    o->kr = time_coef(sp[7]);
    o->sus = (float)sp[6] / 127.0f;
    o->lvl = (float)sp[3] / 127.0f * 0.7f;
    o->w = (float)sp[2] / 127.0f;
    o->drate = 0.0005f + (float)sp[8] / 127.0f * 0.02f;
    o->dnorm = 0.6f / (0.577f * fm_sqrtf(o->drate / (2.0f - o->drate)));    /* the walk's own size cancelled: depth is the depth */
    o->ddepth = (float)sp[9] / 127.0f * 60.0f * (age * 2.0f);               /* cents: doubled at AGE 100, none at 0 */
    o->vib_c = (float)sp[11] / 127.0f * 40.0f;
    o->kres = (float)sp[13] / 127.0f * 2.2f;
    o->fenv = (float)sp[12] / 127.0f * 6.0f;
    o->sublvl = (float)sp[14] / 127.0f * 0.8f;
    o->spread = (float)sp[15] / 127.0f;
    o->cut = (float)sp[1] / 127.0f * 8.0f - age * 1.5f;                      /* octaves above 60 Hz; AGE darkens */
    o->kp = sp[10] ? 1.0f - fm_exp2f(-1.442695f * (float)CHUNK / 44100.0f /
                                     (0.002f * fm_exp2f((float)sp[10] / 127.0f * 9.0f))) : 1.0f;
    {
        float det = (float)sp[0] / 127.0f * 30.0f;
        o->r_up = fm_exp2f(det / 2400.0f);
        o->r_dn = fm_exp2f(-det / 2400.0f);
    }
    o->gcomp = 1.0f + o->kres * 0.6f;
}

/* ------------------------------------------------------------------ drums --- */
/* Four small voices, made to sound like a worn-out drum machine heard through a wall: soft attacks, dull filters, a
 * little grit (the snare's noise is held every other sample), low drops in pitch that do not quite settle, and a soft
 * clip. KICK, SNARE, HATS (closed and open share the voice: a closed hit cuts an open one), PERC (rim, clap, tom,
 * shaker, bell, one per step). Each has TUNE, DECAY, TONE and LEVEL. */
typedef struct {
    float p[6];                          /* oscillator phases, in turns */
    float ea, eb, ep, att, vel, lvl, lp, lp2, hp, held;
    float kd, kb, kp, f0, f1, k1, k2;    /* decays, pitch drop, base pitches, filter coefficients */
    uint32_t t;
    uint8_t var, on, hold;
} dv_t;
static dv_t dv[NDRUM];
static uint8_t drum[NDRUM][4] = {{64, 70, 55, 110}, {64, 64, 50, 100}, {64, 60, 45, 90}, {64, 64, 60, 100}};   /* TUNE DECAY TONE LEVEL */
static uint32_t drnd = 0x9E3779B9u;

static float ex_coef(float ms) { return fm_exp2f(-1.442695f / (ms * 0.001f * 44100.0f)); }   /* per-sample factor of an exponential decay with this time constant */
static float lp_coef(float fc)
{
    if (fc > 16000.0f)
        fc = 16000.0f;
    return 1.0f - fm_exp2f(-9.0636f * fc / 44100.0f);
}
static float dnoise(void)
{
    drnd ^= drnd << 13;
    drnd ^= drnd >> 17;
    drnd ^= drnd << 5;
    return ((float)(drnd >> 8) / 8388608.0f) - 1.0f;
}

static void drum_trig(uint32_t t, uint32_t var, uint32_t vel)
{
    static const float LV[NDRUM] = {1.0f, 0.72f, 0.9f, 0.7f};
    dv_t *d = &dv[t];
    const uint8_t *p = drum[t];
    float tune = fm_exp2f(((float)p[0] - 64.0f) / 64.0f * 0.58f);       /* plus or minus seven semitones */
    float dec = 0.5f + (float)p[1] / 127.0f * 1.5f;
    float tone = (float)p[2] / 127.0f;
    float v = (float)vel / 127.0f;
    uint32_t i;
    d->vel = 0.25f + 0.75f * v;
    d->lvl = (float)p[3] / 127.0f * LV[t];
    d->var = (uint8_t)var;
    d->on = 1;
    d->t = 0;
    d->hold = 0;
    d->ea = d->eb = d->ep = 1.0f;
    d->att = 0.0f;
    d->lp = d->lp2 = d->hp = d->held = 0.0f;
    for (i = 0; i < 6u; i++)
        d->p[i] = 0.0f;
    switch (t) {
    case 0:                                  /* KICK: a sine that sinks, soft at the front, round at the back */
        d->f1 = 47.0f * tune;
        d->f0 = d->f1 * 2.1f;
        d->kp = ex_coef(26.0f);
        d->kd = ex_coef((var ? 85.0f : 200.0f) * dec);
        d->k1 = lp_coef(260.0f * fm_exp2f(tone * 3.5f));
        break;
    case 1:                                  /* SNARE: gritty noise over a short, low body */
        d->f1 = 178.0f * tune;
        d->kd = ex_coef((var ? 55.0f : 105.0f) * dec);
        d->kb = ex_coef(42.0f * dec);
        d->kp = ex_coef(16.0f);
        d->k1 = lp_coef(1500.0f * fm_exp2f(tone * 2.2f));
        d->k2 = lp_coef(620.0f);
        if (var)
            d->vel *= 0.5f;                  /* a ghost note */
        break;
    case 2:                                  /* HATS: dull metal and a little noise */
        d->f1 = 470.0f * tune;
        d->kd = ex_coef((var ? 105.0f : 26.0f) * dec);
        d->k1 = lp_coef(3600.0f * fm_exp2f(tone * 1.4f));
        d->k2 = lp_coef(2400.0f);
        break;
    default:                                 /* PERC */
        switch (var) {
        case 0:                              /* rim */
            d->f1 = 1480.0f * tune;
            d->kd = ex_coef(16.0f * dec);
            d->k1 = lp_coef(4500.0f * fm_exp2f(tone));
            break;
        case 1:                              /* clap: three quick bursts, then a tail */
            d->kd = ex_coef(7.0f);
            d->kb = ex_coef(75.0f * dec);
            d->k1 = lp_coef(2600.0f * fm_exp2f(tone));
            d->k2 = lp_coef(700.0f);
            break;
        case 2:                              /* tom */
            d->f1 = 105.0f * tune;
            d->f0 = d->f1 * 1.7f;
            d->kp = ex_coef(45.0f);
            d->kd = ex_coef(120.0f * dec);
            d->k1 = lp_coef(1400.0f * fm_exp2f(tone * 2.0f));
            break;
        case 3:                              /* shaker: swells in, then falls away */
            d->kd = ex_coef(60.0f * dec);
            d->k1 = lp_coef(5500.0f * fm_exp2f(tone * 0.8f));
            d->k2 = lp_coef(3000.0f);
            break;
        default:                             /* bell: two inharmonic sines, like a music box that has been dropped */
            d->f1 = 1010.0f * tune;
            d->kd = ex_coef(340.0f * dec);
            d->kb = ex_coef(210.0f * dec);
            d->k1 = lp_coef(5000.0f * fm_exp2f(tone));
            break;
        }
        break;
    }
}

static float drum_sample(uint32_t t, dv_t *d)
{
    float s = 0.0f, nz;
    switch (t) {
    case 0: {
        float f;
        d->ep *= d->kp;
        f = d->f1 + (d->f0 - d->f1) * d->ep;
        d->p[0] += f * (1.0f / 44100.0f);
        if (d->p[0] >= 1.0f)
            d->p[0] -= 1.0f;
        d->att += (1.0f - d->att) * 0.025f;                      /* about 1 ms in: no click */
        d->ea *= d->kd;
        s = fm_sin_turns(d->p[0]) * d->ea * d->att;
        s += 0.2f * fm_sin_turns(d->p[0] * 2.0f) * d->ea * d->ea * d->att;
        s = fm_tanhf(s * 1.7f) * 0.6f;
        d->lp += (s - d->lp) * d->k1;
        s = d->lp;
        if (d->ea < 0.002f)
            d->on = 0;
        break;
    }
    case 1: {
        float n;
        d->ea *= d->kd;
        d->eb *= d->kb;
        d->ep *= d->kp;
        d->p[0] += d->f1 * (1.0f + 0.4f * d->ep) * (1.0f / 44100.0f);
        if (d->p[0] >= 1.0f)
            d->p[0] -= 1.0f;
        nz = dnoise();
        if (!(d->hold++ & 1u))
            d->held = nz;                                        /* every other sample held: grit */
        d->lp += (d->held - d->lp) * d->k1;
        d->lp2 += (d->lp - d->lp2) * d->k2;
        n = d->lp - d->lp2;
        s = fm_tanhf((n * d->ea * 1.5f + fm_sin_turns(d->p[0]) * d->eb * 0.55f) * 1.3f) * 0.75f;
        if (d->ea < 0.002f && d->eb < 0.002f)
            d->on = 0;
        break;
    }
    case 2: {
        static const float R[4] = {1.0f, 1.4471f, 1.617f, 2.0f};
        float m = 0.0f, q;
        uint32_t k;
        d->ea *= d->kd;
        for (k = 0; k < 4u; k++) {
            d->p[k] += d->f1 * R[k] * (1.0f / 44100.0f);
            if (d->p[k] >= 1.0f)
                d->p[k] -= 1.0f;
            m += d->p[k] < 0.5f ? 1.0f : -1.0f;
        }
        nz = dnoise();
        q = m * 0.16f + nz * 0.5f;
        d->lp += (q - d->lp) * d->k1;
        d->lp2 += (d->lp - d->lp2) * d->k1;
        d->hp += (d->lp2 - d->hp) * d->k2;
        s = (d->lp2 - d->hp) * d->ea;
        if (d->ea < 0.002f)
            d->on = 0;
        break;
    }
    default:
        switch (d->var) {
        case 0:
            d->ea *= d->kd;
            d->p[0] += d->f1 * (1.0f / 44100.0f);
            d->p[1] += d->f1 * 2.37f * (1.0f / 44100.0f);
            if (d->p[0] >= 1.0f)
                d->p[0] -= 1.0f;
            if (d->p[1] >= 1.0f)
                d->p[1] -= 1.0f;
            s = (fm_sin_turns(d->p[0]) + 0.55f * fm_sin_turns(d->p[1])) * d->ea;
            if (d->t < 80u)
                s += dnoise() * 0.4f * (1.0f - (float)d->t / 80.0f);
            d->lp += (s - d->lp) * d->k1;
            s = fm_tanhf(d->lp * 1.5f) * 0.7f;
            if (d->ea < 0.002f)
                d->on = 0;
            break;
        case 1: {
            float n;
            if (d->t == 485u || d->t == 970u)
                d->ea = 1.0f;
            if (d->t == 1455u) {
                d->ea = 1.0f;
                d->kd = d->kb;
            }
            d->ea *= d->kd;
            nz = dnoise();
            d->lp += (nz - d->lp) * d->k1;
            d->lp2 += (d->lp - d->lp2) * d->k2;
            n = d->lp - d->lp2;
            s = fm_tanhf(n * d->ea * 2.2f) * 0.8f;
            if (d->t > 1500u && d->ea < 0.002f)
                d->on = 0;
            break;
        }
        case 2: {
            float f;
            d->ep *= d->kp;
            f = d->f1 + (d->f0 - d->f1) * d->ep;
            d->p[0] += f * (1.0f / 44100.0f);
            if (d->p[0] >= 1.0f)
                d->p[0] -= 1.0f;
            d->ea *= d->kd;
            s = fm_tanhf(fm_sin_turns(d->p[0]) * d->ea * 1.4f) * 0.8f;
            d->lp += (s - d->lp) * d->k1;
            s = d->lp;
            if (d->ea < 0.002f)
                d->on = 0;
            break;
        }
        case 3: {
            float n;
            d->att += (1.0f - d->att) * 0.0012f;
            d->ea *= d->kd;
            nz = dnoise();
            d->lp += (nz - d->lp) * d->k1;
            d->lp2 += (d->lp - d->lp2) * d->k2;
            n = d->lp - d->lp2;
            s = n * d->att * d->ea * 1.6f;
            if (d->ea < 0.002f)
                d->on = 0;
            break;
        }
        default:
            d->ea *= d->kd;
            d->eb *= d->kb;
            d->p[0] += d->f1 * (1.0f / 44100.0f);
            d->p[1] += d->f1 * 1.5483f * (1.0f / 44100.0f);
            if (d->p[0] >= 1.0f)
                d->p[0] -= 1.0f;
            if (d->p[1] >= 1.0f)
                d->p[1] -= 1.0f;
            s = fm_sin_turns(d->p[0]) * d->ea * 0.6f + fm_sin_turns(d->p[1]) * d->eb * 0.4f;
            d->lp += (s - d->lp) * d->k1;
            s = d->lp;
            if (d->ea < 0.002f && d->eb < 0.002f)
                d->on = 0;
            break;
        }
        break;
    }
    d->t++;
    return s * d->vel * d->lvl;
}

/* ------------------------------------------------------------------ clock --- */
/* The clock counts samples. At each step boundary it looks one step ahead and schedules what the next step will play
 * (so a step can be nudged up to half a step early); a scheduled hit waits in pend[] and fires at the chunk it falls in
 * (within 0.7 ms). Swing delays every second step; TIMING DRIFT, scaled by AGE, adds a little random lateness. */
static volatile uint8_t want_pat;            /* the pattern the player asked for: it starts at the next bar */
static uint8_t cur_pat;                      /* the pattern being scheduled */
static volatile uint8_t disp_pat;            /* the pattern of the step sounding now */
static volatile int32_t clk_step = -1;       /* the step sounding now, counted from the start; -1 stopped */
static uint32_t gst, smp_now;
static int32_t clk_pos, clk_len;
static uint8_t clk_run;
typedef struct {
    int32_t left;                        /* samples until it fires; -1: nothing waiting */
    uint8_t var, vel;
} pend_t;
static pend_t pend[NTRK];
static uint32_t last_fire[NTRK];
static volatile uint32_t trig_n[NTRK], trig_gap[NTRK];   /* for the host's tests: hits, and samples since the one before */

static float step_samples(void) { return 661500.0f / (float)g[G_TEMPO]; }   /* a sixteenth note */
static int32_t step_len(uint32_t s)
{
    float T = step_samples(), sw = (float)g[G_SWING] / 100.0f;
    return (int32_t)((s & 1u) ? 2.0f * T * (1.0f - sw) : 2.0f * T * sw);
}

static void fire(uint32_t t, uint32_t note, uint32_t vel)
{
    static const float GATE[3] = {0.85f, 1.9f, 0.9f};   /* how long each melodic track holds a note, in steps */
    trig_gap[t] = smp_now - last_fire[t];
    last_fire[t] = smp_now;
    trig_n[t]++;
    if (t < NDRUM)
        drum_trig(t, note, vel);
    else if (t < 7u)
        voice_on((int32_t)note, vel, t - 4u, (int32_t)(step_samples() * GATE[t - 4u]));
}

static void sched(uint32_t s, int32_t base)
{
    uint32_t t;
    float T = step_samples(), age = (float)g[G_AGE] / 100.0f;
    if (!(s & 15u))
        cur_pat = want_pat;                  /* a new pattern starts with a bar */
    for (t = 0; t < NTRK; t++) {
        const step_t *st = &pat[cur_pat][t][s % plen[cur_pat][t]];
        int32_t d;
        if (!st->on)
            continue;
        rnd = rnd * 1664525u + 1013904223u;
        if ((rnd >> 16) % 100u >= st->prob)  /* PROBABILITY */
            continue;
        d = base + (int32_t)(T * (float)st->micro / 100.0f);     /* TIMING */
        rnd = rnd * 1664525u + 1013904223u;
        d += (int32_t)((((float)(rnd >> 8) / 8388608.0f) - 1.0f) * T * 0.3f * (float)g[G_TDRIFT] / 100.0f * age);
        if (d < 0)
            d = 0;
        if (pend[t].left >= 0)
            fire(t, pend[t].var, pend[t].vel);               /* an earlier hit still waiting goes now */
        pend[t].left = d;
        pend[t].var = st->note;
        pend[t].vel = st->vel;
    }
}

static void clock_start(void)
{
    uint32_t t;
    clk_run = 1;
    gst = 0;
    for (t = 0; t < NTRK; t++)               /* the hit counts (the host's tests read them) count from PLAY */
        trig_n[t] = 0;
    clk_pos = 0;
    clk_len = step_len(0);
    for (t = 0; t < NTRK; t++)
        pend[t].left = -1;
    sched(0, 0);
    disp_pat = cur_pat;
    clk_step = 0;
    sched(1, clk_len);
}

static void clock_stop(void)
{
    uint32_t t;
    clk_run = 0;
    clk_step = -1;
    for (t = 0; t < NTRK; t++)
        pend[t].left = -1;
    for (t = 0; t < NVOICE; t++)             /* the song's notes let go; the keys' notes are the player's */
        if (vc[t].gate_left >= 0)
            vc[t].gate = 0;
}

/* The sound is made in chunks of CHUNK samples: the clock, the hits, pitch, filter and the shared wobble are worked out
 * once a chunk, the oscillators and filters run every sample. AGE does four things here: the voices drift further
 * apart, the whole mix wobbles together (a slow "wow", like a tape that has been stretched, and a faster flutter), the
 * filter darkens, and the mix is saturated and hissed (the rest of the tape stage comes in milestone 5). */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float mixl[APP_BLOCK], mixr[APP_BLOCK];
    static float wow1, wow2, wow3, flut, vib;            /* shared phases, in turns */
    static float db1l, db2l, db1r, db2r;                 /* the drum bus's filters */
    static float hs1, hs2, hs3, hgate;                   /* the hiss's filters, and its gate: open while sound is playing */
    static const float DPAN_L[NDRUM] = {1.0f, 0.95f, 0.75f, 1.0f}, DPAN_R[NDRUM] = {1.0f, 0.95f, 1.0f, 0.75f};
    sp_t spv[3];
    float dcents[NVOICE];
    uint32_t i, v, c, t;
    float gain = (float)master_q12 / 4096.0f * 8300000.0f;   /* MASTER, read once a block */
    float age = (float)g[G_AGE] / 100.0f;
    float wow_c = 60.0f * fm_exp2f(1.6f * fm_log2f(age + 0.0001f));      /* cents, shared: age ^ 1.6 */
    float flut_c = 10.0f * age * age;
    float drive = 1.0f + age * 4.0f, mk = (1.0f + age * 0.8f) / drive;   /* mk: unity for quiet sounds, a little more for loud */
    float hgate_to = 0.0f;
    float hiss_mod = 1.0f + 0.25f * fm_sin_turns(wow1 * 0.5f) + 0.15f * fm_sin_turns(wow3);   /* the hiss breathes with the tape */
    float hiss_amp = HISS_GAIN * fm_exp2f(2.8f * fm_log2f(age + 0.0001f));   /* age ^ 2.8: nothing at 0, barely there at 50, plain at 100 */
    for (i = 0; i < 3u; i++)
        sp_make(&spv[i], snd[i], age);
    while (ev_r != ev_w) {                   /* the main loop's requests */
        nev_t e = evq[ev_r];
        ev_r = (uint8_t)((ev_r + 1u) & 31u);
        if (e.kind == EV_KEY) {
            if (e.note < 0) {
                for (v = 0; v < NVOICE; v++)
                    if (vc[v].gate_left < 0)
                        vc[v].gate = 0;
            } else if (e.vel) {
                voice_on(e.note, e.vel, e.trk < 3u ? e.trk : 2u, -1);
            } else {
                voice_off(e.note);
            }
        } else if (e.kind == EV_AUDITION) {
            fire(e.trk, (uint32_t)e.note, e.vel);
        } else if (e.kind == EV_START) {
            clock_start();
        } else {
            clock_stop();
        }
    }
    midi_in();
    for (i = 0; i < n; i++)
        mixl[i] = mixr[i] = 0.0f;
    for (v = 0; v < NVOICE; v++) {           /* each voice's drift: a random walk, one step a block */
        voice_t *vo = &vc[v];
        const sp_t *p = &spv[vo->mt];
        float d;
        rnd = rnd * 1664525u + 1013904223u;
        vo->drift += (((float)(rnd >> 8) / 8388608.0f) - 1.0f - vo->drift) * p->drate;
        d = vo->drift * p->dnorm;
        dcents[v] = fm_clampf(d, -1.0f, 1.0f) * p->ddepth;
    }
    for (c = 0; c < n; c += CHUNK) {
        float shared, vibs;
        smp_now += CHUNK;
        for (t = 0; t < NTRK; t++)           /* hits that fall in this chunk */
            if (pend[t].left >= 0) {
                if (pend[t].left < (int32_t)CHUNK) {     /* due within this chunk (a hit is at most one chunk, 0.7 ms, late) */
                    fire(t, pend[t].var, pend[t].vel);
                    pend[t].left = -1;
                } else {
                    pend[t].left -= (int32_t)CHUNK;
                }
            }
        if (clk_run) {                       /* the clock */
            clk_pos += (int32_t)CHUNK;
            if (clk_pos >= clk_len) {
                clk_pos -= clk_len;
                gst++;
                clk_len = step_len(gst);
                disp_pat = cur_pat;
                clk_step = (int32_t)gst;
                sched(gst + 1u, clk_len - clk_pos);
            }
        }
        wow1 += 0.37f * (float)CHUNK / 44100.0f;
        wow2 += 0.91f * (float)CHUNK / 44100.0f;
        wow3 += 1.63f * (float)CHUNK / 44100.0f;
        flut += 7.3f * (float)CHUNK / 44100.0f;
        vib += 5.2f * (float)CHUNK / 44100.0f;
        wow1 -= fm_floorf(wow1);
        wow2 -= fm_floorf(wow2);
        wow3 -= fm_floorf(wow3);
        flut -= fm_floorf(flut);
        vib -= fm_floorf(vib);
        shared = wow_c * (0.5f * fm_sin_turns(wow1) + 0.3f * fm_sin_turns(wow2) + 0.2f * fm_sin_turns(wow3)) +
                 flut_c * fm_sin_turns(flut);
        vibs = fm_sin_turns(vib);
        for (v = 0; v < NVOICE; v++) {
            voice_t *vo = &vc[v];
            const sp_t *p;
            float inc, fc, a, amp, gl, gr, pp;
            uint32_t j;
            if (vo->note < 0)
                continue;
            p = &spv[vo->mt];
            if (vo->gate_left > 0) {         /* a step's note: its gate closes after its length */
                vo->gate_left -= (int32_t)CHUNK;
                if (vo->gate_left <= 0) {
                    vo->gate_left = 0;
                    vo->gate = 0;
                }
            }
            vo->pitch += ((float)vo->note - vo->pitch) * p->kp;
            inc = 440.0f * fm_exp2f(((vo->pitch - 69.0f) * 100.0f + dcents[v] + shared + vo->off + p->vib_c * vibs) / 1200.0f) / 44100.0f;
            fc = 60.0f * fm_exp2f(p->cut + (float)(vo->note - 60) / 24.0f + vo->env * p->fenv);
            if (fc > 7500.0f)                /* (the filter's resonance stays stable below this) */
                fc = 7500.0f;
            a = 1.0f - fm_exp2f(-9.0636f * fc / 44100.0f);   /* 2 pi fc / fs, in base 2 */
            amp = vo->vel * p->lvl * p->gcomp;
            pp = vo->pan * p->spread;
            gl = 0.75f * (1.0f - 0.5f * pp);
            gr = 0.75f * (1.0f + 0.5f * pp);
            for (j = 0; j < CHUNK; j++) {
                float s1, s2, o, x, y;
                if (vo->gate) {
                    if (vo->stage == 0) {
                        vo->env += (1.3f - vo->env) * p->ka;
                        if (vo->env >= 1.0f) {
                            vo->env = 1.0f;
                            vo->stage = 1;
                        }
                    } else {
                        vo->env += (p->sus - vo->env) * p->kd;
                    }
                } else {
                    vo->env += (0.0f - vo->env) * p->kr;
                }
                vo->ph1 += inc * p->r_up;
                if (vo->ph1 >= 1.0f)
                    vo->ph1 -= 1.0f;
                vo->ph2 += inc * p->r_dn;
                if (vo->ph2 >= 1.0f)
                    vo->ph2 -= 1.0f;
                vo->phs += inc * 0.5f;
                if (vo->phs >= 1.0f)
                    vo->phs -= 1.0f;
                s1 = (2.0f * vo->ph1 - 1.0f) * (1.0f - p->w) + (4.0f * fm_fabsf(vo->ph1 - 0.5f) - 1.0f) * p->w;
                s2 = (2.0f * vo->ph2 - 1.0f) * (1.0f - p->w) + (4.0f * fm_fabsf(vo->ph2 - 0.5f) - 1.0f) * p->w;
                o = (s1 + s2) * 0.5f + fm_sin_turns(vo->phs) * p->sublvl;
                x = o - p->kres * vo->lp2;
                vo->lp1 += (x - vo->lp1) * a;
                vo->lp2 += (vo->lp1 - vo->lp2) * a;
                y = vo->lp2 * vo->env * amp;
                mixl[c + j] += y * gl;
                mixr[c + j] += y * gr;
            }
            vo->lp1 = fm_flush(vo->lp1);
            vo->lp2 = fm_flush(vo->lp2);
            vo->env = fm_flush(vo->env);
            if (!vo->gate && vo->env < 0.0003f) {
                vo->note = -1;
                vo->env = 0.0f;
            }
        }
        {   /* the drums, summed and put through a bus low-pass (two poles) that closes as AGE rises: dull and a little furry */
            float dl[CHUNK], dr[CHUNK], kb = lp_coef(5200.0f - 2400.0f * age);
            uint32_t j;
            for (j = 0; j < CHUNK; j++)
                dl[j] = dr[j] = 0.0f;
            for (t = 0; t < NDRUM; t++) {
                dv_t *d = &dv[t];
                if (!d->on)
                    continue;
                for (j = 0; j < CHUNK; j++) {
                    float s = drum_sample(t, d);
                    dl[j] += s * DPAN_L[t];
                    dr[j] += s * DPAN_R[t];
                }
            }
            for (j = 0; j < CHUNK; j++) {
                db1l += (dl[j] - db1l) * kb;
                db2l += (db1l - db2l) * kb;
                db1r += (dr[j] - db1r) * kb;
                db2r += (db1r - db2r) * kb;
                mixl[c + j] += db2l;
                mixr[c + j] += db2r;
            }
            db1l = fm_flush(db1l);
            db2l = fm_flush(db2l);
            db1r = fm_flush(db1r);
            db2r = fm_flush(db2r);
        }
    }
    for (v = 0; v < NVOICE; v++)
        if (vc[v].note >= 0)
            hgate_to = 1.0f;
    for (t = 0; t < NDRUM; t++)
        if (dv[t].on)
            hgate_to = 1.0f;
    for (i = 0; i < n; i++) {
        float h, nz;
        hgate += (hgate_to - hgate) * (hgate_to > hgate ? 0.003f : 0.00009f);   /* the hiss follows the sound: in fast, out in a quarter second */
        gain_now += (gain - gain_now) * 0.004f;                  /* ~5 ms: turning MASTER does not click */
        rnd = rnd * 1664525u + 1013904223u;                      /* hiss: noise between about 300 Hz and 2 kHz, soft at both ends */
        nz = ((float)(rnd >> 8) / 8388608.0f) - 1.0f;
        hs1 += (nz - hs1) * 0.22f;
        hs2 += (hs1 - hs2) * 0.22f;
        hs3 += (hs2 - hs3) * 0.04f;                              /* and its slow part taken away (about 300 Hz) */
        h = (hs2 - hs3) * hiss_amp * hiss_mod * hgate;
        /* AGE drives the mix into a soft clip (the tape's saturation): the quiet parts stay as they are, the loud parts
         * flatten and grow harmonics; a little makeup keeps the level */
        lr[2 * i] = (int32_t)((fm_tanhf(mixl[i] * drive) * mk + h) * gain_now);
        lr[2 * i + 1] = (int32_t)((fm_tanhf(mixr[i] * drive) * mk + h * 0.8f) * gain_now);
    }
}

void app_panic(void)
{
    uint32_t v;
    voice_note = -1;
    ev_r = ev_w;
    clk_run = 0;
    clk_step = -1;
    for (v = 0; v < NTRK; v++)
        pend[v].left = -1;
    for (v = 0; v < NDRUM; v++)
        dv[v].on = 0;
    for (v = 0; v < NVOICE; v++) {
        vc[v].note = -1;
        vc[v].env = 0.0f;
        vc[v].gate = 0;
        vc[v].gate_left = 0;
    }
}

/* --------------------------------------------------------------- settings --- */
static void settings_defaults(void)
{
    set.magic = SET_MAGIC;
    set.octave = 0;
    set.wave = 0;
    set.ble_off = 0;
}

static void settings_apply(void)         /* the saved settings in use: the MELODY track's preset */
{
    preset_load(2, set.wave);
}

static void settings_load(void)          /* the saved settings, or the defaults when there are none or they are wrong */
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.octave < -2 || set.octave > 2 || set.wave >= NPRESET || set.ble_off > 1u)
        settings_defaults();
    settings_apply();
}

void app_init(void)
{
    steps_init();
    globals_init();
    preset_load(0, 2);
    preset_load(1, 1);
    settings_load();
    play_mt = 2;
    clock_stop();                            /* nothing waiting, nothing running (a zero would mean a hit due now) */
    want_pat = 0;
}

/* --------------------------------------------------------------------- UI --- */
static struct {
    char msg[2][24];                     /* a short message over the header */
    uint32_t msg_until;
    uint32_t keys, btn;                  /* held at the last input */
    uint8_t vel[NKEYS], prs[NKEYS];      /* each key's last velocity, and its pressure while held */
    int32_t last_key;                    /* the key pressed last */
    int32_t turns[NE];                   /* detents since boot, per encoder */
    uint32_t turned_at[NE];
    uint8_t scr, page;                   /* the screen and its page */
    uint8_t mode;                        /* 0 PLAY (the keys play), 1 STEP (the keys edit steps) */
    uint8_t trk;                         /* the selected track, 0..7 */
    uint8_t mtrk;                        /* the melodic track shown on the sound pages, 0..2 */
    uint8_t pat;                         /* the pattern, 0..15 */
    uint8_t playing, rec;
    uint8_t play_dn, play_g;             /* PLAY held; a gesture (PLAY + REC) used it */
    int8_t held;                         /* the step key held, -1 none */
    uint8_t held_edit;                   /* a knob turned while it was held */
    uint8_t clip_full;
    uint32_t play_t0, anim_t;
    uint8_t redraw;
} ui;

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)     /* signed, no padding */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void sint_text(int32_t v, char *b)    /* with a plus sign */
{
    if (v >= 0)
        *b++ = '+';
    int_text(v, b);
}

static void note_name(int32_t note, char *b)
{
    char o[12];
    b[0] = 0;
    text_cat(b, ROOT_NAME[note % 12]);
    int_text(note / 12 - 1, o);
    text_cat(b, o);
}

static int same_text(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static int is_melodic(int32_t t) { return t >= 4 && t <= 6; }
/* what each drum step's sound number means: KICK DEEP/SHORT, SNARE FULL/GHOST, HATS CLOSED/OPEN, PERC the five */
static const uint8_t VAR_N[4] = {2, 2, 2, 5};
static const char *const VAR_NAME[4][5] = {{"DEEP", "SHRT"}, {"FULL", "GHST"}, {"CLSD", "OPEN"}, {"RIM", "CLAP", "TOM", "SHKR", "BELL"}};
static void audition(int32_t t, const step_t *st) { ev_push(EV_AUDITION, (uint32_t)t, st->note, st->vel); }

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {                          /* and to a screen reader (announce.c, fm1-reader) */
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

/* the pages of the current screen, and a parameter's place and words */
static int32_t npages(int32_t scr) { return (scr == SC_SOUND && ui.trk < 4) ? 1 : SCR_PAGES[scr]; }
static const page_t *pages_of(int32_t scr)
{
    switch (scr) {
    case SC_SOUND:
        return ui.trk < 4 ? DRUM_PG : SOUND_PG;
    case SC_FX:
        return FX_PG;
    case SC_GLO:
        return GLO_PG;
    case SC_SCALE:
        return SCALE_PG;
    default:
        return 0;
    }
}
static uint8_t *par_ptr(int32_t scr, int32_t pg, int32_t i)
{
    switch (scr) {
    case SC_SOUND:
        return ui.trk < 4 ? &drum[ui.trk][i] : &snd[ui.mtrk][pg * 4 + i];
    case SC_FX:
        return pg == 0 ? &snd[ui.mtrk][16 + i] : &g[G_FX0 + i];
    case SC_GLO:
        return pg == 0 ? &g[i] : &g[G_TDRIFT + i];
    case SC_SCALE:
        return &g[G_ROOT + i];
    default:
        return 0;
    }
}
static void par_text(const par_t *p, uint32_t v, char *b)
{
    if (p->words)
        text_cat(b, p->words[v - p->lo]);
    else {
        char n[12];
        int_text((int32_t)v, n);
        text_cat(b, n);
    }
}

/* the home screen's four knobs */
static const struct {
    const char *name;
    uint8_t idx, hi;
} HOME_K[4] = {{"AGE", G_AGE, 100}, {"SWING", G_SWING, 75}, {"ECHO", G_ECHO, 100}, {"REVERB", G_REVERB, 100}};

static void screen_text(char *t)             /* the whole screen in words, for a screen reader */
{
    char v[24];
    uint32_t i;
    t[0] = 0;
    text_cat(t, APP_NAME ". ");
    text_cat(t, SCR_NAME[ui.scr]);
    text_cat(t, ". ");
    if (ui.mode)
        text_cat(t, "STEP MODE. ");
    text_cat(t, "TRACK ");
    text_cat(t, TRK_NAME[ui.trk]);
    text_cat(t, ". ");
    if (ui.scr == SC_HOME) {
        for (i = 0; i < 4u; i++) {
            text_cat(t, HOME_K[i].name);
            text_cat(t, " ");
            int_text(g[HOME_K[i].idx], v);
            text_cat(t, v);
            text_cat(t, ". ");
        }
    } else if (pages_of(ui.scr)) {
        const page_t *pg = &pages_of(ui.scr)[ui.page];
        text_cat(t, pg->name);
        text_cat(t, ". ");
        if (!pg->n)
            text_cat(t, "SOON. ");
        for (i = 0; i < pg->n; i++) {
            v[0] = 0;
            par_text(&pg->p[i], *par_ptr(ui.scr, ui.page, (int32_t)i), v);
            text_cat(t, pg->p[i].name);
            text_cat(t, " ");
            text_cat(t, v);
            text_cat(t, pg->p[i].live ? ". " : " SOON. ");
        }
    } else if (ui.scr != SC_STEP) {
        text_cat(t, "SOON");
    }
}

/* a screen reader that has just started listening (or asks) hears the whole screen */
static void speak(void)
{
    char t[200];
    if (ann_on() && ann_where()) {
        screen_text(t);
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

static void octave_text(char *t) { sint_text(set.octave, t); }

static void octave_step(int32_t d)
{
    int32_t o = clamp(set.octave + d, -2, 2);
    char t[4];
    if (o == set.octave)
        return;
    all_notes_off();                         /* a key held across the change would not find its note off */
    set.octave = (int8_t)o;
    set_dirty = 1;
    octave_text(t);
    app_say("OCTAVE", t);
}

int template_ble_off(void) { return 0; }

/* ------------------------------------------------------------- editing --- */
static void goto_screen(int32_t scr, int32_t pg)
{
    ui.scr = (uint8_t)scr;
    ui.page = (uint8_t)pg;
    ui.redraw = 1;
    if (pages_of(scr))
        app_say(SCR_NAME[scr], pages_of(scr)[pg].name);
    else
        app_say(SCR_NAME[scr], "");
}

static void select_track(int32_t t)
{
    ui.trk = (uint8_t)t;
    if (ui.page >= npages(ui.scr))
        ui.page = 0;
    if (is_melodic(t)) {
        ui.mtrk = (uint8_t)(t - 4);
        play_mt = ui.mtrk;
        all_notes_off();
    }
    ui.redraw = 1;
    app_say("TRACK", TRK_NAME[t]);
}

static void set_mode(int32_t m)
{
    ui.mode = (uint8_t)m;
    ui.held = -1;
    all_notes_off();
    if (m) {
        ui.scr = SC_STEP;
        ui.page = 0;
    } else if (ui.scr == SC_STEP) {
        ui.scr = SC_HOME;
    }
    ui.redraw = 1;
    app_say("MODE", m ? "STEP" : "PLAY");
}

static int32_t knob_step(int32_t lo, int32_t hi)   /* detents to units: 0..100 goes by 5 (20 detents end to end), 0..127 by 4 */
{
    return hi == 127 ? 4 : (hi == 100 && lo == 0) ? 5 : 1;
}

static void param_turn(const par_t *p, uint8_t *v, int32_t e)
{
    char t[24] = "";
    int32_t stp = knob_step(p->lo, p->hi);
    *v = (uint8_t)clamp((int32_t)*v + e * stp, p->lo, p->hi);
    par_text(p, *v, t);
    if (!p->live)
        text_cat(t, " SOON");
    app_say(p->name, t);
}

static void step_turn(int32_t knob, int32_t e)   /* the held step, by K1..K4 */
{
    step_t *st;
    char t[24];
    if (ui.trk >= NTRK || ui.held < 0)
        return;
    st = &pat[ui.pat][ui.trk][ui.held];
    st->on = 1;
    ui.held_edit = 1;
    if (knob == 0) {
        if (is_melodic(ui.trk) || ui.trk == 7) {
            st->note = (uint8_t)clamp((int32_t)st->note + e, 24, 108);
            note_name(st->note, t);
            app_say("NOTE", t);
            audition(ui.trk, st);
        } else if (ui.trk < 4) {
            st->note = (uint8_t)clamp((int32_t)st->note + e, 0, (int32_t)VAR_N[ui.trk] - 1);
            app_say("SOUND", VAR_NAME[ui.trk][st->note]);
            audition(ui.trk, st);
        } else {
            st->note = 0;
        }
    } else if (knob == 1) {
        st->vel = (uint8_t)clamp((int32_t)st->vel + e * 2, 1, 127);
        int_text(st->vel, t);
        app_say("VELOCITY", t);
    } else if (knob == 2) {
        st->prob = (uint8_t)clamp((int32_t)st->prob + e * 5, 0, 100);
        int_text(st->prob, t);
        text_cat(t, "%");
        app_say("PROBABILITY", t);
    } else {
        st->micro = (int8_t)clamp((int32_t)st->micro + e * 2, -50, 50);
        sint_text(st->micro, t);
        text_cat(t, "%");
        app_say("TIMING", t);
    }
}

static void knob_turn(int32_t knob, int32_t e)   /* K1..K4 */
{
    if (ui.mode && ui.held >= 0 && ui.scr == SC_STEP) {
        step_turn(knob, e);
        return;
    }
    if (ui.scr == SC_HOME) {
        uint8_t *v = &g[HOME_K[knob].idx];
        char t[8];
        int32_t lo = HOME_K[knob].idx == G_SWING ? 50 : 0;
        *v = (uint8_t)clamp((int32_t)*v + e * knob_step(lo, HOME_K[knob].hi), lo, HOME_K[knob].hi);
        int_text(*v, t);
        app_say(HOME_K[knob].name, t);
    } else if (pages_of(ui.scr) && knob < pages_of(ui.scr)[ui.page].n) {
        param_turn(&pages_of(ui.scr)[ui.page].p[knob], par_ptr(ui.scr, ui.page, knob), e);
    } else {
        app_say(ui.scr == SC_STEP ? "HOLD A STEP" : "SOON", "");
    }
}

static int32_t step_of_key(uint32_t k)       /* the white key's step 0..15, or -1 */
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS;
    uint32_t i;
    for (i = 0; i < 16u; i++)
        if (WK[i] == k)
            return (int32_t)i;
    return -1;
}
static int32_t black_of_key(uint32_t k)      /* the black key's number 0..10, or -1 */
{
    static const uint8_t BK[11] = PLAT_BLACK_KEYS;
    uint32_t i;
    for (i = 0; i < 11u; i++)
        if (BK[i] == k)
            return (int32_t)i;
    return -1;
}

static void step_key_down(uint32_t k)
{
    int32_t s = step_of_key(k), b = black_of_key(k);
    if (s >= 0) {
        step_t *st = &pat[ui.pat][ui.trk][s];
        st->on = (uint8_t)!st->on;
        if (st->on)
            audition(ui.trk, st);            /* hear what you put in */
        ui.held = (int8_t)s;
        ui.held_edit = 0;
        ui.redraw = 1;
    } else if (b >= 0 && b < 8) {
        select_track(b);
    } else if (b == 8) {
        uint32_t i;
        for (i = 0; i < NSTEP; i++)
            clip[i] = pat[ui.pat][ui.trk][i];
        ui.clip_full = 1;
        app_say("COPY", TRK_NAME[ui.trk]);
    } else if (b == 9) {
        if (ui.clip_full) {
            uint32_t i;
            for (i = 0; i < NSTEP; i++)
                pat[ui.pat][ui.trk][i] = clip[i];
            app_say("PASTE", TRK_NAME[ui.trk]);
        } else {
            app_say("PASTE", "NOTHING COPIED");
        }
    } else if (b == 10) {
        uint32_t i;
        for (i = 0; i < NSTEP; i++)
            pat[ui.pat][ui.trk][i].on = 0;
        app_say("CLEAR", TRK_NAME[ui.trk]);
    }
    ui.redraw = 1;
}

static void button_down(uint32_t k, uint32_t btn)
{
    if (k == B_OCTDN || k == B_OCTUP) {
        if ((btn >> B_OCTDN & 1u) && (btn >> B_OCTUP & 1u))
            return;                          /* both: fm1-base's own gestures */
        octave_step(k == B_OCTDN ? -1 : 1);
    } else if (k == B_HOME) {
        goto_screen(ui.scr == SC_HOME ? SC_SONG : SC_HOME, 0);   /* HOME twice: the song */
    } else if (k == B_EDIT) {
        goto_screen(SC_SOUND, 0);
    } else if (k == B_ENV) {
        goto_screen(SC_SOUND, 1);
    } else if (k == B_LFO) {
        goto_screen(SC_SOUND, 2);
    } else if (k == B_FX) {
        goto_screen(SC_FX, 0);
    } else if (k == B_GLO) {
        goto_screen(SC_GLO, 0);
    } else if (k == B_SEL) {
        goto_screen(SC_SCALE, 0);
    } else if (k == B_ARP) {
        goto_screen(SC_ARP, 0);
        app_say("ARP", "SOON");
    } else if (k == B_SEQ) {
        set_mode(!ui.mode);
    } else if (k == B_PLAY) {
        ui.play_dn = 1;
        ui.play_g = (uint8_t)((btn >> B_REC) & 1u);
        if (ui.play_g)
            app_say("TAPE STOP", "SOON");
    } else if (k == B_REC) {
        if (ui.play_dn) {
            ui.play_g = 1;
            app_say("TAPE STOP", "SOON");
        } else {
            ui.rec = (uint8_t)!ui.rec;
            app_say("REC", ui.rec ? "ARMED" : "OFF");
        }
    } else if (k == B_SAVE) {
        ui.scr = SC_SAVE;
        ui.page = 0;
        if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
            set_dirty = 0;
            app_say("SAVED", "");
        } else {
            app_say("SAVE", "FAILED");
        }
    }
}

static void button_up(uint32_t k)
{
    if (k == B_PLAY && ui.play_dn) {
        ui.play_dn = 0;
        if (!ui.play_g) {
            ui.playing = (uint8_t)!ui.playing;
            ev_push(ui.playing ? EV_START : EV_STOP, 0, 0, 0);
            app_say(ui.playing ? "PLAY" : "STOP", "");
        }
    }
}

static void encoder_turn(uint32_t k, int32_t e)
{
    if (k == EN_SELECT) {
        if (ui.scr == SC_HOME) {             /* HOME has no pages: SELECT picks the track */
            select_track((ui.trk + (e > 0 ? 1 : NTRK - 1)) % NTRK);
        } else if (ui.scr == SC_STEP) {      /* SELECT sets this track's length: tracks of different lengths drift against each other */
            uint8_t *ln = &plen[ui.pat][ui.trk];
            char t[8];
            *ln = (uint8_t)clamp((int32_t)*ln + e, 1, NSTEP);
            int_text(*ln, t);
            app_say("LENGTH", t);
        } else if (npages(ui.scr) > 1) {
            int32_t n = npages(ui.scr);
            ui.page = (uint8_t)((ui.page + (e > 0 ? 1 : n - 1)) % n);
            ui.redraw = 1;
            app_say(SCR_NAME[ui.scr], pages_of(ui.scr)[ui.page].name);
        } else {
            app_say("SELECT", "SOON");
        }
    } else if (k == EN_ALGO) {
        app_say("ENGINE", "FM SOON");
    } else if (k == EN_PRESET) {
        char t[8];
        if (ui.scr == SC_HOME) {
            ui.pat = (uint8_t)clamp((int32_t)ui.pat + e, 0, NPAT - 1);
            want_pat = ui.pat;               /* a running song moves to it at the next bar */
            int_text(ui.pat + 1, t);
            app_say("PATTERN", t);
        } else if (is_melodic(ui.trk)) {
            int32_t p = clamp((int32_t)pre[ui.mtrk] + e, 0, NPRESET - 1);
            preset_load(ui.mtrk, p);
            if (ui.mtrk == 2) {              /* MELODY's preset is what SAVE keeps for now */
                set.wave = (uint8_t)p;
                set_dirty = 1;
            }
            app_say("PRESET", PRESET[p].name);
        } else if (ui.trk < 4) {
            app_say("KIT", "DUST");
        } else {
            app_say("KIT", "SOON");
        }
    } else {
        knob_turn((int32_t)k - EN_K1, e);
    }
}

static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    touch_poll();                            /* the sensed keys' presses, velocities and pressure */
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {            /* key 0 is F3 (MIDI 53) */
        uint32_t bit = 1u << k, v;
        int32_t note = 53 + (int32_t)k + 12 * set.octave;
        if ((keys & bit) && !(ui.keys & bit)) {
            v = touch_vel(k);
            ui.vel[k] = (uint8_t)v;
            ui.prs[k] = 0;
            ui.last_key = (int32_t)k;
            if (ui.mode) {
                step_key_down(k);
            } else {
                note_on(note, v);
                plat_midi_send(0x09u | 0x90u << 8 | (uint32_t)note << 16 | v << 24, TO_USB);
            }
        } else if (!(keys & bit) && (ui.keys & bit)) {
            ui.prs[k] = 0;
            if (ui.mode) {
                if (ui.held >= 0 && step_of_key(k) == ui.held) {
                    ui.held = -1;
                    ui.redraw = 1;
                }
            } else {
                note_off(note);
                plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)note << 16, TO_USB);
            }
        } else if ((keys & bit) && touch_pressure(k) != ui.prs[k]) {   /* pressure: poly aftertouch */
            ui.prs[k] = touch_pressure(k);
            ui.redraw = 1;
            if (!ui.mode)
                plat_midi_send(0x0Au | 0xA0u << 8 | (uint32_t)note << 16 | (uint32_t)ui.prs[k] << 24, TO_USB);
        }
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if ((btn & bit) && !(ui.btn & bit))
            button_down(k, btn);
        else if (!(btn & bit) && (ui.btn & bit))
            button_up(k);
    }
    for (k = 0; k < NE; k++) {               /* an encoder turned */
        if ((e = plat_enc((int)k)) == 0)
            continue;
        ui.turns[k] += e;
        ui.turned_at[k] = plat_ms();
        ui.redraw = 1;
        encoder_turn(k, e);
    }
    if (keys != ui.keys || btn != ui.btn)
        ui.redraw = 1;
    ui.keys = keys;
    ui.btn = btn;
    {   /* the lights: the screen's button, the mode, the transport; in STEP mode the keys of the steps that are on */
        static const uint8_t SCR_BTN[NSC] = {B_HOME, B_SEQ, B_EDIT, B_FX, B_GLO, B_HOME, B_SAVE, B_SEL, B_ARP};
        uint32_t lit = btn | 1u << SCR_BTN[ui.scr], kl = keys;
        static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
        if (ui.mode)
            lit |= 1u << B_SEQ;
        if (ui.rec)
            lit |= 1u << B_REC;
        if (set_dirty)
            lit |= 1u << B_SAVE;
        if (ui.playing)
            lit |= LED_PLAY_GREEN;
        if (ui.mode) {
            for (k = 0; k < NSTEP; k++)
                if (pat[ui.pat][ui.trk][k].on)
                    kl |= 1u << WK[k];
            kl |= 1u << BK[ui.trk];
        }
        plat_glow(1);                        /* the unlit buttons glow, readable in the dark */
        plat_leds(lit, kl);
    }
}

void app_input_only(void) { input(); }

/* ---------------------------------------------------------------- drawing --- */
static uint16_t mix565(uint16_t a, uint16_t b, int32_t pb)   /* a towards b, pb percent */
{
    int32_t ra = a >> 11, ga = (a >> 5) & 63, ba = a & 31, rb = b >> 11, gb = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)((((ra * (100 - pb) + rb * pb) / 100) << 11) | (((ga * (100 - pb) + gb * pb) / 100) << 5) |
                      ((ba * (100 - pb) + bb * pb) / 100));
}

static void text_r(int32_t rx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(rx - text_w(f, s), y, f, s, c);
}
static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}
static void frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x, y, w, 1, c);
    cv_rect(x, y + h - 1, w, 1, c);
    cv_rect(x, y, 1, h, c);
    cv_rect(x + w - 1, y, 1, h, c);
}

static int32_t playhead_of(int32_t t)        /* the step this track is sounding, -1 when stopped or showing another pattern */
{
    int32_t cs = clk_step;
    if (!ui.playing || cs < 0 || disp_pat != ui.pat)
        return -1;
    return cs % (int32_t)plen[ui.pat][t];
}

static void head(uint32_t now)
{
    cv_rect(0, 0, 240, 28, C_PANEL);
    cv_rect(0, 28, 240, 1, C_RULE);
    if (now < ui.msg_until) {
        int32_t x = cv_text(8, 4, &FONT_B, ui.msg[0], C_TEXT);
        cv_text(x + 8, 4, &FONT_B, ui.msg[1], C_MUSTARD);
        return;
    }
    cv_text(8, 4, &FONT_B, APP_NAME, C_MUSTARD);
    text_r(232, 3, &FONT_XS, ui.mode ? "STEP MODE" : "PLAY MODE", ui.mode ? C_ORANGE : C_TEAL);
    text_r(232, 15, &FONT_XS, ui.playing ? "RUNNING" : "STOPPED", ui.playing ? C_TEAL : C_MUTE);
    if (ui.rec)
        cv_text(112, 8, &FONT_XS, "REC", C_ORANGE);
}

static void foot_label(int32_t i, const char *name, const char *val, uint16_t vc2)
{
    int32_t x = 4 + i * 58;
    cv_rect(x, 190, 56, 46, C_PANEL);
    text_c(x + 28, 194, &FONT_XS, name, C_MUTE);
    text_c(x + 28, 210, &FONT_B, val, vc2);
}

static void draw_dial(int32_t cx, int32_t cy, int32_t r, uint32_t now)
{
    int32_t i, n = (int32_t)g[G_AGE] * 24 / 100;
    float t = (float)now / 1000.0f, v = (float)g[G_AGE] / 100.0f;
    float wob = (0.018f * fm_sinf(t * 1.7f) + 0.010f * fm_sinf(t * 4.3f + 1.0f)) * (0.3f + v);
    float a = 0.75f * 3.14159265f + (v + wob) * 1.5f * 3.14159265f;
    for (i = 0; i <= 24; i++) {              /* the ring: lit up to AGE */
        float b = 0.75f * 3.14159265f + (float)i / 24.0f * 1.5f * 3.14159265f;
        int32_t x = cx + (int32_t)(fm_cosf(b) * (float)r), y = cy + (int32_t)(fm_sinf(b) * (float)r);
        cv_rect(x - 1, y - 1, 3, 3, i <= n ? mix565(C_MUSTARD, C_ORANGE, i * 100 / 24) : C_RULE);
    }
    cv_line(cx, cy, cx + (int32_t)(fm_cosf(a) * (float)(r - 5)), cy + (int32_t)(fm_sinf(a) * (float)(r - 5)), C_TEXT);
    cv_rect(cx - 2, cy - 2, 5, 5, C_TEXT);
}

static void draw_home(uint32_t now)
{
    char t[24], u[12];
    uint32_t i, s;
    static const char *const AGEWORD[4] = {"CLEAN RECORDING", "WORN IN", "A TIRED PROJECTOR", "FOUND IN A LOFT"};
    int_text(g[G_TEMPO], t);
    text_cat(t, " BPM");
    cv_text(8, 33, &FONT_XS, t, C_TEXT);
    int_text(ui.pat + 1, u);
    t[0] = 0;
    text_cat(t, "PATTERN ");
    text_cat(t, u);
    text_c(94, 33, &FONT_XS, t, C_TEXT);
    build_text(t);
    text_r(232, 33, &FONT_XS, t, C_MUTE);
    for (i = 0; i < NTRK; i++) {             /* the lanes */
        int32_t y = 47 + (int32_t)i * 11;
        cv_text(8, y - 1, &FONT_XS, TRK_SHORT[i], i == ui.trk ? C_TEXT : C_MUTE);
        if (i == ui.trk)
            cv_rect(2, y + 1, 3, 6, TRK_COL[i]);
        for (s = 0; s < NSTEP; s++) {
            const step_t *st = &pat[ui.pat][i][s];
            uint16_t c = st->on ? mix565(C_BG, TRK_COL[i], 45 + st->prob * 55 / 100) : C_RULE;
            if (s >= plen[ui.pat][i])        /* past this track's length: it never plays there */
                c = mix565(C_BG, C_RULE, 35);
            else if ((int32_t)s == playhead_of((int32_t)i))
                c = st->on ? C_TEXT : C_MUTE;
            cv_rect(46 + (int32_t)s * 12, y, 10, 8, c);
        }
    }
    draw_dial(34, 158, 22, now);
    cv_text(68, 140, &FONT_XS, "AGE", C_MUTE);
    int_text(g[G_AGE], t);
    cv_text(68, 152, &FONT_B, t, C_MUSTARD);
    cv_text(68, 172, &FONT_XS, AGEWORD[g[G_AGE] / 26 > 3 ? 3 : g[G_AGE] / 26], C_TEXT);
    t[0] = 0;
    text_cat(t, "TRACK ");
    text_cat(t, TRK_NAME[ui.trk]);
    text_r(232, 140, &FONT_XS, t, TRK_COL[ui.trk]);
    for (i = 0; i < 4u; i++) {
        int_text(g[HOME_K[i].idx], t);
        foot_label((int32_t)i, HOME_K[i].name, t, C_MUSTARD);
    }
}

static void draw_step(void)
{
    char t[24];
    uint32_t i;
    int32_t ph = playhead_of(ui.trk);
    uint16_t col = TRK_COL[ui.trk];
    t[0] = 0;
    text_cat(t, TRK_NAME[ui.trk]);
    cv_text(8, 33, &FONT_S, t, col);
    {
        char n[12];
        int_text(plen[ui.pat][ui.trk], n);
        t[0] = 0;
        text_cat(t, "LEN ");
        text_cat(t, n);
        text_c(130, 36, &FONT_XS, t, C_MUTE);
        int_text(ui.pat + 1, n);
        t[0] = 0;
        text_cat(t, "PATTERN ");
        text_cat(t, n);
        text_r(232, 33, &FONT_XS, t, C_TEXT);
    }
    for (i = 0; i < NSTEP; i++) {
        const step_t *st = &pat[ui.pat][ui.trk][i];
        int32_t x = 8 + (int32_t)(i % 8u) * 28, y = 54 + (int32_t)(i / 8u) * 40;
        uint16_t c = st->on ? mix565(C_BG, col, 40 + st->prob * 60 / 100) : C_RULE;
        if (i >= plen[ui.pat][ui.trk])
            c = mix565(C_BG, C_RULE, 35);
        cv_rect(x, y, 26, 34, c);
        if (st->on) {
            if (is_melodic(ui.trk) || ui.trk == 7)
                note_name(st->note, t);
            else
                t[0] = 0, text_cat(t, VAR_NAME[ui.trk][st->note < VAR_N[ui.trk] ? st->note : 0]);
            text_c(x + 13, y + 4, &FONT_XS, t, C_BG);
        }
        int_text((int32_t)i + 1, t);
        cv_text(x + 3, y + 22, &FONT_XS, t, st->on ? C_BG : C_MUTE);
        if ((int32_t)i == ui.held)
            frame(x - 1, y - 1, 28, 36, C_TEXT);
        if ((int32_t)i == ph)
            cv_rect(x, y + 36, 26, 2, C_TEXT);
    }
    if (ui.held >= 0) {                      /* the held step's values */
        const step_t *st = &pat[ui.pat][ui.trk][ui.held];
        static const char *const LBL_M[4] = {"NOTE", "VELOCITY", "PROBABILITY", "TIMING"};
        static const char *const LBL_D[4] = {"SOUND", "VELOCITY", "PROBABILITY", "TIMING"};
        for (i = 0; i < 4u; i++) {
            int32_t x = 4 + (int32_t)i * 58;
            const char *l = (is_melodic(ui.trk) || ui.trk == 7) ? LBL_M[i] : LBL_D[i];
            if (i == 0) {
                if (is_melodic(ui.trk) || ui.trk == 7)
                    note_name(st->note, t);
                else
                    t[0] = 0, text_cat(t, VAR_NAME[ui.trk][st->note < VAR_N[ui.trk] ? st->note : 0]);
            } else if (i == 1)
                int_text(st->vel, t);
            else if (i == 2) {
                int_text(st->prob, t);
                text_cat(t, "%");
            } else {
                sint_text(st->micro, t);
                text_cat(t, "%");
            }
            cv_rect(x, 134, 56, 40, C_PANEL);
            text_c(x + 28, 138, &FONT_XS, l, C_MUTE);
            text_c(x + 28, 154, &FONT_B, t, C_MUSTARD);
        }
    } else {
        text_c(120, 136, &FONT_XS, "HOLD A STEP KEY AND TURN K1 TO K4", C_MUTE);
        text_c(120, 150, &FONT_XS, "SELECT: LENGTH", C_RULE);
    }
    for (i = 0; i < NTRK; i++) {             /* the tracks: the black keys 1 to 8 */
        int32_t x = 4 + (int32_t)i * 29;
        cv_rect(x, 182, 27, 14, i == ui.trk ? TRK_COL[i] : C_PANEL);
        text_c(x + 13, 184, &FONT_XS, TRK_SHORT[i], i == ui.trk ? C_BG : C_MUTE);
    }
    text_c(120, 202, &FONT_XS, "BLACK KEYS 1 TO 8: TRACK", C_MUTE);
    text_c(120, 216, &FONT_XS, "9 COPY    10 PASTE    11 CLEAR", C_MUTE);
}

static void draw_params(void)
{
    const page_t *pg = &pages_of(ui.scr)[ui.page];
    char t[48];
    uint32_t i, np = (uint32_t)npages(ui.scr);
    t[0] = 0;
    text_cat(t, SCR_NAME[ui.scr]);
    if (!same_text(SCR_NAME[ui.scr], pg->name)) {
        text_cat(t, " ");
        text_cat(t, pg->name);
    }
    cv_text(8, 32, &FONT_S, t, C_TEXT);
    if (ui.scr == SC_SOUND || (ui.scr == SC_FX && ui.page == 0)) {
        t[0] = 0;
        if (ui.scr == SC_SOUND && ui.trk < 4) {
            text_cat(t, TRK_NAME[ui.trk]);
            text_cat(t, " DUST");
            text_r(232, 36, &FONT_XS, t, TRK_COL[ui.trk]);
        } else {
            text_cat(t, TRK_NAME[ui.mtrk + 4]);
            text_cat(t, " ");
            text_cat(t, PRESET[pre[ui.mtrk]].name);
            text_r(232, 36, &FONT_XS, t, TRK_COL[ui.mtrk + 4]);
        }
    }
    if (!pg->n) {                            /* a page that is only SOON */
        text_c(120, 84, &FONT_L, "SOON", C_MUSTARD);
        text_c(120, 122, &FONT_XS, "THE RENDER LOAD, MEASURED, ARRIVES WITH", C_MUTE);
        text_c(120, 134, &FONT_XS, "MILESTONE 3 (THE SECOND CORE)", C_MUTE);
        build_text(t);
        text_c(120, 160, &FONT_XS, "BUILD", C_MUTE);
        text_c(120, 172, &FONT_B, t, C_MUSTARD);
    }
    for (i = 0; i < pg->n; i++) {
        const par_t *p = &pg->p[i];
        uint32_t v = *par_ptr(ui.scr, ui.page, (int32_t)i);
        int32_t y = 54 + (int32_t)i * 32, w;
        t[0] = 0;
        par_text(p, v, t);
        int32_t x = cv_text(10, y, &FONT_XS, p->name, C_MUTE);
        if (!p->live)
            cv_text(x + 8, y, &FONT_XS, "SOON", C_ORANGE);
        text_r(230, y - 4, &FONT_B, t, p->live ? C_MUSTARD : C_MUTE);
        if (!p->words) {                     /* a bar for a number, none for a choice of words */
            cv_rect(10, y + 16, 220, 5, C_PANEL);
            w = (int32_t)(v - p->lo) * 220 / (int32_t)(p->hi - p->lo);
            cv_rect(10, y + 16, w, 5, p->live ? C_TEAL : C_RULE);
        }
    }
    for (i = 0; i < np; i++) {               /* the page tabs: SELECT */
        int32_t pitch = 224 / (int32_t)np, x = 8 + (int32_t)i * pitch;
        cv_rect(x, 196, pitch - 4, 14, i == ui.page ? C_MUSTARD : C_PANEL);
        text_c(x + (pitch - 4) / 2, 198, &FONT_XS, pages_of(ui.scr)[i].name, i == ui.page ? C_BG : C_MUTE);
    }
    if (np > 1)
        text_c(120, 218, &FONT_XS, "SELECT: PAGE    K1 TO K4: VALUES", C_MUTE);
    else
        text_c(120, 218, &FONT_XS, "K1 TO K4: VALUES", C_MUTE);
}

static void draw_soon(void)
{
    char t[40];
    uint32_t i;
    cv_text(8, 32, &FONT_S, SCR_NAME[ui.scr], C_TEXT);
    text_c(120, 70, &FONT_L, "SOON", C_MUSTARD);
    if (ui.scr == SC_SONG) {
        text_c(120, 112, &FONT_XS, "THE SONG: A CHAIN OF PATTERNS WITH REPEATS", C_MUTE);
        text_c(120, 126, &FONT_XS, "ARRIVES WITH MILESTONE 8", C_MUTE);
        for (i = 0; i < 8u; i++) {
            cv_rect(10 + (int32_t)i * 28, 156, 26, 22, C_PANEL);
            int_text((int32_t)i + 1, t);
            text_c(23 + (int32_t)i * 28, 162, &FONT_XS, t, C_RULE);
        }
        text_c(120, 196, &FONT_XS, "HOME AGAIN: BACK TO HOME", C_MUTE);
    } else if (ui.scr == SC_SAVE) {
        text_c(120, 112, &FONT_XS, "PROJECT SLOTS ARRIVE WITH MILESTONE 8", C_MUTE);
        text_c(120, 126, &FONT_XS, "FOR NOW SAVE KEEPS THE OCTAVE AND THE", C_MUTE);
        text_c(120, 138, &FONT_XS, "MELODY PRESET", C_MUTE);
        for (i = 0; i < 4u; i++) {
            cv_rect(10, 156 + (int32_t)i * 18, 220, 16, C_PANEL);
            t[0] = 0;
            text_cat(t, "SLOT ");
            {
                char n[12];
                int_text((int32_t)i + 1, n);
                text_cat(t, n);
            }
            cv_text(16, 158 + (int32_t)i * 18, &FONT_XS, t, C_MUTE);
            text_r(224, 158 + (int32_t)i * 18, &FONT_XS, "SOON", C_RULE);
        }
        text_c(120, 232, &FONT_XS, set_dirty ? "OCTAVE AND PRESET: NOT SAVED" : "OCTAVE AND PRESET: SAVED", set_dirty ? C_ORANGE : C_TEAL);
    } else {
        text_c(120, 112, &FONT_XS, "THE ARPEGGIATOR ARRIVES WITH MILESTONE 4", C_MUTE);
    }
}

static void draw_all(uint32_t now)
{
    head(now);
    switch (ui.scr) {
    case SC_HOME:
        draw_home(now);
        break;
    case SC_STEP:
        draw_step();
        break;
    case SC_SOUND:
    case SC_FX:
    case SC_GLO:
    case SC_SCALE:
        draw_params();
        break;
    default:
        draw_soon();
        break;
    }
}

static void draw(void)
{
    uint32_t s, now = plat_ms();
    for (s = 0; s < 3u; s++) {               /* three strips of 80 rows; the same drawing, clipped to each */
        cv_begin(240, 80, C_BG);
        cv_oy = -80 * (int32_t)s;
        draw_all(now);
        cv_blit(0, 80u * s);
    }
}

void app_ui_init(void)
{
    touch_on(1);                             /* velocity and pressure: the keys' readings on */
    lcd_fill(0, 0, 240, 240, C_BG);
    {   /* a fresh start (the host's reboot keeps the memory): HOME, the MELODY track, nothing held */
        uint8_t *u = (uint8_t *)&ui;
        uint32_t i;
        for (i = 0; i < sizeof ui; i++)
            u[i] = 0;
    }
    ui.mtrk = 2;
    ui.trk = 6;
    ui.held = -1;
    ui.redraw = 1;
}

void app_frame(void)
{
    static uint32_t last_pct, lit_until, last_midi, last_ph = 99;
    uint32_t i, now = plat_ms(), pct = plat_master() * 100u / 4096u;
    int32_t ph;
    input();
    speak();
    for (i = 0; i < NE; i++)                 /* an encoder's light goes out */
        if (ui.turned_at[i] && now - ui.turned_at[i] < 400u && now > lit_until)
            lit_until = ui.turned_at[i] + 300u;
    if (lit_until && now >= lit_until) {
        lit_until = 0;
        ui.redraw = 1;
    }
    if (midi_count != last_midi) {
        last_midi = midi_count;
        ui.redraw = 1;
    }
    ph = ui.playing ? clk_step : -1;
    if ((uint32_t)ph != last_ph) {           /* the playhead moves */
        last_ph = (uint32_t)ph;
        ui.redraw = 1;
    }
    if (ui.scr == SC_HOME && now - ui.anim_t >= 80u) {   /* the AGE dial wobbles */
        ui.anim_t = now;
        ui.redraw = 1;
    }
    if (pct != last_pct || (ui.msg_until && now >= ui.msg_until)) {
        last_pct = pct;
        if (now >= ui.msg_until)
            ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (ui.redraw) {
        ui.redraw = 0;
        draw();
    }
}

/* ------------------------------------------------------------ companion --- */
/* the computer's side (fm1.toml companion = true: docs/COMPANION.md): the saved settings are a file a page can
 * download and send back (app.h APP_FILE_OBJS); the platform checks a file whole before it saves it */
int app_file_busy(void) { return 0; }   /* (nothing plays on its own here: a file may come at any time) */
void app_file_changed(uint32_t obj)      /* the computer replaced the settings: use them */
{
    if (obj != OBJ_SETTINGS)
        return;
    settings_load();
    set_dirty = 0;
    ui.redraw = 1;
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    const step_t *st = &pat[ui.pat][ui.trk][ui.held < 0 ? 0 : ui.held];
    uint32_t i, n = 0;
    if (!strcmp(what, "octave"))
        *got = set.octave;
    else if (!strcmp(what, "wave"))          /* the MELODY track's preset */
        *got = set.wave;
    else if (!strcmp(what, "note"))
        *got = voice_note;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "vel"))           /* the last key's velocity and pressure */
        *got = ui.vel[ui.last_key];
    else if (!strcmp(what, "prs"))
        *got = ui.prs[ui.last_key];
    else if (!strncmp(what, "turns", 5))    /* turnsN: encoder N's count (plat.h EN_*) */
        *got = ui.turns[atoi(what + 5) % NE];
    else if (!strcmp(what, "screen"))
        *got = ui.scr;
    else if (!strcmp(what, "page"))
        *got = ui.page;
    else if (!strcmp(what, "mode"))
        *got = ui.mode;
    else if (!strcmp(what, "track"))
        *got = ui.trk;
    else if (!strcmp(what, "pattern"))
        *got = ui.pat;
    else if (!strcmp(what, "playing"))
        *got = ui.playing;
    else if (!strcmp(what, "rec"))
        *got = ui.rec;
    else if (!strcmp(what, "held"))
        *got = ui.held;
    else if (!strcmp(what, "steps")) {       /* the steps on in the selected track */
        for (i = 0; i < NSTEP; i++)
            n += pat[ui.pat][ui.trk][i].on;
        *got = (int)n;
    } else if (!strcmp(what, "stepnote"))    /* the held step's values */
        *got = st->note;
    else if (!strcmp(what, "stepvel"))
        *got = st->vel;
    else if (!strcmp(what, "stepprob"))
        *got = st->prob;
    else if (!strcmp(what, "stepmicro"))
        *got = st->micro;
    else if (!strcmp(what, "preset"))        /* the selected melodic track's preset */
        *got = pre[ui.mtrk];
    else if (!strcmp(what, "age"))
        *got = g[G_AGE];
    else if (!strcmp(what, "tempo"))
        *got = g[G_TEMPO];
    else if (!strcmp(what, "swing"))
        *got = g[G_SWING];
    else if (!strcmp(what, "echo"))
        *got = g[G_ECHO];
    else if (!strcmp(what, "reverb"))
        *got = g[G_REVERB];
    else if (!strcmp(what, "cutoff"))        /* the selected melodic track's sound */
        *got = snd[ui.mtrk][1];
    else if (!strncmp(what, "snd", 3))       /* sndN: the selected melodic track's parameter N (page order) */
        *got = snd[ui.mtrk][atoi(what + 3) % NSND];
    else if (!strncmp(what, "trig", 4))      /* trigN: hits so far of track N (the clock's own count) */
        *got = (int)trig_n[atoi(what + 4) & 7];
    else if (!strncmp(what, "gap", 3))       /* gapN: samples between the last two hits of track N */
        *got = (int)trig_gap[atoi(what + 3) & 7];
    else if (!strcmp(what, "clock"))         /* the step sounding now, -1 stopped */
        *got = clk_step;
    else if (!strcmp(what, "len"))           /* the selected track's length */
        *got = plen[ui.pat][ui.trk];
    else if (!strncmp(what, "drum", 4))      /* drumNM: drum N's parameter M (TUNE DECAY TONE LEVEL) */
        *got = drum[(what[4] - '0') & 3][(what[5] - '0') & 3];
    else if (!strcmp(what, "voices")) {      /* voices sounding */
        for (i = 0; i < NVOICE; i++)
            n += vc[i].note >= 0;
        *got = (int)n;
    } else
        return 0;
    return 1;
}
#endif

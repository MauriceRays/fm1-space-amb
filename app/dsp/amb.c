/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The instrument (amb.h). One compilation unit, -O2. */
#include "amb.h"
#include "fastmath.h"

#if defined EN_HOST || defined PLAT_HOST
#define EN_POOL
#else
#define EN_POOL __attribute__((section(".pool")))
#endif
#define BARRIER() __asm__ volatile("" ::: "memory")

const char *const EN_NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const char *const EN_MODE_NAME[EN_NMODES] = {"Ionian", "Dorian", "Phrygian", "Lydian", "Mixolyd.", "Aeolian",
                                             "Pent maj", "Pent min"};
#define B(a, b, c, d, e, f, g) (1u << (a) | 1u << (b) | 1u << (c) | 1u << (d) | 1u << (e) | 1u << (f) | 1u << (g))
const uint16_t EN_MODE_POOL[EN_NMODES] = {
    B(0, 2, 4, 5, 7, 9, 11), B(0, 2, 3, 5, 7, 9, 10), B(0, 1, 3, 5, 7, 8, 10), B(0, 2, 4, 6, 7, 9, 11),
    B(0, 2, 4, 5, 7, 9, 10), B(0, 2, 3, 5, 7, 8, 10), B(0, 2, 4, 7, 9, 9, 9),  B(0, 3, 5, 7, 10, 10, 10)};
#undef B
const uint8_t EN_LOOP_LEN[EN_NLOOP] = {13, 17, 23, 29};
const uint8_t EN_DRUM_N[EN_NDRUM] = {16, 12, 7};

static const en_param_t PARAMS[P_NPARAMS] = {
    {"Pad", 0, 100, 60},      {"Bells", 0, 100, 65},    {"Bass", 0, 100, 45},     {"Pulse", 0, 100, 40},
    {"Density", 0, 100, 40},  {"Evolve", 0, 100, 35},   {"Drift", 0, 100, 25},    {"Hits", 0, 100, 35},
    {"Echo", 0, 100, 45},     {"Echo mode", 0, 11, 10}, {"Rate", 0, 100, 17},     {"Intensity", 0, 100, 62},
    {"Bright", 0, 100, 40},   {"Swell", 0, 100, 60},    {"Bell tone", 0, 100, 50}, {"Motion", 0, 100, 50},
    {"Tune", -50, 50, 0},     {"MIDI out", 0, 1, 1},    {"Tempo", 1, 180, 72},   {"Root", 0, 11, 2},
    {"Mode", 0, EN_NMODES - 1, 1}, {"Bell oct", -2, 2, 0}, {"Pad tone", 0, 1, 0},
    {"Bass oct", -1, 1, 0},   {"Attack", 0, 100, 10},   {"Fifth", 0, 100, 35},
    {"Texture", 0, 100, 0},   {"Signal", 0, 100, 45},
    {"Cutoff", 0, 100, 45},   {"Reso", 0, 100, 30},     {"Drive", 0, 100, 30},    {"Sweep", 0, 100, 50},
    {"Reverb", 0, 100, 65},   {"Rev size", 0, 100, 80}, {"Damp", 0, 100, 50},     {"Predelay", 0, 100, 40},
};
const en_param_t *en_param_info(int i) { return (i >= 0 && i < P_NPARAMS) ? &PARAMS[i] : &PARAMS[0]; }

/* the pieces: eight recipes for the whole garden (the FM-1's PRESETS, the web app's cards). Tune and
 * MIDI out are taken from here by neither: they belong to the player, not the piece */
/*                     Pad Bel Bas Pul  Den Evo Dri Hit  Ech EMo ERt EIn  Bri Swe Ton Mot  Tun MI Tem Rt Md Oc  PT  BO Att Fif  Tex Glt  BCt BRs BDr BSw  RvL RvS RvD RvP
 * (PT: the pad's colour, 0 Rhodes, 1 Voices; BO: the bass's octave; Att: the bass's attack; Glt: how much glitch; Tex: the texture's amount;
 * EMo: the echo's mode, 0..11 for the RE-201's 1..12; ERt: its repeat rate, set so that head 1 is an eighth note at
 * the piece's tempo (Night Bus: a bit quicker); EIn: its intensity; BCt..BSw: the bass filter's cutoff, resonance, drive
 * and sweep; RvL..RvP: the plate's level, size, damping and pre-delay).
 * The dark edit: every piece sits lower and duller than it did (Bri, Ton down; the bells' registers and the pad's are
 * an octave lower in the engine), the modes lean minor, and every piece has some pulse and some glitch. */
static const struct {
    const char *name;
    int8_t v[P_NPARAMS];
} PIECES[EN_NPIECES] = {
    {"Garden",       {60, 55, 52, 48, 38, 40, 25, 50, 50, 10, 17, 62, 18, 65, 20, 55, 0, 1, 72, 2, 1, 0, 0, 0, 10, 35, 20, 45, 45, 30, 30, 50, 70, 85, 50, 40}},
    {"Departures",   {38, 70, 22, 28, 35, 30, 40, 38, 35, 7, 8, 58, 10, 60, 6, 45, 0, 1, 60, 1, 5, 0, 0, 0, 30, 25, 12, 35, 40, 25, 25, 40, 76, 88, 50, 40}},
    {"Voices",       {85, 0, 28, 14, 30, 30, 50, 25, 22, 2, 5, 60, 34, 70, 30, 55, 0, 1, 56, 5, 5, 0, 1, -1, 40, 30, 8, 35, 34, 18, 18, 30, 82, 90, 55, 30}},
    {"Afternoon",    {50, 58, 40, 36, 50, 45, 20, 45, 52, 3, 21, 60, 26, 55, 30, 55, 0, 1, 78, 7, 5, 0, 0, 0, 10, 40, 22, 45, 50, 34, 30, 50, 68, 80, 50, 40}},
    {"Night Bus",    {45, 50, 60, 68, 45, 50, 15, 60, 55, 8, 29, 66, 28, 45, 38, 70, 0, 1, 92, 9, 2, 0, 0, 0, 0, 45, 30, 70, 56, 42, 46, 62, 60, 72, 45, 20}},
    {"Shoreline",    {42, 58, 36, 22, 30, 40, 40, 28, 85, 10, 8, 70, 16, 80, 0, 85, 0, 1, 60, 4, 7, 0, 0, 0, 40, 20, 42, 40, 38, 24, 20, 40, 62, 95, 40, 55}},
    {"Glass",        {35, 68, 36, 28, 55, 55, 25, 32, 45, 1, 16, 55, 20, 45, 60, 50, 0, 1, 70, 3, 7, 0, 0, 0, 10, 30, 10, 70, 42, 28, 25, 45, 68, 82, 50, 40}},
    {"Tides",        {55, 52, 46, 40, 45, 75, 10, 45, 55, 9, 13, 64, 28, 62, 28, 95, 0, 1, 66, 10, 5, 0, 1, 0, 30, 55, 32, 55, 48, 32, 30, 56, 70, 88, 50, 40}},
};

const char *en_piece_name(int i) { return PIECES[(unsigned)i < EN_NPIECES ? i : 0].name; }
void en_piece(int i, int16_t *par, uint16_t *pool)
{
    int p;
    i = (unsigned)i < EN_NPIECES ? i : 0;
    for (p = 0; p < P_NPARAMS; p++)
        par[p] = PIECES[i].v[p];
    *pool = EN_MODE_POOL[PIECES[i].v[P_MODE]];
}

/* the RE-201's mode selector (12 positions): which of the three playback heads sound (bit 0 head 1, the shortest
 * delay .. bit 2 head 3, the longest) and whether the spring reverb is on. 1-3 a single head, 4 heads 2 and 3 (the
 * galloping one), 5-11 a head or heads from 1 up to 1+2+3 with the spring, 12 the spring alone. The screen's text:
 * the position, then the heads, R for the reverb */
static const uint8_t EMODE_HEADS[12] = {1, 2, 4, 6, 1, 2, 4, 3, 5, 6, 7, 0};
static const uint8_t EMODE_SPRING[12] = {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1};
static const char *const EMODE_NAME[12] = {"1 1", "2 2", "3 3", "4 23", "5 1R", "6 2R", "7 3R", "8 12R", "9 13R", "10 23R",
                                           "11 123R", "12 R"};

/* the repeat rate: the tape's speed. Head 1's delay runs from 600 ms (slow, dark) to 70 ms (fast, bright); the heads
 * are 1 : 2 : 3 apart, so head 3 repeats up to 1.8 s later */
static float erate_secs(int v) { return 0.6f * fm_exp2f(-3.0993f * (float)v * 0.01f); }

static char *itoa_s(int v, char *b)
{
    char t[8];
    int n = 0, neg = v < 0;
    if (neg)
        v = -v;
    do {
        t[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 6);
    if (neg)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}

static float drift_secs(int v) { return 20.0f * fm_exp2f((float)v * 0.039069f); }   /* 20 s .. 5 min */

/* the bass's attack: the VCA's time constant, 2 ms at 0 to 2 s at 100, an octave every ten steps. The note is at 95% in three
 * of them (6 ms .. 6 s), which is the time the screen shows */
static float bass_attack_tau(int v) { return 0.002f * fm_exp2f((float)v * 0.1f); }

void en_param_text(int i, int v, char *b)
{
    static const char *const ONOFF[2] = {"Off", "On"};
    const char *s = 0;
    if (i == P_EMODE)
        s = EMODE_NAME[(unsigned)v < 12u ? v : 0];
    else if (i == P_MIDI)
        s = ONOFF[v ? 1 : 0];
    else if (i == P_PADTONE)
        s = v ? "Voices" : "Rhodes";
    else if (i == P_MODE)
        s = EN_MODE_NAME[(unsigned)v < EN_NMODES ? v : 0];
    else if (i == P_ROOT)
        s = EN_NOTE_NAME[(unsigned)v < 12u ? v : 0];
    if (s) {
        int k = 0;
        while (s[k] && k < 9) {
            b[k] = s[k];
            k++;
        }
        b[k] = 0;
        return;
    }
    if (i == P_DRIFT) {
        int sec = (int)(drift_secs(v) + 0.5f);
        if (sec < 60) {
            b = itoa_s(sec, b);
            *b++ = 's';
            *b = 0;
        } else {
            b = itoa_s(sec / 60, b);
            *b++ = ':';
            *b++ = (char)('0' + sec % 60 / 10);
            *b++ = (char)('0' + sec % 10);
            *b = 0;
        }
        return;
    }
    if (i == P_TEXTURE || i == P_EINT) {         /* as a percentage */
        b = itoa_s(v, b);
        *b++ = '%';
        *b = 0;
        return;
    }
    if (i == P_ERATE) {                          /* head 1's delay in ms, to the nearest 5 */
        b = itoa_s((int)(erate_secs(v) * 200.0f + 0.5f) * 5, b);
        *b++ = 'm';
        *b++ = 's';
        *b = 0;
        return;
    }
    if (i == P_BATTACK) {                        /* the time to the note's full level: 6 ms .. 6.1 s */
        float t = 3.0f * bass_attack_tau(v);
        if (t < 1.0f) {
            int ms = (int)(t * 1000.0f + 0.5f);
            if (ms >= 100)
                ms = (ms + 5) / 10 * 10;
            b = itoa_s(ms, b);
            *b++ = 'm';
            *b++ = 's';
        } else {
            int d = (int)(t * 10.0f + 0.5f);
            b = itoa_s(d / 10, b);
            *b++ = '.';
            *b++ = (char)('0' + d % 10);
            *b++ = 's';
        }
        *b = 0;
        return;
    }
    if (i == P_RVPRE) {                          /* the plate's pre-delay: up to 75 ms */
        b = itoa_s((int)((float)v * 0.75f + 0.5f), b);
        *b++ = 'm';
        *b++ = 's';
        *b = 0;
        return;
    }
    if ((i == P_TUNE || i == P_BOCT || i == P_BASSOCT) && v > 0)
        *b++ = '+';
    itoa_s(v, b);
}

/* ------------------------------------------------------- the pure parts --- */
uint32_t en_euclid(int k, int n, int rot)
{
    /* Bjorklund's algorithm (as Toussaint's "The Euclidean Algorithm Generates Traditional Musical
     * Rhythms"): k groups "x" and n - k groups ".", the remainders folded onto the heads until at most
     * one remains. Groups are bit strings, LSB first: (bits, length). */
    uint32_t gb[32], m = 0;
    uint8_t gl[32];
    int ng, heads, tails, i, pos = 0;
    if (n <= 0 || n > 32 || k <= 0)
        return 0;
    if (k > n)
        k = n;
    for (i = 0; i < n; i++) {
        gb[i] = i < k ? 1u : 0u;
        gl[i] = 1;
    }
    ng = n;
    heads = k;
    tails = n - k;
    while (tails > 1 && heads > 0) {
        int pairs = heads < tails ? heads : tails;
        for (i = 0; i < pairs; i++) {           /* a tail onto each head */
            gb[i] |= gb[ng - pairs + i] << gl[i];
            gl[i] = (uint8_t)(gl[i] + gl[ng - pairs + i]);
        }
        if (heads > tails) {                    /* the unpaired heads become the new tails */
            tails = heads - pairs;
            heads = pairs;
        } else {
            tails -= pairs;
            heads = pairs;
        }
        ng = heads + tails;
    }
    for (i = 0; i < ng; i++) {
        uint32_t j;
        for (j = 0; j < gl[i]; j++)
            if (gb[i] >> j & 1u)
                m |= 1u << (((pos + (int)j + rot) % n + n) % n);
        pos += gl[i];
    }
    return m;
}

int en_scale(uint32_t pool, int *steps)
{
    int i, m = 0;
    pool |= 1u;
    for (i = 0; i < 12; i++)
        if (pool >> i & 1u)
            steps[m++] = i;
    return m;
}

int en_chord_tones(uint32_t pool, int root, int deg, int *pcs)
{
    static const uint8_t OFF[7] = {0, 2, 4, 6, 1, 3, 5};   /* stacked thirds, then what's left */
    int st[12], m = en_scale(pool, st), want, n = 0, i, j;
    want = m >= 6 ? 4 : 3;
    deg = ((deg % m) + m) % m;
    for (i = 0; i < 7 && n < want; i++) {
        int pc = (root + st[(deg + OFF[i]) % m]) % 12, dup = 0;
        for (j = 0; j < n; j++)
            dup |= pcs[j] == pc;
        if (!dup)
            pcs[n++] = pc;
    }
    return n;
}

static int nearest(int from, int pc, int lo, int hi)    /* the note of class pc nearest from, in lo..hi */
{
    int n = from + ((pc - from) % 12 + 12) % 12;          /* at or above */
    if (n - from > 6)
        n -= 12;
    while (n < lo)
        n += 12;
    while (n > hi)
        n -= 12;
    return n;
}

void en_voice_lead(const int *from, const int *pcs, int nt, int *to, int lo, int hi)
{
    static const uint8_t PERM[24][4] = {
        {0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, {0, 3, 1, 2}, {0, 3, 2, 1},
        {1, 0, 2, 3}, {1, 0, 3, 2}, {1, 2, 0, 3}, {1, 2, 3, 0}, {1, 3, 0, 2}, {1, 3, 2, 0},
        {2, 0, 1, 3}, {2, 0, 3, 1}, {2, 1, 0, 3}, {2, 1, 3, 0}, {2, 3, 0, 1}, {2, 3, 1, 0},
        {3, 0, 1, 2}, {3, 0, 2, 1}, {3, 1, 0, 2}, {3, 1, 2, 0}, {3, 2, 0, 1}, {3, 2, 1, 0}};
    int t[4], p, v, best = 1 << 30;
    for (v = 0; v < 4; v++)
        t[v] = pcs[v < nt ? v : 0];                        /* three tones: the root doubled */
    for (p = 0; p < 24; p++) {
        int c = 0, n[4], a, b;
        for (v = 0; v < 4; v++) {
            n[v] = nearest(from[v], t[PERM[p][v]], lo, hi);
            c += n[v] > from[v] ? n[v] - from[v] : from[v] - n[v];
        }
        for (a = 0; a < 4; a++)                            /* no two voices on one note */
            for (b = a + 1; b < 4; b++)
                if (n[a] == n[b])
                    c += 40;
        if (c < best) {
            best = c;
            for (v = 0; v < 4; v++)
                to[v] = n[v];
        }
    }
}

const char *en_chord_name(const int *pcs, int n, char *buf)
{
    uint32_t iv = 0;
    int i, k = 0, third, fifth;
    const char *q = "", *r = EN_NOTE_NAME[pcs[0] % 12];
    for (i = 1; i < n; i++)
        iv |= 1u << ((pcs[i] - pcs[0] + 12) % 12);
    third = iv >> 4 & 1u ? 4 : iv >> 3 & 1u ? 3 : 0;
    fifth = iv >> 7 & 1u ? 7 : iv >> 6 & 1u ? 6 : iv >> 8 & 1u ? 8 : 0;
    if (third == 4) {
        q = fifth == 8 ? "aug" : iv >> 11 & 1u ? "M7" : iv >> 10 & 1u ? "7" : iv >> 9 & 1u ? "6"
            : iv >> 2 & 1u ? "add9" : "";
    } else if (third == 3) {
        if (fifth == 6)
            q = iv >> 10 & 1u ? "m7b5" : iv >> 9 & 1u ? "dim7" : "dim";
        else
            q = iv >> 10 & 1u ? "m7" : iv >> 11 & 1u ? "mM7" : iv >> 9 & 1u ? "m6" : iv >> 2 & 1u ? "madd9" : "m";
    } else {
        q = iv >> 5 & 1u ? (iv >> 10 & 1u ? "7sus4" : "sus4") : iv >> 2 & 1u ? "sus2" : "5";
    }
    while (*r)
        buf[k++] = *r++;
    while (*q)
        buf[k++] = *q++;
    buf[k] = 0;
    return buf;
}

/* ------------------------------------------------------------ commands --- */
enum { C_SET, C_POOL, C_PLAY, C_NEXT, C_FREEZE, C_SEED, C_PANIC, C_CLOCK, C_REGROW };
#define QN 64u
static uint32_t q[QN];
static volatile uint32_t q_w, q_r;
static void post(uint32_t c, int a, int b)
{
    uint32_t w = q_w;
    if (w - q_r >= QN)
        return;                                   /* full: dropped (never, at the UI's rate) */
    q[w % QN] = c << 24 | ((uint32_t)a & 0xFFu) << 16 | ((uint32_t)b & 0xFFFFu);
    BARRIER();
    q_w = w + 1;
}
void en_set(int p, int v) { post(C_SET, p, v); }
void en_pool(uint32_t pool) { post(C_POOL, 0, (int)(pool & 0xFFFu)); }
void en_play(int on) { post(C_PLAY, on, 0); }
void en_next(void) { post(C_NEXT, 0, 0); }
void en_freeze(int on) { post(C_FREEZE, on, 0); }
void en_seed(uint32_t s) { post(C_SEED, 0, (int)(s & 0xFFFFu)); }
void en_panic(void) { post(C_PANIC, 0, 0); }
void en_clock(int msg) { post(C_CLOCK, msg, 0); }
void en_regrow(void) { post(C_REGROW, 0, 0); }

/* -------------------------------------------------------------- state --- */
volatile uint8_t en_playing, en_frozen, en_ext;
volatile uint8_t en_chord[EN_NPAD], en_chord_root, en_chord_n;
volatile float en_drift, en_pad_level, en_bass_level;
volatile uint8_t en_loop_pos[EN_NLOOP];
volatile int8_t en_loop_note[EN_NLOOP][EN_LOOP_MAX];
volatile float en_loop_glow[EN_NLOOP];
volatile uint8_t en_drum_pos[EN_NDRUM];
volatile uint32_t en_drum_pat[EN_NDRUM];
volatile float en_drum_glow[EN_NDRUM];
volatile uint32_t en_bars;
volatile float en_arc;
volatile uint8_t en_pulse_rest;
volatile uint8_t en_pad_note[EN_NPAD];
volatile float en_pad_amp[EN_NPAD];

static int16_t par[P_NPARAMS];
static uint32_t pool = 0xAADu;                  /* Ionian until told */
static int nsteps, steps[12];                   /* the scale */
static int deg;                                 /* the chord's scale degree */
static int chord_pcs[4], chord_nt;
/* Tune is a whammy bar (Kevin Shields' tremolo arm, the glide guitar): to the right everything sags flat, up to 80 cents, and
 * drifts about a little as it does, each voice a little differently; to the left it is pulled sharp. The arm is a spring: it is
 * eased out, and let go (at 0) it swings back in tune with a small overshoot, in a second or so. 0 is exactly in tune. arm_tgt is
 * where Tune holds it (cents), arm_x and arm_v the arm's position and speed, arm_c the pitch bend now (cents, with the drift),
 * tunefac that as a ratio, which mtof() puts on every note; arm_ph the drift's two slow sines */
static float tunefac = 1.0f, arm_tgt, arm_x, arm_v, arm_c, arm_ph[2];
static uint32_t rng = 0x9E3779B9u;

static uint32_t rnd(void)                       /* Marsaglia's xorshift (Xorshift RNGs, 2003): shifts 13, 17, 5 */
{
    uint32_t x = rng;
    x = x ^ (x << 13);
    x = x ^ (x >> 17);
    rng = x ^ (x << 5);
    return rng;
}
static float frand(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }
static int irand(int n) { return n > 0 ? (int)((rnd() >> 8) % (uint32_t)n) : 0; }

static void midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    if (par[P_MIDI])
        en_midi_out(st, d1, d2);
}

static float mtof(float n) { return 440.0f * tunefac * fm_exp2f((n - 69.0f) * (1.0f / 12.0f)); }

/* a sine table: 1024 points a turn, plus one */
#define SN 1024
static float sint[SN + 1];
static inline float sine(float ph)              /* ph in turns, any value >= 0 */
{
    float x = (ph - (float)(int)ph) * (float)SN;
    int i = (int)x;
    float f = x - (float)i;
    return sint[i] + (sint[i + 1] - sint[i]) * f;
}

/* ------------------------------------------------- slow random motion --- */
#define NMOD 12                                 /* 0..5 the pads', 6..8 the echo's heads, 9 the bass's drift, 10 its filter, 11 the nebula's tide */
#define NMOD_PAD 6
static struct {
    float v, tgt, rate;
    uint32_t left;                              /* samples until a new target */
} mod[NMOD];

static void mods_step(uint32_t n)
{
    int i;
    for (i = 0; i < NMOD; i++) {
        if (mod[i].left <= n) {
            float secs = 7.0f + 33.0f * frand();
            mod[i].tgt = frand() * 2.0f - 1.0f;
            mod[i].left = (uint32_t)(secs * EN_SR);
            mod[i].rate = (float)n / (secs * EN_SR * 0.5f);
        } else {
            mod[i].left -= n;
        }
        mod[i].v += (mod[i].tgt - mod[i].v) * fm_minf(mod[i].rate, 1.0f);
    }
}
static float motion;                            /* 0..1: Motion */

/* ---------------------------------------------------------------- pad --- */
/* Breathing voices, as the sung tape loops of Music for Airports' "2/1": each voice swells in, hangs
 * and fades on its own cycle (unequal lengths, set by Swell), taking its note of the chord as it
 * starts, so the chord forms and dissolves rather than sitting there. The timbre: two saws a few
 * cents apart through two formant band-passes, a vowel that Bright moves from "oo" through "ah" to
 * "eh", with a little of the first formant's low-pass for body. */
typedef struct {
    float ph[2], inc[2];
    float note, target;                         /* MIDI: the note of this breath, the next one's */
    float t, rate, peak, amp;                   /* t 0..1 through the breath, per 32 samples */
    float ic[4];                                /* the two filters' states */
    float c1[4], c2[4];                         /* their coefficients: a1, a2, a3, k */
    float vib, pan;
    float sg;                                   /* the sub-octave's gain: only the lowest voice carries one */
    float hf;                                   /* a handoff's fade: 1 normal */
    uint8_t midi_note, hand;                    /* hand: 1 fading out of the old key, 2 into the new */
    uint8_t voices;                             /* this breath's colour: 0 Rhodes, 1 Voices */
} pad_t;
static pad_t pad[EN_NPAD];
static float pad_gate, pad_gain, pad_vol, bright, swell;
static const float PAD_PAN[EN_NPAD] = {-0.55f, -0.18f, 0.18f, 0.55f};
static const float BREATH[EN_NPAD] = {1.0f, 1.21f, 1.43f, 1.67f};    /* unequal cycles, as 2/1's 12..20 s loops */
static const float START_T[EN_NPAD] = {0.0f, 0.9f, 0.82f, 0.95f};    /* the first breaths overlap */
static const float VOWEL[4][2] = {{320.0f, 800.0f}, {480.0f, 900.0f}, {730.0f, 1090.0f}, {530.0f, 1840.0f}};
static float arcm;                              /* the slow arc, -1 sparse .. +1 full, times Motion */

static float breath(float t)                    /* rise, hang, fall, a short rest */
{
    if (t < 0.4f)
        return 0.5f - 0.5f * fm_cosf(FM_PI * t * 2.5f);
    if (t < 0.55f)
        return 1.0f;
    if (t < 0.9f)
        return 0.5f + 0.5f * fm_cosf(FM_PI * (t - 0.55f) * (1.0f / 0.35f));
    return 0.0f;
}

static void svf_coefs(float *c, float f, float k)
{
    float g = fm_tanf(FM_PI * fm_clampf(f, 40.0f, 16000.0f) * (1.0f / EN_SR));
    c[0] = 1.0f / (1.0f + g * (g + k));
    c[1] = g * c[0];
    c[2] = g * c[1];
    c[3] = k;
}

static void midi(uint32_t st, uint32_t d1, uint32_t d2);
static void pad_breathe(pad_t *v, int i)        /* a new breath: its length, its strength, its note */
{
    float secs = (4.0f + 0.12f * swell) * BREATH[i] * (0.85f + 0.3f * frand());
    v->rate = 32.0f / (secs * EN_SR);
    v->peak = 0.6f + 0.4f * frand();
    if (en_playing && v->midi_note)
        midi(0x80, v->midi_note, 0);
    v->note = v->target;
    v->voices = (uint8_t)(par[P_PADTONE] != 0);
    v->midi_note = (uint8_t)v->target;
    if (en_playing)
        midi(0x90, v->midi_note, (uint32_t)(50.0f + 40.0f * v->peak));
}

/* a new key (piece, root, scale): the voices still singing the old one fade out in about a second and
 * breathe again on the new chord; a voice at rest just takes its new note. Chord drift doesn't do
 * this: there the old notes are meant to hang over */
#define HAND_STEP (32.0f / (1.0f * EN_SR))
static void pad_handoff(void)
{
    int i;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        if (v->amp > 0.002f && ((float)v->midi_note != v->target || v->voices != (par[P_PADTONE] != 0)))
            v->hand = 1;
        else if (!v->hand)
            v->note = v->target;
    }
}

/* a chord change: a voice singing a note the new chord doesn't have fades out in about a second and
 * breathes in on its new note; a voice on a shared note holds it to the end of its breath */
static void pad_leave(void)
{
    int i, k;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        int pc = v->midi_note % 12, shared = 0;
        for (k = 0; k < chord_nt; k++)
            shared |= chord_pcs[k] == pc;
        if (v->amp > 0.002f && !shared && !v->hand)
            v->hand = 1;
        else if (v->amp <= 0.002f && !v->hand)
            v->note = v->target;
    }
}

static void pad_coefs(pad_t *v, int i)          /* every 32 samples: the breath, pitch, the vowel */
{
    float f, vw, f1, f2;
    int a;
    if (v->hand == 1) {                         /* out of the old key */
        v->hf -= HAND_STEP;
        if (v->hf <= 0.0f) {
            v->hf = 0.0f;
            v->hand = 2;
            v->t = 0.15f;                       /* a breath already rising, on the new chord */
            pad_breathe(v, i);
        }
    } else if (v->hand == 2) {                  /* into the new */
        v->hf += HAND_STEP * 0.6f;
        if (v->hf >= 1.0f) {
            v->hf = 1.0f;
            v->hand = 0;
        }
    }
    v->t += v->rate;
    if (v->t >= 1.0f) {
        v->t -= 1.0f;
        pad_breathe(v, i);
    }
    v->vib += (4.6f + 0.4f * (float)i) * 32.0f / EN_SR;
    if (v->vib >= 1.0f)
        v->vib -= 1.0f;
    f = mtof(v->note + 0.08f * motion * mod[i].v + 0.003f * arm_c * mod[i].v);   /* a slow drift, as tape; the arm bends each a little differently */
    v->inc[0] = f * 0.99856f * (1.0f / EN_SR);  /* -2.5 and +2.5 cents */
    v->inc[1] = f * 1.00144f * (1.0f / EN_SR);
    vw = fm_clampf((float)bright * 0.01f + 0.25f * arcm + 0.2f * motion * mod[(i + 2) % NMOD_PAD].v, 0.0f, 1.0f) * 2.0f;   /* "oo" .. "ah": never the bright "eh" */
    a = (int)vw;
    vw -= (float)a;
    f1 = VOWEL[a][0] + (VOWEL[a + 1][0] - VOWEL[a][0]) * vw;
    f2 = VOWEL[a][1] + (VOWEL[a + 1][1] - VOWEL[a][1]) * vw;
    svf_coefs(v->c1, f1 * (1.0f + 0.03f * (float)i), 0.45f);
    svf_coefs(v->c2, f2 * (1.0f - 0.02f * (float)i), 0.3f);
}

static inline float blep_saw(float t, float dt)
{
    float y = 2.0f * t - 1.0f;
    if (t < dt) {
        float x = t / dt;
        y -= x + x - x * x - 1.0f;
    } else if (t > 1.0f - dt) {
        float x = (t - 1.0f) / dt;
        y -= x * x + x + x + 1.0f;
    }
    return y;
}

/* ------------------------------------------------------------------ bass --- */
/* a small analogue mono synth, after the Moog Minitaur: a saw, a pulse a few cents above it and a sine sub-octave, through
 * a four-pole ladder filter (a tanh at its input, resonance fed back from the last pole) that a decaying envelope opens
 * and a slow random drift moves, then a soft clip. The VCA has an attack (the Attack knob: a few ms to several seconds, the
 * filter opening with it) and a medium release. It plays a note at a time: the chord's root, or its fifth or octave. As on
 * an analogue mono synth with its glide at zero, a new note is a step in pitch (a few ms of slew only, to keep it clean),
 * and the filter's envelope fires again, so the change is a soft re-pluck rather than a slide. With a slow Attack (over
 * 20 ms) the old note instead dips away in ~40 ms and the new one swells in from nothing, as the knob says. */
static struct {
    float ph1, ph2, phs;                        /* saw, pulse and sub phases */
    float note, target, step;                   /* the pitch (MIDI), where it is going, the glide's step per control tick */
    int32_t glide_left;                         /* control ticks (16 samples) of glide left */
    float amp, fenv, fdec;                      /* the VCA, the filter's envelope and its decay per control tick */
    float y[4];                                 /* the ladder's poles */
    float rhp;                                  /* the send to the plate's high-pass */
    int32_t pend_left;                          /* samples to a deferred note (the pad's old notes must leave first) */
    int32_t nx_left;                            /* samples to a note that follows a quick fade-out (slow Attack); nx_note: its pitch */
    float nx_note;
    uint8_t duck;                               /* the old note is being faded out quickly */
    int16_t pend_pc;                            /* its pitch class, -1 none */
    uint8_t pend_legato, gate, frise;           /* frise: the filter's envelope is still rising (a slow attack) */
    uint8_t midi_note, rest;                    /* rest: sitting this chord out */
    uint8_t bars;                               /* bars since the last note began */
    int8_t pc;                                  /* the pitch class it is on (-1: none yet) */
} bass;
#define BASS_GLIDE_TICKS 12.0f                 /* the slew to a new note: ~4 ms, in control ticks (16 samples): a step, with no click */
static float bass_vol, bass_tau = 0.006f;      /* bass_tau: the attack's time constant, seconds (Attack) */
static float bcut = 0.45f, bres = 0.3f, bdrive = 0.3f, bsweep = 0.5f;   /* the filter page, 0..1 */

/* ----------------------------------------------------------------- bells --- */
#define NBELL 6
typedef struct {
    float cph, mph, cinc, minc, amp, adec, idx, idec, att, gl, gr, fc0, lp1, lp2, tinv;   /* tinv: 1 / the bend when it rang */
    int32_t wait;
    uint8_t on, note, loop;
} bell_t;
static bell_t bell[NBELL];
static float bell_vol, btone;
static int8_t loop_note[EN_NLOOP][EN_LOOP_MAX];
static uint8_t loop_vel[EN_NLOOP][EN_LOOP_MAX], loop_pos[EN_NLOOP];
static const uint8_t LOOP_BASE[EN_NLOOP] = {60, 55, 67, 50};     /* each loop's register: an octave lower than it was */
static const float LOOP_PAN[EN_NLOOP] = {-0.6f, 0.35f, 0.7f, -0.25f};
static const float RATIO[5] = {1.0f, 2.0f, 3.0f, 3.5f, 4.77f};

/* ----------------------------------------------------------------- pulse --- */
typedef struct {
    float ph, inc, inc_end, amp, adec, idx, fdec, pw, pl, pr, x1, x2, att, pend;
    int32_t wait;                               /* samples until a hit that waits, a late glitch (pend: its velocity) */
    uint8_t on, note;
} drum_t;
static drum_t drum[EN_NDRUM];
static uint8_t drum_pos[EN_NDRUM];
static uint32_t drum_pat[EN_NDRUM];
static float pulse_vol, glit;                   /* glit: Glitch, 0..1 */
static float step_len, pulse_left;               /* a sixteenth, in samples; to the next MIDI clock pulse */
static uint32_t noise = 22222u;
static const uint8_t DRUM_KMAX[EN_NDRUM] = {5, 6, 2};
static const uint8_t DRUM_GM[EN_NDRUM] = {36, 41, 37};          /* kick, low tom (the hollow resonance), side stick (the transmission) */

/* The Signal page's voices (this was the Glitch). Nothing here is struck: every sound swells in over tens or hundreds of
 * milliseconds and dissolves over seconds, and nearly all of what you hear of it is the echo and the plate.
 *  - a transmission: two-operator FM (a carrier on a chord tone, a modulator at an inharmonic ratio) whose index swells and
 *    falls over the voice's life, so its spectrum moves; its pitch wanders (two slow drifts and a slide, like a signal
 *    through moving space) and its level flutters a little, like a carrier through a turbulent medium. Now and then a
 *    shimmer: the same, higher, softer and more inharmonic, a swell of glassy overtones. Low-passed, always dark.
 *  - a hollow resonance: the body of something enormous, struck very far away: a few modes (a hollow set of ratios, low),
 *    a soft rounded attack and a breath of noise; or, one time in four, a deep sub-bass pulse falling a little as it goes. */
#define NSG 3
typedef struct {
    uint8_t on;
    float cph, mph, inc, ratio;                 /* the carrier's and modulator's phases (turns), the carrier's step, their ratio */
    float amp, dk, att, atk_k, vel;             /* the level (decaying), its decay per sample, the attack's progress and step */
    float idxp, t, len;                         /* the index's peak, the age and the length of the voice in samples */
    float d1, d1r, d1p, d2, d2r, d2p, slide;    /* the drifts: depth (cents), rate (turns a sample) and phase; the slide (cents a sample) */
    float amd, amr, amp_ph;                     /* the flutter: depth, rate, phase */
    float lpc, pl, pr, lp[4];                   /* the low-pass, the pan, and its two stages per side */
} sig_t;
static sig_t sg[NSG];
/* the sonar: the pings of v0.1.9, which stay: a ping (a soft sine on a chord tone, its octave faint above, ringing for a couple of seconds) or a few frozen
 * metallic particles (inharmonic partials, high and short, like ice shards ticking). Three voices, a little low-passed. */
#define NSON 3
typedef struct {
    uint8_t on;
    float ph[3], inc[3], a[3], dk[3], pl, pr, lp[2];
    int np;
} son_t;
static son_t son[NSON];
static int son_next;

#define NHL 2
typedef struct {
    uint8_t on, sub;
    float ph[4], inc[4], a[4], dk[4], att, atk_k, vel, bend, btgt, bk, br, brk, pl, pr, lp[2], nb1, nb2;
    int np;
} hol_t;
static hol_t hl[NHL];

static float mlp[2];                            /* the master's tilt: a one-pole low-pass at ~5 kHz */

/* the tape's tears: now and then the echoes' return is crushed, held in a staircase or dropped out for a moment
 * (a tape that is failing), which the plate then rings. Glitch sets how often */
static struct {
    int32_t left, idle;                         /* samples left in a tear, to the next one */
    uint8_t kind;                               /* 1 darken, 2 dropout, 3 swell */
    int32_t hold_n, hold_c;
    float held[4], q, gain, lp[4], dkl;
} eg = {0, 44100 * 14, 0, 1, 0, {0, 0, 0, 0}, 64.0f, 1.0f, {0, 0, 0, 0}, 0.0f};

/* ------------------------------------------------------------------ space --- */
static float echo_gain, rev_send, echo_fb = 0.6f;     /* Echo volume (the wet output), the plate's send, Intensity as a gain */
static float rev_in_gain = 1.0f;                /* falls to 0 while frozen */

/* -------------------------------------------------------------- harmony --- */
static void scale_set(void)
{
    nsteps = en_scale(pool, steps);
}

static int bell_note(int l, int off)            /* a loop slot's note, from the chord's degree */
{
    int d = deg + off, oct = d / nsteps, s = steps[d % nsteps], base, root = par[P_ROOT], n;
    base = LOOP_BASE[l] - ((LOOP_BASE[l] - root) % 12 + 12) % 12;   /* the root at or below the register */
    n = base + s + 12 * oct + 12 * par[P_BOCT];
    while (n > 103)
        n -= 12;
    while (n < 36)
        n += 12;
    return n;
}

static void pad_retarget(void)                  /* the chord's tones to the four voices */
{
    int from[4], to[4], i;
    chord_nt = en_chord_tones(pool, par[P_ROOT], deg, chord_pcs);
    for (i = 0; i < EN_NPAD; i++)
        from[i] = (int)(pad[i].target + 0.5f);
    en_voice_lead(from, chord_pcs, chord_nt, to, 45, 72);   /* A2..C5: lower and warmer (below ~A2 four close voices roughen: beating at 20-50 Hz) */
    for (i = 0; i < EN_NPAD; i++) {             /* each voice takes its note at its next breath */
        pad[i].target = (float)to[i];
        en_chord[i] = (uint8_t)to[i];
    }
    en_chord_root = (uint8_t)chord_pcs[0];
    en_chord_n = (uint8_t)chord_nt;
}

/* The bass's notes. Its pitch is the chord's root (now and then the fifth or the octave) in C2..B2, an octave down or
 * up with Bass oct. */
static int bass_pitch(int pc) { return 36 + ((pc % 12) + 12) % 12 + 12 * par[P_BASSOCT]; }

static void bass_glide_to(float n)               /* a few ms, linear in pitch: it lands, and then it is in tune */
{
    float d = n - bass.note;
    int32_t k = (int32_t)(BASS_GLIDE_TICKS + 0.5f);
    bass.target = n;
    if (k < 1 || (d < 0.01f && d > -0.01f)) {
        bass.note = n;
        bass.glide_left = 0;
        return;
    }
    bass.step = d / (float)k;
    bass.glide_left = k;
}

static void bass_off(void)                      /* the gate closes: the note's release */
{
    if (bass.gate && en_playing && bass.midi_note)
        midi(0x82, bass.midi_note, 0);
    bass.gate = 0;
}

/* a note now. Legato (and a note already sounding): step to it, the VCA left running, the filter's envelope fired again
 * (a re-pluck); else the gate opens afresh, the filter's envelope with it */
static void bass_start(float n, int legato)
{
    uint32_t m = (uint32_t)(n + 0.5f);
    if (bass.gate && legato && bass_tau > 0.02f) {   /* a slow Attack: the old note dips away in ~40 ms and the new one fades in */
        bass.nx_note = n;
        bass.nx_left = (int32_t)(0.045f * EN_SR);
        bass.gate = 0;
        bass.duck = 1;
    } else if (bass.gate && legato) {           /* a quick Attack: a step in pitch, the filter plucked again */
        bass_glide_to(n);
        bass.fenv = 1.0f;
        bass.frise = 0;
    } else {
        bass.note = bass.target = n;
        bass.glide_left = 0;
        bass.gate = 1;
        bass.frise = (uint8_t)(bass_tau > 0.012f && bass.amp < 0.3f);   /* a slow attack: the filter opens with the note */
        bass.fenv = bass.frise ? 0.0f : 1.0f;
    }
    if (en_playing) {
        if (bass.midi_note)
            midi(0x82, bass.midi_note, 0);
        midi(0x92, m, 80);
    }
    bass.midi_note = (uint8_t)m;
    bass.bars = 0;
}

enum { BM_SET, BM_CHORD, BM_LEAN };
/* BM_SET: the key changed (a piece, the root, the scale, Bass oct): now. BM_CHORD: a new chord: the bass keeps its note
 * until the pad's old notes have left (about a second), then steps to the new root, or the gate closes if it sits this
 * chord out. BM_LEAN: the fifth, now, on the way. */
static void bass_to(int pc, int mode)
{
    float n = (float)bass_pitch(pc);
    if (mode == BM_CHORD) {
        bass.pc = (int8_t)pc;
        if (bass.rest) {
            bass.pend_pc = -1;
            bass_off();
        } else {
            bass.pend_pc = (int16_t)pc;
            bass.pend_left = (int32_t)(0.9f * EN_SR);
            bass.pend_legato = 1;
        }
        return;
    }
    if (mode == BM_SET)
        bass.pc = (int8_t)pc;
    bass.pend_pc = -1;
    if (!en_playing || !bass.gate) {
        bass.note = bass.target = n;
        bass.glide_left = 0;
        if (!en_playing || bass.rest)
            return;
    }
    if (mode == BM_LEAN && (!bass.gate || bass.rest))
        return;
    bass_start(n, 1);
}

static float drift_left, drift_total, evolve;   /* evolve: Evolve, 0..1 */
static uint8_t change_pending, fifth_done;

static void drift_reset(void)
{
    drift_total = drift_secs(par[P_DRIFT]) * (0.7f + 0.6f * frand()) * EN_SR;
    drift_left = drift_total;
    fifth_done = 0;
}

static void chord_change(void)                  /* to another degree: the near, strong moves first */
{
    static const float W7[7] = {4.0f, 2.0f, 1.0f, 3.0f, 3.0f, 3.0f, 0.4f};
    float w[12], sum = 0.0f, r;
    int i;
    for (i = 0; i < nsteps; i++) {
        w[i] = i == deg ? 0.0f : nsteps == 7 ? W7[i] : i == 0 ? 3.0f : 1.5f;
        sum += w[i];
    }
    r = frand() * sum;
    for (i = 0; i < nsteps; i++) {
        r -= w[i];
        if (r <= 0.0f && w[i] > 0.0f)
            break;
    }
    if (i >= nsteps)
        i = deg == 0 ? (nsteps > 1 ? 1 : 0) : 0;
    deg = i;
    pad_retarget();
    pad_leave();
    /* Evolve: the bass sometimes sits a chord out, more often when the arc is sparse */
    bass.rest = frand() < evolve * 0.3f + 0.25f * fm_maxf(-arcm, 0.0f);
    bass_to(chord_pcs[0], BM_CHORD);
    drift_reset();
}

/* once a bar: the bass may play on, in the chord it is in: the root again (a fresh pluck, or a step back to it), the
 * fifth (Fifth) or the octave above. Never within two bars of its last note: these are long notes. Evolve makes it
 * likelier */
static void bass_bar(void)
{
    int root = chord_pcs[0];
    if (bass.rest || !bass.gate || bass.pend_pc >= 0 || change_pending || chord_nt < 3)   /* (not as the chord is about to move: a second note) */
        return;
    if (bass.bars < 255)
        bass.bars++;
    if (bass.bars < 2 || frand() >= 0.12f + 0.3f * evolve)
        return;
    if (frand() < (float)par[P_FIFTH] * 0.005f) {
        bass_start((float)bass_pitch(chord_pcs[2]), 1);
    } else if (frand() < 0.25f && bass_pitch(root) + 12 <= 59) {
        bass_start((float)(bass_pitch(root) + 12), 1);
    } else {
        float n = (float)bass_pitch(root);
        bass_start(n, bass.target > n + 0.5f || bass.target < n - 0.5f);
    }
}

/* ------------------------------------------------------------- the loops --- */
static int rand_offset(void)                    /* scale steps above the chord's degree */
{
    if (frand() < 0.72f) {                      /* a chord tone, sometimes an octave up */
        int o = 2 * irand(chord_nt);
        return o + (frand() < 0.3f ? nsteps : 0);
    }
    return 1 + 2 * irand(3);                    /* a passing note: the 2nd, 4th or 6th */
}

static int loop_count(int l)
{
    int i, c = 0;
    for (i = 0; i < EN_LOOP_LEN[l]; i++)
        c += loop_note[l][i] >= 0;
    return c;
}

static int loop_target(void)                    /* 0..5 notes: Density, swelled and thinned by the arc */
{
    float d = (float)par[P_DENSITY] * 0.05f * (1.0f + 0.8f * arcm);
    return (int)(fm_clampf(d, 0.0f, 5.0f) + frand());
}
static uint8_t loop_rest[EN_NLOOP];             /* this pass: silent (Evolve) */

static void loop_add(int l)
{
    int len = EN_LOOP_LEN[l], i, s;
    for (i = 0; i < 8; i++) {
        s = irand(len);
        if (loop_note[l][s] < 0) {
            loop_note[l][s] = (int8_t)rand_offset();
            loop_vel[l][s] = (uint8_t)(50 + irand(50));
            return;
        }
    }
}

static int loop_pick(int l)                     /* a random sounding slot, -1 none */
{
    int len = EN_LOOP_LEN[l], i, s = irand(len);
    for (i = 0; i < len; i++, s = (s + 1) % len)
        if (loop_note[l][s] >= 0)
            return s;
    return -1;
}

static void loop_publish(int l)
{
    int i;
    for (i = 0; i < EN_LOOP_MAX; i++)
        en_loop_note[l][i] = i < EN_LOOP_LEN[l] ? loop_note[l][i] : -1;
}

static void loop_regrow(int l)
{
    int i, n = loop_target();
    for (i = 0; i < EN_LOOP_MAX; i++)
        loop_note[l][i] = -1;
    for (i = 0; i < n; i++)
        loop_add(l);
    loop_publish(l);
}

static void loop_pass(int l)                    /* the end of a pass: grow, prune, evolve */
{
    int c = loop_count(l), t = loop_target(), s;
    for (; c < t; c++)                          /* Density: to its count by the end of a pass */
        loop_add(l);
    for (; c > t && (s = loop_pick(l)) >= 0; c--)
        loop_note[l][s] = -1;
    loop_rest[l] = frand() < evolve * 0.15f + 0.15f * fm_maxf(-arcm, 0.0f);
    if (frand() < evolve * 0.7f && (s = loop_pick(l)) >= 0) {
        if (frand() < 0.5f) {
            loop_note[l][s] = (int8_t)rand_offset();             /* another note */
        } else {
            int d = irand(EN_LOOP_LEN[l]);                       /* the same note, elsewhere */
            if (loop_note[l][d] < 0) {
                loop_note[l][d] = loop_note[l][s];
                loop_vel[l][d] = loop_vel[l][s];
                loop_note[l][s] = -1;
            }
        }
    }
    loop_publish(l);
}

/* each loop its own bell: index, decay and ratio a little apart, so the four can be told apart */
static const float LOOP_IDX[EN_NLOOP] = {1.0f, 0.55f, 1.5f, 0.8f}, LOOP_DEC[EN_NLOOP] = {1.0f, 1.35f, 0.75f, 1.6f};
static const int8_t LOOP_RAT[EN_NLOOP] = {0, 0, 1, -1};

static void bell_voice(int l, int n, float vel, int32_t wait)
{
    int i, best = 0, ri;
    float lo = 9.0f, t60, p;
    bell_t *v;
    for (i = 0; i < NBELL; i++) {               /* a free voice, or the quietest */
        float a = bell[i].on ? bell[i].amp : -1.0f;
        if (a < lo) {
            lo = a;
            best = i;
        }
    }
    v = &bell[best];
    if (v->on)
        midi(0x81, v->note, 0);
    v->on = 1;
    v->note = (uint8_t)n;
    v->loop = (uint8_t)l;
    v->cph = v->mph = 0.0f;
    v->cinc = mtof((float)n) * (1.0f / EN_SR);
    v->tinv = 1.0f / tunefac;
    ri = par[P_BTONE] * 5 / 101 + LOOP_RAT[l];
    v->minc = v->cinc * RATIO[ri < 0 ? 0 : ri > 4 ? 4 : ri];
    v->amp = vel;
    t60 = 4.2f - (float)(n - 60) * 0.06f;       /* the low bells ring longer (and they are an octave lower now) */
    t60 = fm_clampf(t60, 1.6f, 5.0f) * LOOP_DEC[l];
    v->adec = fm_expf(-6.9f / (t60 * EN_SR));
    /* Bell tone: 0 a round, nearly pure tone; 100 a long metallic clang (index in radians, as turns) */
    v->idx = (0.10f + 5.2f * btone * btone) * LOOP_IDX[l] * (0.6f + 0.4f * vel) * (1.0f / FM_TWO_PI);
    v->idec = fm_expf(-6.9f / ((0.35f + 2.6f * btone) * EN_SR));
    v->att = 0.0f;
    v->fc0 = 900.0f + 7000.0f * btone;           /* the strike's brightness: two poles, closing as the bell dies */
    v->lp1 = v->lp2 = 0.0f;
    p = (LOOP_PAN[l] + 1.0f) * (FM_PI / 4.0f);
    v->gl = fm_cosf(p);
    v->gr = fm_sinf(p);
    v->wait = wait;
    en_loop_glow[l] = 1.0f;
    midi(0x91, (uint32_t)n, (uint32_t)(vel * 110.0f));
}

static void bell_ring(int l, int slot)
{
    int n = bell_note(l, loop_note[l][slot]);
    float vel = (float)loop_vel[l][slot] * 0.01f;
    int32_t wait = irand(2600);                 /* a human hand: up to 60 ms late */
    bell_voice(l, n, vel, wait);
    if (n - 12 >= 36 && frand() < 0.14f + 0.1f * fm_maxf(-arcm, 0.0f))
        bell_voice(l, n - 12, vel * 0.55f, wait + 300 + irand(2000));  /* now and then, its octave below (more when sparse) */
}

/* ---------------------------------------------------------------- pulse --- */
static const uint8_t DRUM_ROT[EN_NDRUM] = {0, 2, 3};
static int drum_k[EN_NDRUM], drum_kb[EN_NDRUM], drum_rot[EN_NDRUM], pulse_rest;   /* rest: bars left */

static void drum_publish(int d)
{
    drum_pat[d] = en_euclid(drum_k[d], EN_DRUM_N[d], drum_rot[d]);
    en_drum_pat[d] = drum_pat[d];
}

/* The Signal knob is two knobs in one. From 0 to 50 it brings in the signals (the transmissions, shimmers, hollow resonances and sub
 * pulses), 0 to full; from 50 to 100 it swaps them for the pings and the frozen particles of the sonar, 0 to full. */
static int sig_zone_b(void) { return par[P_GLITCH] > 50; }
static int sig_amt(void)                        /* how much of the zone's voices, 0..100 */
{
    return sig_zone_b() ? (par[P_GLITCH] - 50) * 2 : par[P_GLITCH] * 2;
}

static void drum_home(int d)                    /* a pattern's home: the kick follows Hits, the other two follow Signal */
{
    int amt = d == 0 ? par[P_HITS] : (d == 2 && sig_zone_b() ? 0 : sig_amt());
    int kmax = d == 1 && !sig_zone_b() ? 3 : DRUM_KMAX[d];     /* the hollow resonances are sparser than the pings */
    drum_kb[d] = drum_k[d] = (amt * kmax + 50) / 100;
    drum_rot[d] = DRUM_ROT[d];
    drum_publish(d);
}

static void drums_pattern(void)
{
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        drum_home(d);
}

static void drums_evolve(void)                  /* a bar: a pattern turns, or gains or loses a hit */
{
    int d = irand(EN_NDRUM), n = EN_DRUM_N[d];
    if (!drum_kb[d])
        return;
    if (frand() < 0.5f) {
        drum_rot[d] = (drum_rot[d] + (frand() < 0.5f ? 1 : n - 1)) % n;
    } else {
        int k = drum_k[d] + (frand() < 0.5f ? 1 : -1);
        if (k >= drum_kb[d] - 1 && k <= drum_kb[d] + 1 && k >= 1 && k <= n)
            drum_k[d] = k;
    }
    drum_publish(d);
}

static void sig_fire(float vel)                  /* a transmission, or now and then a shimmer */
{
    static const float MR[6] = {1.0f, 1.414f, 2.0f, 2.756f, 3.5f, 5.19f};
    sig_t *v = 0;
    int i, n;
    float pan = (frand() * 2.0f - 1.0f) * 0.75f, tl, atk;
    for (i = 0; i < NSG; i++)
        if (!sg[i].on) {
            v = &sg[i];
            break;
        }
    if (!v)
        return;                                 /* all three still ring: let them, rather than cut one off */
    v->on = 1;
    v->vel = vel;
    v->pl = fm_cosf((pan + 1.0f) * (FM_PI / 4.0f));
    v->pr = fm_sinf((pan + 1.0f) * (FM_PI / 4.0f));
    v->cph = frand();
    v->mph = frand();
    v->att = 0.0f;
    v->t = 0.0f;
    v->amp_ph = frand();
    v->d1 = 6.0f + 12.0f * frand();
    v->d1r = (0.05f + 0.25f * frand()) * (1.0f / EN_SR);
    v->d1p = frand();
    v->d2 = 2.0f + 3.0f * frand();
    v->d2r = (0.3f + 0.6f * frand()) * (1.0f / EN_SR);
    v->d2p = frand();
    v->lp[0] = v->lp[1] = v->lp[2] = v->lp[3] = 0.0f;
    if (frand() < 0.7f) {                       /* a transmission: low, FM, a slow bloom */
        n = 48 + chord_pcs[irand(chord_nt)] + 12 * irand(2);
        atk = 0.08f + 0.22f * frand();
        tl = 2.5f + 3.0f * frand();
        v->idxp = 1.0f + 1.6f * frand();
        v->ratio = MR[irand(6)];
        v->amd = 0.1f + 0.2f * frand();
        v->amr = (1.5f + 4.5f * frand()) * (1.0f / EN_SR);
        v->lpc = 0.2f;
    } else {                                    /* a shimmer: higher, softer, glassier, more slowly in */
        n = 64 + chord_pcs[irand(chord_nt)] + 12 * irand(2);
        atk = 0.35f + 0.5f * frand();
        tl = 2.0f + 2.5f * frand();
        v->idxp = 0.5f + 0.7f * frand();
        v->ratio = frand() < 0.5f ? 2.756f : 3.5f;
        v->amd = 0.2f + 0.15f * frand();
        v->amr = (4.0f + 3.0f * frand()) * (1.0f / EN_SR);
        v->lpc = 0.3f;
    }
    v->inc = mtof((float)n) * (1.0f / EN_SR);
    v->atk_k = 1.0f / (atk * EN_SR);
    v->dk = fm_expf(-6.9f / (tl * EN_SR));
    v->amp = 1.0f;
    v->len = tl * 1.4f * EN_SR;
    v->slide = (frand() * 2.0f - 1.0f) * 35.0f / (tl * EN_SR);          /* up to 35 cents, either way, over its life */
}

static void sonar_fire(float vel)
{
    static const float PR[3] = {1.0f, 2.756f, 5.404f};          /* a struck bar's partials: metal, not a string */
    son_t *v = &son[son_next];
    int i, n;
    float pan = (frand() * 2.0f - 1.0f) * 0.7f, f, t60;
    son_next = (son_next + 1) % NSON;
    v->on = 1;
    v->pl = fm_cosf((pan + 1.0f) * (FM_PI / 4.0f));
    v->pr = fm_sinf((pan + 1.0f) * (FM_PI / 4.0f));
    if (frand() < 0.55f) {                      /* a ping */
        n = 60 + chord_pcs[irand(chord_nt)] + 12 * irand(2);
        f = mtof((float)n);
        t60 = 1.6f + 0.8f * frand();
        v->np = 2;
        v->inc[0] = f * (1.0f / EN_SR);
        v->inc[1] = 2.0f * f * (1.0f / EN_SR);
        v->a[0] = 0.5f * vel;
        v->a[1] = 0.07f * vel;
        v->dk[0] = fm_expf(-6.9f / (t60 * EN_SR));
        v->dk[1] = fm_expf(-6.9f / (0.5f * t60 * EN_SR));
        v->ph[0] = v->ph[1] = 0.0f;
    } else {                                    /* frozen particles */
        n = 72 + chord_pcs[irand(chord_nt)] + 12 * irand(2);
        f = mtof((float)n);
        t60 = 0.25f + 0.35f * frand();
        v->np = 3;
        for (i = 0; i < 3; i++) {
            v->inc[i] = f * PR[i] * (1.0f / EN_SR);
            v->a[i] = (i == 0 ? 0.32f : (i == 1 ? 0.2f : 0.1f)) * vel;
            v->dk[i] = fm_expf(-6.9f / (t60 * (1.0f - 0.25f * (float)i) * EN_SR));
            v->ph[i] = 0.0f;
        }
    }
}

static void hol_fire(float vel)                  /* a hollow resonance, or one time in four a deep sub pulse */
{
    static const float HR[4] = {1.0f, 1.504f, 2.51f, 3.77f}, HA[4] = {1.0f, 0.6f, 0.35f, 0.2f}, HT[4] = {1.8f, 1.3f, 0.9f, 0.6f};
    hol_t *v = 0;
    int i, n;
    float pan = (frand() * 2.0f - 1.0f) * 0.6f, f, atk, sc;
    for (i = 0; i < NHL; i++)
        if (!hl[i].on) {
            v = &hl[i];
            break;
        }
    if (!v)
        return;
    v->on = 1;
    v->vel = vel;
    v->att = 0.0f;
    v->bend = 1.0f;
    v->pl = fm_cosf((pan + 1.0f) * (FM_PI / 4.0f));
    v->pr = fm_sinf((pan + 1.0f) * (FM_PI / 4.0f));
    v->lp[0] = v->lp[1] = v->nb1 = v->nb2 = 0.0f;
    v->sub = (uint8_t)(frand() < 0.25f);
    if (v->sub) {                               /* the sub pulse: a sine, and a faint octave so that small speakers hear it */
        f = mtof((float)(31 + chord_pcs[0]));
        v->np = 2;
        v->ph[0] = v->ph[1] = 0.0f;
        v->inc[0] = f * (1.0f / EN_SR);
        v->inc[1] = 2.0f * f * (1.0f / EN_SR);
        v->a[0] = 1.0f;
        v->a[1] = 0.25f;
        sc = 1.2f + 0.6f * frand();
        v->dk[0] = fm_expf(-6.9f / (sc * EN_SR));
        v->dk[1] = fm_expf(-6.9f / (0.6f * sc * EN_SR));
        atk = 0.05f;
        v->btgt = 0.94f;
        v->br = 0.0f;
    } else {
        n = 36 + chord_pcs[irand(chord_nt)] + 12 * irand(2);
        f = mtof((float)n);
        sc = 0.8f + 0.6f * frand();
        v->np = 4;
        for (i = 0; i < 4; i++) {
            v->ph[i] = 0.0f;
            v->inc[i] = f * HR[i] * (1.0f / EN_SR);
            v->a[i] = HA[i] * 0.8f;
            v->dk[i] = fm_expf(-6.9f / (HT[i] * sc * EN_SR));
        }
        atk = 0.025f + 0.02f * frand();
        v->btgt = 0.985f;
        v->br = 0.35f;                          /* the breath of noise */
    }
    v->atk_k = 1.0f / (atk * EN_SR);
    v->bk = 0.0004f;
    v->brk = fm_expf(-6.9f / (0.09f * EN_SR));
}

static void drum_fire(int d, float vel)
{
    drum_t *v = &drum[d];
    v->on = 1;
    v->amp = vel;
    v->att = 0.0f;
    switch (d) {
    case 0: {                                   /* thump: the chord's root, very low, falling into place */
        float f = mtof((float)(28 + chord_pcs[0]));
        v->note = DRUM_GM[0];
        v->inc = f * 2.4f * (1.0f / EN_SR);
        v->inc_end = f * (1.0f / EN_SR);
        v->adec = fm_expf(-6.9f / (0.7f * EN_SR));
        break;
    }
    case 1:                                     /* the hollow resonances have a voice of their own (hl) */
        v->on = 0;
        v->note = DRUM_GM[1];
        if (sig_zone_b())
            sonar_fire(vel);                    /* 50..100: the pings and the frozen particles */
        else
            hol_fire(vel);                      /* 0..50: a hollow resonance, or a sub pulse */
        break;
    default:                                    /* so have the transmissions (sg) */
        v->on = 0;
        v->note = DRUM_GM[2];
        sig_fire(vel);
        break;
    }
    en_drum_glow[d] = 1.0f;
    midi(0x99, v->note, (uint32_t)(vel * 100.0f));
    midi(0x89, v->note, 0);
}

static void drum_hit(int d, float vel)
{
    int32_t w = 0;
    if ((d == 2 || (d == 1 && !sig_zone_b())) && frand() < 0.5f)     /* the signals are late, off the grid, half the time: floating */
        w = 1 + (int32_t)(frand() * 0.7f * step_len);
    if (w > 0) {
        drum[d].wait = w;
        drum[d].pend = vel;
    } else {
        drum_fire(d, vel);
    }
}

static int32_t drums_wait(void)                 /* samples to the next hit that waits; 0: none */
{
    int32_t m = 0;
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        if (drum[d].wait > 0 && (!m || drum[d].wait < m))
            m = drum[d].wait;
    return m;
}

static void drums_wait_step(int32_t k)          /* k samples went by: hits whose wait is over */
{
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        if (drum[d].wait > 0 && (drum[d].wait -= k) <= 0) {
            drum[d].wait = 0;
            drum_fire(d, drum[d].pend);
        }
}

/* ------------------------------------------------------------- texture --- */
/* The pulse page's third knob: a weather, more and more of it as it goes up. The cosmic wind: noise through a dark
 * low-pass with next to no resonance, its cutoff drifting slowly. A gust swells in over 1 to 3 s, hangs, and fades out over
 * 3 to 6 s; it is never struck, never on the grid. Two gusts overlap and breathe against each other (the second joins from
 * about a third), and the further up the knob, the closer together and the louder they come. From about a quarter,
 * now and then (on the bars) a bullroarer: a low, rough tone on the chord's root, swung round the room, faster and higher
 * in the middle, whirring in the amplitude and circling in the pan. From a third, a gong, also on the root, its upper
 * partials blooming after the strike. All dark: nothing above a few kHz, and all of it through the echo and the plate. Level
 * is the pulse's Level. (Rain and static, which were here, are gone.) */
#define NWIND 2
#define TEX_WIND_RSEND 0.55f                     /* the wind's send to the plate: it lives in the reverb */
typedef struct {
    uint8_t stage;                               /* 0 resting, 1 swelling in, 2 hanging, 3 fading out */
    float t, tk;                                 /* progress through the swell or the fade (0..1), and its step per sample */
    float env, level;                            /* the envelope (0..1), and how loud this gust is */
    float fc, depth, lph, linc;                  /* the cutoff's centre (Hz), its reach (octaves), its slow LFO (turns, per sample) */
    float lo[2], bd[2], rum[2];                  /* the low-pass (a state-variable filter) and a rumble-catcher, left and right */
    int32_t left;                                /* samples to the next gust (resting), or to the end of the hang */
} wind_t;
static wind_t wind[NWIND];
static float tex, tex_gain;
static float tex_ww, tex_bw, tex_gw, tex_wws, tex_bws, tex_gws;   /* the wind's and the bullroarer's weight along the knob, and smoothed */
static void tex_weights(void)                    /* wind to 40%, wind and bullroarer to 60%, the bullroarer to 85%, the cosmic gong from 90% */
{
    float up = fm_clampf((tex - 0.4f) * 5.0f, 0.0f, 1.0f), gg = fm_clampf((tex - 0.85f) * 20.0f, 0.0f, 1.0f);
    tex_ww = 1.0f - up;
    tex_bw = up * (1.0f - gg);
    tex_gw = gg;
}
static uint32_t tn = 0x2545F491u;
static inline uint32_t tnext(void)
{
    tn = tn * 1664525u + 1013904223u;
    return tn ^ (tn >> 15);
}
static struct {
    uint8_t on;
    float t, dur, f0, rph, p1, p2, lp1, lp2, v, env, fr, f, a, lpc;
} br;
#define GONGP 8
#define GONG_TWINS 4                             /* the lowest this many partials have a detuned twin (the shimmer) */
/* the cosmic gong: a colossal, inharmonic bar of metal, very low (the root at 50 to 90 Hz), its partials crowded where they beat
 * against each other (2.76 and 3.0, say). It is never struck: there is no mallet and no edge. Every partial swells in, the
 * low ones over a second or so, the high ones over several, as if something were waking, and the whole of it sinks a little
 * flat as it rings for the better part of a minute, with two slow waves swelling through it in turn and a sub rumble
 * underneath. */
static const float GONG_R[GONGP] = {1.0f, 2.0f, 2.76f, 3.0f, 4.07f, 5.43f, 6.8f, 8.2f};
static const float GONG_A[GONGP] = {0.5f, 0.9f, 0.9f, 0.8f, 0.7f, 0.5f, 0.35f, 0.22f};
static const float GONG_T60[GONGP] = {40.0f, 36.0f, 28.0f, 25.0f, 20.0f, 16.0f, 12.0f, 9.0f};      /* to -60 dB, s */
static const float GONG_BLOOM[GONGP] = {0.5f, 0.6f, 0.9f, 1.2f, 1.8f, 2.6f, 3.5f, 4.5f};           /* to 63%, s */
static struct {
    uint8_t on;
    float ph[GONGP], ph2[GONGP], inc[GONGP], inc2[GONGP], rise[GONGP], rk[GONGP], dec[GONGP], dk[GONGP], strike, mal;
    float bend, bk, w1, w2, rum1, rum2, rumv, rumd;   /* the sag, two waves (phases), the rumble's filters and envelope */
    int32_t left;
} gong;

static void wind_gust(wind_t *w, int i)          /* a new gust: its swell, its loudness, where its cutoff wanders */
{
    w->stage = 1;
    w->t = 0.0f;
    w->tk = 1.0f / ((1.0f + 2.0f * frand()) * EN_SR);           /* in over 1..3 s */
    w->level = 0.55f + 0.45f * frand();
    w->fc = 380.0f + 620.0f * frand() + 140.0f * (float)i;      /* the centre, dark: ~400 Hz to ~1.1 kHz */
    w->depth = 0.5f + 0.5f * frand();                           /* up to an octave either way */
    w->lph = frand();
    w->linc = (0.03f + 0.09f * frand()) * (1.0f / EN_SR);       /* a turn in 8 to 33 s */
}

static void wind_fade(wind_t *w)                 /* the gust lets go: out over 3..6 s, from where it is */
{
    w->tk = 1.0f / ((3.0f + 3.0f * frand()) * EN_SR);
    if (w->stage == 1)
        w->t = 1.0f - w->t;                       /* the swell's curve and the fade's meet at the same level */
    else
        w->t = 0.0f;
    w->stage = 3;
}

static void wind_step(uint32_t n)                /* once a chunk: the gusts' stages and envelopes */
{
    int i;
    const float dn = (float)n;
    for (i = 0; i < NWIND; i++) {
        wind_t *w = &wind[i];
        w->lph += w->linc * dn;
        if (w->lph >= 1.0f)
            w->lph -= 1.0f;
        if (w->stage == 0) {
            w->env = 0.0f;
            if (tex > 0.0f && tex_ww > 0.0f && en_playing && (i == 0 || tex > 0.3f)) {
                w->left -= (int32_t)n;
                if (w->left <= 0)
                    wind_gust(w, i);
            }
        } else if (w->stage == 1) {
            if (tex <= 0.0f || tex_ww <= 0.0f) {
                wind_fade(w);
            } else {
                w->t += w->tk * dn;
                if (w->t >= 1.0f) {
                    w->stage = 2;
                    w->env = 1.0f;
                    w->left = (int32_t)((0.5f + 3.5f * frand()) * EN_SR);
                } else {
                    w->env = 0.5f - 0.5f * sine(0.25f + 0.5f * w->t);       /* a raised cosine: 0 to 1 */
                }
            }
        } else if (w->stage == 2) {
            w->left -= (int32_t)n;
            if (w->left <= 0 || tex <= 0.0f || tex_ww <= 0.0f)
                wind_fade(w);
        }
        if (w->stage == 3) {
            w->t += w->tk * dn;
            if (w->t >= 1.0f) {
                float k = 1.0f - fm_minf(tex, 0.6f);
                w->stage = 0;
                w->env = 0.0f;
                /* till the next: a few seconds when the knob is high, up to a minute when it is low (the second gust, longer) */
                w->left = (int32_t)((((i ? 5.0f : 2.0f) + (i ? 40.0f : 26.0f) * k * k) * (0.4f + 1.2f * frand())) * EN_SR);
            } else {
                w->env = 0.5f + 0.5f * sine(0.25f + 0.5f * w->t);          /* 1 to 0 */
            }
        }
    }
}

static void br_start(void)                       /* a bullroarer, on the chord's root */
{
    br.on = 1;
    br.t = 0.0f;
    br.dur = 4.0f + 4.0f * frand();
    br.f0 = mtof((float)(36 + chord_pcs[0]));
    br.rph = frand();
    br.p1 = br.p2 = 0.0f;
    br.lp1 = br.lp2 = 0.0f;
}

static void gong_start(void)                     /* the cosmic gong, on the chord's root, in the sub-bass */
{
    int i;
    float f = mtof((float)(31 + chord_pcs[0]));
    gong.on = 1;
    gong.strike = 0.0f;
    gong.left = (int32_t)(40.0f * EN_SR);
    gong.bend = 1.0f;
    gong.bk = 1.0f - 1.1e-8f;                    /* about 20 cents flat after 25 s */
    gong.w1 = frand();
    gong.w2 = frand();
    gong.rum1 = gong.rum2 = 0.0f;
    gong.rumv = 0.0f;
    gong.rumd = 1.0f;
    for (i = 0; i < GONGP; i++) {
        gong.ph[i] = frand();
        gong.ph2[i] = frand();
        gong.inc[i] = f * GONG_R[i] * (1.0f / EN_SR);
        gong.inc2[i] = gong.inc[i] * (1.0f + 0.003f * (0.6f + 0.5f * (float)i));   /* a shimmer: beats from 0.1 Hz up to ~10 Hz */
        gong.rise[i] = 0.0f;
        gong.rk[i] = 1.0f / (GONG_BLOOM[i] * EN_SR);
        gong.dec[i] = 1.0f;
        gong.dk[i] = fm_expf(-6.9f / (GONG_T60[i] * EN_SR));
    }
}

static int32_t br_wait;                          /* samples to the next bullroarer (0: not set yet) */
static void br_timer(uint32_t n)                 /* a chunk: the bullroarer comes by the clock, not the bar, and never on a beat */
{
    float u;
    if (tex_bw <= 0.0f || !en_playing || br.on)
        return;
    if (br_wait <= 0) {                          /* first one: soon; then the gap is irregular, shorter as Texture goes up */
        br_wait = (int32_t)((5.0f + 15.0f * frand()) * EN_SR);
        return;
    }
    br_wait -= (int32_t)n;
    if (br_wait > 0)
        return;
    u = 1.0f - fm_clampf((tex - 0.4f) * (1.0f / 0.45f), 0.0f, 1.0f);   /* 0 where the bullroarer's range ends */
    br_start();
    br_wait = (int32_t)((4.0f + (8.0f + 40.0f * u * u) * (0.3f + 1.4f * frand())) * EN_SR);
}

static int32_t gong_wait;                        /* samples to the next strike (0: not set yet) */
static void gong_timer(uint32_t n)               /* a chunk: from 90% of Texture the cosmic gong, once it has rung out, now and then */
{
    float sx;
    if (tex_gw <= 0.0f || !en_playing || gong.on)
        return;
    if (gong_wait <= 0) {
        gong_wait = (int32_t)((1.0f + 2.0f * frand()) * EN_SR);
        return;
    }
    gong_wait -= (int32_t)n;
    if (gong_wait > 0)
        return;
    sx = fm_clampf((tex - 0.9f) * 10.0f, 0.0f, 1.0f);
    gong_start();
    gong_wait = (int32_t)((6.0f + 18.0f * frand()) * (1.3f - 0.4f * sx) * EN_SR);
}

/* the grid: one call a sixteenth (MIDI clock: 6 ticks) */
static uint32_t sixteenth;
static void tick(void)
{
    int d, l;
    const float pa = fm_clampf(1.0f + 1.3f * arcm, 0.3f, 1.15f);   /* the arc: the pulse fades (never out) */
    if ((sixteenth & 15u) == 0u) {              /* a bar: Evolve's rests and turns */
        if (pulse_rest > 0)
            pulse_rest--;
        else if (frand() < evolve * 0.015f)
            pulse_rest = 2 + irand(3);           /* a short breath: 2 to 4 bars */
        en_pulse_rest = (uint8_t)(pulse_rest > 0);
        if (frand() < evolve * 0.25f)
            drums_evolve();
        bass_bar();
    }
    for (d = 0; d < EN_NDRUM; d++) {
        if (drum_pat[d] >> drum_pos[d] & 1u && !pulse_rest &&
            (d == 0 || (glit > 0.0f && frand() < (d == 1 ? (sig_zone_b() ? 1.0f : 0.3f + 0.3f * sig_amt() * 0.01f) : 0.1f + 0.25f * sig_amt() * 0.01f))))
            drum_hit(d, ((drum_pos[d] == 0 ? 0.95f : 0.6f) + 0.25f * frand()) * pa);
        en_drum_pos[d] = drum_pos[d];
        if (++drum_pos[d] >= EN_DRUM_N[d])
            drum_pos[d] = 0;
    }
    if (glit > 0.0f && !pulse_rest && !sig_zone_b() && frand() < glit * 0.024f * (1.0f + evolve))
        drum_hit(2, (0.5f + 0.5f * frand()) * pa);           /* a stray glitch, between the patterns' */
    if ((sixteenth & 3u) == 0u) {               /* the loops step in quarter notes */
        for (l = 0; l < EN_NLOOP; l++) {
            int s = loop_pos[l];
            if (loop_note[l][s] >= 0 && !loop_rest[l])
                bell_ring(l, s);
            en_loop_pos[l] = (uint8_t)s;
            if (++loop_pos[l] >= EN_LOOP_LEN[l]) {
                loop_pos[l] = 0;
                loop_pass(l);
            }
        }
    }
    if ((sixteenth & 15u) == 0u && change_pending && !en_frozen) {   /* chords move on the bar */
        change_pending = 0;
        chord_change();
    }
    sixteenth++;
    en_bars = sixteenth;
}

/* ------------------------------------------------- reverb: Dattorro's plate --- */
/* J. Dattorro, "Effect Design, Part 1", JAES 1997 (as in FoMni): a predelay, four input diffusers,
 * then a figure-eight tank of two halves, each a modulated allpass, a delay, a damping lowpass, an
 * allpass and a delay, feeding the other half. Stereo out from seven taps a side. The paper's lengths
 * are for 29761 Hz; DS() scales them to 44.1 kHz. */
#define DS(n) (((n) * 14818 + 5000) / 10000)          /* 44100 / 29761 */
#define PRE_MAX 3308                                 /* the pre-delay's longest: 75 ms (the page's Predelay) */
#define PRE_N (PRE_MAX + 4)
#define EXC DS(16)
enum { L_PRE, L_IN1, L_IN2, L_IN3, L_IN4, L_APL, L_D1L, L_AP2L, L_D2L, L_APR, L_D1R, L_AP2R, L_D2R, L_N };
static const int DL_LEN[L_N] = {PRE_N, DS(142), DS(107), DS(379), DS(277), DS(672) + EXC + 2, DS(4453), DS(1800),
                                DS(3720), DS(908) + EXC + 2, DS(4217), DS(2656), DS(3163)};
#define DL_TOTAL (PRE_N + DS(142) + DS(107) + DS(379) + DS(277) + DS(672) + DS(4453) + DS(1800) + DS(3720) + DS(908) + \
                  DS(4217) + DS(2656) + DS(3163) + 2 * (EXC + 2))
static float pl_buf[DL_TOTAL] EN_POOL;
typedef struct {
    float *b;
    int n, i;
} dl_t;
static dl_t dl[L_N];
static float pre_now = 1323.0f, pre_t = 1323.0f, pl_dk = 0.24f;   /* the pre-delay now and as set; the tank's damping */
static float pl_bw, pl_damp_l, pl_damp_r, pl_decay = 0.5f, pl_decay_t = 0.5f, pl_dd2 = 0.5f, lfo_s, lfo_c = 1.0f;
/* The nebula. Size and the Reverb's level both pushed to the top (from 90, all the way at 100): the tank rings
 * on for minutes (a decay to 0.985, the input eased down so it swells instead of clipping), its modulation quickens to a
 * slow warble that detunes the tail, its damping breathes, a slow tide lifts and lowers it, the wet gets wider and louder and
 * the dry sinks into it. neb is the aim, neb_s where it is (eased: a turn is a slow bloom); rev_comp the input's trim. */
static float neb, neb_s, rev_comp = 1.0f, lfo_k = 0.0001f, pl_dk_e = 0.24f, rin_hp;

static inline float tap(const dl_t *d, int k)
{
    int j = d->i - k;
    return d->b[j < 0 ? j + d->n : j];
}
static inline void push(dl_t *d, float x)
{
    d->b[d->i] = x;
    if (++d->i >= d->n)
        d->i = 0;
}
static inline float allpass(dl_t *d, int len, float x, float g)
{
    float z = tap(d, len), v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}
static inline float allpass_mod(dl_t *d, float len, float x, float g)
{
    int k = (int)len;
    float f = len - (float)k, z = tap(d, k) + (tap(d, k + 1) - tap(d, k)) * f, v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}

static inline void reverb(float in, float *ol, float *or_)
{
    float x, a, b, fb_l = tap(&dl[L_D2R], DS(3163)), fb_r = tap(&dl[L_D2L], DS(3720));
    rin_hp += 0.0035f * (in - rin_hp);             /* nothing below ~25 Hz goes in: a long tail would pile it up */
    in -= rin_hp;
    push(&dl[L_PRE], in);
    pre_now += (pre_t - pre_now) * 0.0004f;       /* a turn glides, as a tape-speed does */
    {
        int k = (int)pre_now;
        float f = pre_now - (float)k, t0 = tap(&dl[L_PRE], k + 1);
        x = t0 + (tap(&dl[L_PRE], k + 2) - t0) * f;
    }
    pl_bw += 0.42f * (x - pl_bw);
    x = allpass(&dl[L_IN1], DS(142), pl_bw, 0.75f);
    x = allpass(&dl[L_IN2], DS(107), x, 0.75f);
    x = allpass(&dl[L_IN3], DS(379), x, 0.625f);
    x = allpass(&dl[L_IN4], DS(277), x, 0.625f);
    {
        float s = lfo_s + lfo_k * lfo_c, c = lfo_c - lfo_k * s;
        lfo_s = s;
        lfo_c = c;
    }
    a = allpass_mod(&dl[L_APL], (float)DS(672) + (float)EXC * lfo_s, x + pl_decay * fb_l, -0.7f);
    push(&dl[L_D1L], a);
    b = tap(&dl[L_D1L], DS(4453));
    pl_damp_l += pl_dk_e * (b - pl_damp_l);
    b = allpass(&dl[L_AP2L], DS(1800), pl_damp_l * pl_decay, pl_dd2);
    push(&dl[L_D2L], b);
    a = allpass_mod(&dl[L_APR], (float)DS(908) + (float)EXC * lfo_c, x + pl_decay * fb_r, -0.7f);
    push(&dl[L_D1R], a);
    b = tap(&dl[L_D1R], DS(4217));
    pl_damp_r += pl_dk_e * (b - pl_damp_r);
    b = allpass(&dl[L_AP2R], DS(2656), pl_damp_r * pl_decay, pl_dd2);
    push(&dl[L_D2R], b);
    *ol = 0.6f * (tap(&dl[L_D1R], DS(266)) + tap(&dl[L_D1R], DS(2974)) - tap(&dl[L_AP2R], DS(1913)) +
                  tap(&dl[L_D2R], DS(1996)) - tap(&dl[L_D1L], DS(1990)) - tap(&dl[L_AP2L], DS(187)) -
                  tap(&dl[L_D2L], DS(1066)));
    *or_ = 0.6f * (tap(&dl[L_D1L], DS(353)) + tap(&dl[L_D1L], DS(3627)) - tap(&dl[L_AP2L], DS(1228)) +
                   tap(&dl[L_D2L], DS(2673)) - tap(&dl[L_D1R], DS(2111)) - tap(&dl[L_AP2R], DS(335)) -
                   tap(&dl[L_D2R], DS(121)));
}

static void plate_init(void)
{
    float *p = pl_buf;
    int k, i;
    for (k = 0; k < L_N; k++) {
        dl[k].b = p;
        dl[k].n = DL_LEN[k];
        dl[k].i = 0;
        p += DL_LEN[k];
    }
    for (i = 0; i < DL_TOTAL; i++)
        pl_buf[i] = 0.0f;
    pl_bw = pl_damp_l = pl_damp_r = 0.0f;
    rin_hp = 0.0f;
    neb_s = 0.0f;
    pre_now = pre_t;
    lfo_s = 0.0f;
    lfo_c = 1.0f;
}

/* ------------------------------------------------------ echo: a Space Echo --- */
/* A Roland RE-201: a loop of tape, one record head and three playback heads 1 : 2 : 3 along it. Which heads sound, and
 * whether the spring reverb does, is the 12-position mode selector (EMODE_HEADS). The repeat rate is the motor's speed:
 * faster is a shorter delay and a brighter tone, slower longer and darker, and a turn bends the pitch of everything on
 * the tape as the motor speeds up or slows down. The intensity is the heads' output fed back to the record head: past
 * about two o'clock it is more than 1 and the loop howls, held down only by the tape's saturation, which also warms each
 * pass. Each pass is darker (a low-pass in the feedback), with a little wow and flutter. The tape runs at a quarter
 * rate (11 kHz, 16-bit, mono): it loses its highs anyway. With Motion the heads wander across the field.
 * The spring reverb is two short loops of allpass filters (dispersion: the lows lag the highs, the "drip"), for the
 * modes 5 to 12, at the Reverb page's level; it is only computed while a mode wants it. */
#define TAPE_N 22050                             /* 2 s at 11.025 kHz: head 3 at the slowest, 1.8 s, with its wow */
#define TAPE_SR 11025.0f
static int16_t tape[TAPE_N] EN_POOL;
static int tape_w, tape_ph;
static float tape_acc, tape_lp, tape_hp, tape_fa = 0.34f, tape_oa = 0.7f;   /* the feedback's and the output's low-pass */
static float tape_d = 0.0f, tape_d_t = 4000.0f;  /* head 1's delay (tape samples), now and as the knob has it */
static float hsel[3], hsel_t[3], fbnorm = 1.0f, outnorm = 1.0f;   /* the heads sounding (smoothed), their norms */
static float hg[6] = {0.8f, 0.6f, 0.0f, 0.8f, 0.7f, 0.7f};      /* the heads' pan gains: head k left, right */
static float tp_l, tp_r, tc_l, tc_r, olp_l, olp_r;               /* the output between tape samples */
static float wow_a, wow_b;
static uint8_t spring_on;
#define SPR_STAGES 12
#define SPR_A 1301                               /* the springs' loops: 29.5 ms and 35.2 ms */
#define SPR_B 1553
typedef struct {
    float *b;
    int n, i;
    float ap[SPR_STAGES], lp, g;
} spring_t;
static float spr_buf[SPR_A + SPR_B] EN_POOL;
static spring_t spr[2];
static float spr_g, spr_hp;
static uint8_t spr_clear;

static inline float tape_read(float d)           /* d tape samples ago */
{
    int k = (int)d, i0, i1;
    float f = d - (float)k, a, c;
    i0 = tape_w - k;
    i1 = i0 - 1;
    if (i0 < 0)
        i0 += TAPE_N;
    if (i1 < 0)
        i1 += TAPE_N;
    a = (float)tape[i0];
    c = (float)tape[i1];
    return (a + (c - a) * f) * (1.0f / 12000.0f);
}
static inline int16_t s16(float x)
{
    x *= 12000.0f;
    return (int16_t)(x > 32767.0f ? 32767.0f : x < -32767.0f ? -32767.0f : x);
}

static void spring_init(void)
{
    int i, k;
    spr[0].b = spr_buf;
    spr[0].n = SPR_A;
    spr[0].g = 0.93f;                            /* about 2.8 s to -60 dB round the loop */
    spr[1].b = spr_buf + SPR_A;
    spr[1].n = SPR_B;
    spr[1].g = 0.92f;
    for (i = 0; i < SPR_A + SPR_B; i++)
        spr_buf[i] = 0.0f;
    for (k = 0; k < 2; k++) {
        spr[k].i = 0;
        spr[k].lp = 0.0f;
        for (i = 0; i < SPR_STAGES; i++)
            spr[k].ap[i] = 0.0f;
    }
    spr_g = spr_hp = 0.0f;
    spr_clear = 0;
}

/* one sample through the two springs: in, a mono send; out a spring to a side */
static inline void spring(float in, float *sl, float *sr)
{
    float o[2], x;
    int k, j;
    spr_g += ((spring_on ? 1.0f : 0.0f) - spr_g) * 0.0006f;
    if (spr_g < 1e-4f && !spring_on) {
        if (spr_clear) {                         /* off for good: the loops emptied, once */
            spring_init();
        }
        *sl = *sr = 0.0f;
        return;
    }
    spr_clear = 1;
    spr_hp += 0.02f * (in - spr_hp);             /* a spring has no lows to speak of */
    x = in - spr_hp;
    for (k = 0; k < 2; k++) {
        spring_t *s = &spr[k];
        float y = s->b[s->i], v;
        s->lp += 0.42f * (y - s->lp);            /* the highs die first, round the loop */
        v = x * 0.5f + s->lp * s->g;
        for (j = 0; j < SPR_STAGES; j++) {       /* the dispersion: a chain of allpasses, a = -0.78 */
            float w = -0.78f * v + s->ap[j];
            s->ap[j] = fm_flush(v + 0.78f * w);
            v = w;
        }
        s->b[s->i] = fm_flush(v);
        if (++s->i >= s->n)
            s->i = 0;
        o[k] = y;
    }
    *sl = o[0] * spr_g;
    *sr = o[1] * spr_g;
}

static void erate_set(void)                      /* Repeat Rate: the motor's target speed, and the tone that goes with it */
{
    float fast = (float)par[P_ERATE] * 0.01f;
    tape_d_t = erate_secs(par[P_ERATE]) * TAPE_SR;
    if (tape_d <= 0.0f)
        tape_d = tape_d_t;
    tape_fa = 0.26f + 0.30f * fast;              /* faster tape, brighter repeats (the feedback's pole) */
    tape_oa = 0.55f + 0.40f * fast;              /* and the heads' output */
}

static void emode_set(void)                      /* the mode selector */
{
    int m = par[P_EMODE], i, n = 0;
    for (i = 0; i < 3; i++) {
        hsel_t[i] = (float)(EMODE_HEADS[m] >> i & 1);
        n += EMODE_HEADS[m] >> i & 1;
    }
    fbnorm = n ? 1.0f / (float)n : 1.0f;         /* the heads' sum, as a feedback of at most Intensity */
    outnorm = n ? fm_sqrtf(fbnorm) : 1.0f;       /* and as a level */
    spring_on = EMODE_SPRING[m];
}

/* once a chunk: where the heads sit in the field (with Motion they wander) */
static void heads_step(uint32_t n)
{
    static const float BASE[3] = {-0.55f, 0.55f, 0.0f};
    int i;
    (void)n;
    for (i = 0; i < 3; i++) {
        float p = fm_clampf(BASE[i] + 0.8f * motion * mod[6 + i].v, -1.0f, 1.0f);
        p = (p + 1.0f) * (FM_PI / 4.0f);
        hg[2 * i] = fm_cosf(p);
        hg[2 * i + 1] = fm_sinf(p);
    }
}

/* one sample of the tape: the input (a mono send) to the record head, the three heads out to a side each */
static inline void echoes(float in, float *el, float *er)
{
    float f;
    tape_acc += in;
    if (++tape_ph >= 4) {                        /* the tape, a quarter of the time */
        float dd, d, w, h, fbs = 0.0f, l = 0.0f, r = 0.0f, x;
        int i;
        tape_ph = 0;
        dd = fm_clampf((tape_d_t - tape_d) * (1.0f / (0.33f * TAPE_SR)), -0.45f, 0.45f);
        tape_d += dd;                            /* the motor: ~1/3 s to its speed; the pitch bends by at most ~45% on the way */
        wow_a += 0.55f * (1.0f / TAPE_SR);
        if (wow_a >= 1.0f)
            wow_a -= 1.0f;
        wow_b += 6.1f * (1.0f / TAPE_SR);
        if (wow_b >= 1.0f)
            wow_b -= 1.0f;
        w = 1.0f + 0.0016f * sine(wow_a) + 0.0008f * sine(wow_b) + 0.003f * motion * mod[5].v;   /* wow, flutter, a drift */
        d = tape_d * w;
        for (i = 0; i < 3; i++) {
            float dk = d * (float)(i + 1);
            hsel[i] += (hsel_t[i] - hsel[i]) * 0.02f;
            if (dk > (float)(TAPE_N - 4))
                dk = (float)(TAPE_N - 4);
            h = tape_read(dk) * hsel[i];
            fbs += h;
            l += h * hg[2 * i];
            r += h * hg[2 * i + 1];
        }
        olp_l += tape_oa * (l * outnorm - olp_l);
        olp_r += tape_oa * (r * outnorm - olp_r);
        tp_l = tc_l;
        tp_r = tc_r;
        tc_l = olp_l;
        tc_r = olp_r;
        tape_lp += tape_fa * (fbs * fbnorm - tape_lp);   /* each time round: darker, thinner */
        tape_hp += 0.03f * (tape_lp - tape_hp);
        x = tape_acc * 0.25f + echo_fb * (tape_lp - tape_hp);
        x = fm_tanhf(x * 0.7f) * (1.0f / 0.7f);          /* the tape's saturation: it holds the howl down, and warms each pass */
        tape_acc = 0.0f;
        if (++tape_w >= TAPE_N)
            tape_w = 0;
        tape[tape_w] = s16(x);
        tape_lp = fm_flush(tape_lp);
        tape_hp = fm_flush(tape_hp);
        olp_l = fm_flush(olp_l);
        olp_r = fm_flush(olp_r);
    }
    f = (float)tape_ph * 0.25f;                  /* between the tape's samples: a line from the last to the next */
    *el = tp_l + (tc_l - tp_l) * f;
    *er = tp_r + (tc_r - tp_r) * f;
}

/* ------------------------------------------------------------ parameters --- */
static int pulse;
static uint32_t ext_age;

/* Tempo runs from 1 beat a minute (a sixteenth every 15 s: the garden nearly still) to 180 (house, techno and drum & bass
 * live between about 120 and 175). A new tempo takes hold at the next clock pulse at the latest: never wait out a slow one. */
/* the plate's decay from Size: as it always was up to 95 (0.956, a long hall), then, over the last five steps, on to 0.985 */
static float rv_decay(int v)
{
    float d = 0.6f + 0.375f * (float)(v < 95 ? v : 95) * 0.01f;
    if (v > 95) {
        float x = (float)(v - 95) * 0.2f;
        d += (0.985f - 0.95625f) * x * x;
    }
    return d;
}

static void neb_set(void)                        /* both knobs in the top tenth: the nebula, from 0 to 1 */
{
    float a = fm_clampf((float)(par[P_RVLVL] - 90) * 0.1f, 0.0f, 1.0f),
          b = fm_clampf((float)(par[P_RVSIZE] - 90) * 0.1f, 0.0f, 1.0f);
    neb = a * a * (3.0f - 2.0f * a) * b * b * (3.0f - 2.0f * b);
}

static void tempo_set(void)
{
    step_len = EN_SR * 60.0f / ((float)par[P_TEMPO] * 4.0f);
    if (pulse_left > step_len * (1.0f / 6.0f))
        pulse_left = step_len * (1.0f / 6.0f);
}

static void apply(int p, int v)
{
    const en_param_t *pi = &PARAMS[p];
    if (v < pi->lo)
        v = pi->lo;
    if (v > pi->hi)
        v = pi->hi;
    par[p] = (int16_t)v;
    switch (p) {
    case P_PAD: pad_vol = (float)(v * v) * 0.0001f; break;
    case P_BELLS: bell_vol = (float)(v * v) * 0.0001f; break;
    case P_BASS: bass_vol = (float)(v * v) * 0.0001f; break;
    case P_PULSE: pulse_vol = (float)(v * v) * 0.0001f; break;
    case P_HITS: drums_pattern(); break;
    case P_BASSOCT:
        if (nsteps && bass.pc >= 0)
            bass_to(bass.pc, BM_SET);
        break;
    case P_BATTACK: bass_tau = bass_attack_tau(v); break;     /* 2 ms .. 2 s: the time constant (95% in three) */
    case P_BCUT: bcut = (float)v * 0.01f; break;
    case P_BRES: bres = (float)v * 0.01f; break;
    case P_BDRIVE: bdrive = (float)v * 0.01f; break;
    case P_BSWEEP: bsweep = (float)v * 0.01f; break;
    case P_TEXTURE: tex = (float)v * 0.01f; tex_weights(); break;
    case P_GLITCH: glit = (float)v * 0.01f; drum_home(1); drum_home(2); break;     /* the sonar and the transmissions */
    case P_DRIFT:
        if (drift_total > 0.0f) {                /* keep the progress, at the new pace */
            float frac = drift_left / drift_total;
            drift_total = drift_secs(v) * EN_SR;
            drift_left = frac * drift_total;
        }
        break;
    case P_ECHO: echo_gain = (float)(v * v) * 0.000214f; break;     /* the wet output: 0 mutes the tape's echoes */
    case P_EMODE: emode_set(); break;
    case P_ERATE: erate_set(); break;
    case P_EINT:                                 /* the feedback: 0.75 at 70%, then up to 1.12: self-oscillation */
        echo_fb = v <= 70 ? (float)v * (0.75f / 70.0f) : 0.75f + (float)(v - 70) * (0.37f / 30.0f);
        break;
    case P_RVLVL: rev_send = (float)(v * v) * 0.0001f; neb_set(); break;
    case P_RVSIZE: pl_decay_t = rv_decay(v); neb_set(); break;
    case P_RVDAMP: pl_dk = 0.6f * fm_exp2f(-2.907f * (float)v * 0.01f); break;   /* 0.6 (bright) .. 0.08 (dark) */
    case P_RVPRE: pre_t = (float)v * 0.75f * 0.001f * EN_SR; break;
    case P_BRIGHT: bright = (float)v; break;
    case P_SWELL: swell = (float)v; break;
    case P_EVOLVE: evolve = (float)v * 0.01f; break;
    case P_BTONE: btone = (float)v * 0.01f; break;
    case P_PADTONE: pad_handoff(); break;        /* the voices cross over as they did for a new key */
    case P_MOTION: motion = (float)v * 0.01f; break;
    case P_BOCT:                                 /* let it be heard now: a bell from the first loop */
        if (en_playing && nsteps) {
            int l, k;
            for (l = 0; l < EN_NLOOP; l++)
                for (k = 0; k < EN_LOOP_LEN[l]; k++)
                    if (loop_note[l][k] >= 0) {
                        bell_ring(l, k);
                        return;
                    }
        }
        break;
    case P_TUNE: arm_tgt = -1.6f * (float)v; break;               /* right: flat. -50..+50 is +80..-80 cents */
    case P_TEMPO:
        tempo_set();
        break;
    case P_ROOT:
        if (nsteps) {
            pad_retarget();
            pad_handoff();
            bass_to(chord_pcs[0], BM_SET);
        }
        break;
    case P_MIDI:
        if (!v)
            en_midi_out(0xB0, 123, 0);
        break;
    default: break;
    }
}

static void pool_set(uint32_t p)
{
    pool = (p | 1u) & 0xFFFu;
    scale_set();
    if (deg >= nsteps)
        deg = 0;
    pad_retarget();
    pad_handoff();
    bass_to(chord_pcs[0], BM_SET);
}

static void regrow(void)                        /* a new piece: fresh loops, home chord, patterns home */
{
    int l;
    for (l = 0; l < EN_NLOOP; l++) {
        loop_regrow(l);
        loop_rest[l] = 0;
    }
    deg = 0;
    pad_retarget();
    pad_handoff();
    bass.rest = 0;
    bass_to(chord_pcs[0], BM_SET);
    pulse_rest = 0;
    en_pulse_rest = 0;
    drums_pattern();
    drift_reset();
    change_pending = 0;
}

static void notes_off(void)
{
    int i;
    for (i = 0; i < 4; i++)
        en_midi_out(0xB0 | (uint32_t)i, 123, 0);
    en_midi_out(0xB9, 123, 0);
}

static void quiet(void)
{
    int i;
    for (i = 0; i < NBELL; i++)
        bell[i].on = 0;
    for (i = 0; i < EN_NDRUM; i++)
        drum[i].on = 0, drum[i].wait = 0;
    for (i = 0; i < NSG; i++)
        sg[i].on = 0;
    for (i = 0; i < NHL; i++)
        hl[i].on = 0;
    for (i = 0; i < NSON; i++)
        son[i].on = 0;
    eg.left = 0;
    eg.gain = 1.0f;
    eg.dkl = 0.0f;
    for (i = 0; i < EN_NPAD; i++)
        pad[i].amp = 0.0f;
    bass.amp = 0.0f;
    bass.gate = 0;
    bass.nx_left = 0;
    bass.duck = 0;
    bass.pend_pc = -1;
    for (i = 0; i < 4; i++)
        bass.y[i] = 0.0f;
    for (i = 0; i < NWIND; i++) {                /* the wind drops at once (a panic) */
        wind[i].stage = 0;
        wind[i].env = 0.0f;
        wind[i].left = 0;
    }
    br.on = gong.on = 0;
    notes_off();
}

void en_init(void)
{
    int i;
    for (i = 0; i <= SN; i++)
        sint[i] = fm_sinf((float)i * (FM_TWO_PI / (float)SN));
    plate_init();
    for (i = 0; i < TAPE_N; i++)
        tape[i] = 0;
    tape_w = tape_ph = 0;
    tape_acc = tape_lp = tape_hp = 0.0f;
    tape_d = 0.0f;
    tp_l = tp_r = tc_l = tc_r = olp_l = olp_r = 0.0f;
    wow_a = 0.0f;
    wow_b = 0.37f;
    for (i = 0; i < 3; i++)
        hsel[i] = 0.0f;
    spring_init();
    q_r = q_w = 0;
    for (i = 0; i < NMOD; i++) {
        mod[i].v = mod[i].tgt = 0.0f;
        mod[i].left = 0;
    }
    for (i = 0; i < EN_NPAD; i++) {
        pad[i].note = pad[i].target = (float)(45 + 6 * i);
        pad[i].pan = PAD_PAN[i];
        pad[i].amp = 0.0f;
        pad[i].ph[0] = 0.0f;
        pad[i].ph[1] = 0.37f;
        pad[i].vib = 0.3f * (float)i;
        pad[i].midi_note = 0;
        pad[i].sg = 0.0f;
        pad[i].hf = 1.0f;
        pad[i].hand = 0;
    }
    arcm = 0.0f;
    pad_gain = 0.0f;
    bass.ph1 = bass.ph2 = bass.phs = 0.0f;
    bass.amp = bass.fenv = 0.0f;
    bass.gate = bass.rest = bass.bars = 0;
    bass.glide_left = 0;
    bass.nx_left = 0;
    bass.duck = 0;
    bass.frise = 0;
    bass.pend_pc = -1;
    bass.pc = -1;
    bass.midi_note = 0;
    for (i = 0; i < 4; i++)
        bass.y[i] = 0.0f;
    for (i = 0; i < NWIND; i++) {
        wind[i].stage = 0;
        wind[i].env = 0.0f;
        wind[i].left = 0;
        wind[i].lph = 0.37f * (float)i;
        wind[i].lo[0] = wind[i].lo[1] = wind[i].bd[0] = wind[i].bd[1] = wind[i].rum[0] = wind[i].rum[1] = 0.0f;
    }
    br.on = gong.on = 0;
    br_wait = 0;
    tex_wws = tex_ww;
    tex_bws = tex_bw;
    tex_gws = tex_gw;
    gong_wait = 0;
    tex_gain = 0.0f;
    for (i = 0; i < NSG; i++)
        sg[i].on = 0;
    for (i = 0; i < NHL; i++)
        hl[i].on = 0;
    for (i = 0; i < NSON; i++)
        son[i].on = 0;
    eg.dkl = 0.0f;
    eg.lp[0] = eg.lp[1] = 0.0f;
    eg.left = 0;
    eg.idle = (int32_t)(14.0f * EN_SR);
    eg.gain = 1.0f;
    for (i = 0; i < 4; i++)
        eg.held[i] = eg.lp[i] = 0.0f;
    mlp[0] = mlp[1] = 0.0f;
    for (i = 0; i < P_NPARAMS; i++)
        apply(i, PARAMS[i].def);
    pool_set(EN_MODE_POOL[par[P_MODE]]);
    for (i = 0; i < EN_NPAD; i++)
        pad[i].note = pad[i].target;
    bass.note = bass.target;
    for (i = 0; i < 3; i++)
        hsel[i] = hsel_t[i];
    arm_x = arm_v = arm_c = 0.0f;
    tunefac = 1.0f;
    pre_now = pre_t;
    pl_dk_e = pl_dk;
    neb_s = neb;
    for (i = 0; i < EN_NLOOP; i++) {
        loop_pos[i] = 0;
        loop_regrow(i);
    }
    drums_pattern();
    drift_reset();
    pl_decay = pl_decay_t;
}

/* ------------------------------------------------------------ transport --- */
static void clock_pulse(void)
{
    if (pulse == 0)
        tick();
    if (!en_ext)
        midi(0xF8, 0, 0);
    if (++pulse >= 6)
        pulse = 0;
}

static void play_start(int from_top)
{
    int i;
    if (from_top) {
        pulse = 0;
        sixteenth = 0;
        for (i = 0; i < EN_NDRUM; i++)
            drum_pos[i] = 0;
        for (i = 0; i < EN_NLOOP; i++)
            loop_pos[i] = 0;
    }
    pulse_left = 0.0f;
    en_playing = 1;
    pad_gate = 1.0f;
    for (i = 0; i < EN_NPAD; i++)               /* from silence: the breaths start over, overlapping */
        if (pad[i].amp < 1e-4f) {
            pad[i].t = START_T[i];
            pad[i].midi_note = 0;
            pad_breathe(&pad[i], i);
        }
    if (bass.pc >= 0 && !bass.rest)
        bass_start((float)bass_pitch(bass.pc), 0);
    if (!en_ext)
        midi(from_top ? 0xFA : 0xFB, 0, 0);
}

static void play_stop(void)
{
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        drum[d].wait = 0;                        /* a swung hit still waiting stays unplayed */
    en_playing = 0;
    pad_gate = 0.0f;
    bass.gate = 0;
    bass.pend_pc = -1;
    if (!en_ext)
        midi(0xFC, 0, 0);
    notes_off();
}

static void drain(void)
{
    while (q_r != q_w) {
        uint32_t c = q[q_r % QN];
        int a = (int)(c >> 16 & 0xFFu), b = (int)(int16_t)(c & 0xFFFFu);
        BARRIER();
        q_r++;
        switch (c >> 24) {
        case C_SET:
            if (a < P_NPARAMS)
                apply(a, b);
            break;
        case C_POOL: pool_set((uint32_t)b & 0xFFFu); break;
        case C_PLAY:
            if (a && !en_playing)
                play_start(1);
            else if (!a && en_playing)
                play_stop();
            break;
        case C_NEXT:
            if (en_playing)
                change_pending = 1;
            else
                chord_change();
            break;
        case C_FREEZE: en_frozen = (uint8_t)(a != 0); break;
        case C_SEED:
            rng ^= (uint32_t)(b & 0xFFFF) * 2654435761u;
            if (!rng)
                rng = 1u;
            break;
        case C_CLOCK:
            en_ext = 1;
            ext_age = 0;
            if (a == EN_CLK_TICK) {
                if (en_playing)
                    clock_pulse();
            } else if (a == EN_CLK_START) {
                play_start(1);
            } else if (a == EN_CLK_CONTINUE) {
                if (!en_playing)
                    play_start(0);
            } else if (en_playing) {
                play_stop();
            }
            break;
        case C_PANIC: quiet(); break;
        case C_REGROW: regrow(); break;
        }
    }
}

/* --------------------------------------------------------------- render --- */
#define BLK 256
static float mixl[BLK], mixr[BLK], rsend[BLK], esend[BLK];

/* the pad's bus: a 12 dB low-pass, darker than it sounds on paper (Brian Eno darkened everything: the
 * Synthi's filter below half, then tape). No chorus: a modulated delay against pure tones beats (on
 * the FM-1's speaker above all), and that read as pulsing. The width comes from the voices' places,
 * the echo's two heads and the plate. */
static float padl[BLK], padr[BLK];
static float plp[4];

static void pad_bus(uint32_t n)
{
    const float fc = fm_clampf(380.0f * fm_exp2f(bright * 0.024f + 0.5f * arcm), 200.0f, 3200.0f);   /* ~500 Hz at Bright 20 */
    const float c = 1.0f - fm_expf(-FM_TWO_PI * fc * (1.0f / EN_SR));
    uint32_t j;
    for (j = 0; j < n; j++) {
        float l, r;
        plp[0] += c * (padl[j] - plp[0]);
        plp[1] += c * (plp[0] - plp[1]);
        plp[2] += c * (padr[j] - plp[2]);
        plp[3] += c * (plp[2] - plp[3]);
        l = plp[1];
        r = plp[3];
        mixl[j] += l * 0.9f;
        mixr[j] += r * 0.9f;
        rsend[j] += (l + r) * 0.65f;
        esend[j] += (l + r) * 0.2f;
    }
    for (j = 0; j < 4; j++)
        plp[j] = fm_flush(plp[j]);
}

static void render_pad(uint32_t n)
{
    int i;
    float lvl = 0.0f;
    uint32_t j0;
    for (j0 = 0; j0 < n; j0++)
        padl[j0] = padr[j0] = 0.0f;
    const float g = pad_vol * 0.5f;
    float lowest = 127.0f;
    for (i = 0; i < EN_NPAD; i++)
        lowest = fm_minf(lowest, pad[i].note);
    pad_gain += (pad_gate - pad_gain) * fm_minf((float)n / ((pad_gate > 0.0f ? 2.0f : 5.0f) * EN_SR), 1.0f);
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        float p0 = v->ph[0], p1 = v->ph[1], amp = v->amp, s0 = v->ic[0], s1 = v->ic[1], s2 = v->ic[2], s3 = v->ic[3],
              gl, gr, pn, tgt = 0.0f, idx = 0.0f, sg = v->sg, sgt = v->note < lowest + 0.5f ? 1.0f : 0.0f;
        uint32_t j;
        if (amp < 1e-5f && pad_gain < 1e-4f) {
            v->amp = 0.0f;
            continue;
        }
        pn = fm_clampf(v->pan + 0.35f * motion * mod[(i + 3) % NMOD_PAD].v, -1.0f, 1.0f);
        gl = fm_cosf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        gr = fm_sinf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        for (j = 0; j < n; j++) {
            float x, v1, v2, v3, b1, l1, b2;
            sg += (sgt - sg) * 0.0004f;
            if (!(j & 31u)) {
                float br;
                pad_coefs(v, i);
                br = breath(v->t);
                tgt = br * v->peak * pad_gain * v->hf;
                /* the Rhodes blooms: more overtones as the breath swells (index in turns) */
                idx = (0.025f + 0.07f * bright * 0.01f + 0.065f * br) * (1.0f + 0.3f * arcm);
            }
            if (!v->voices) {                    /* FM, the modulator at the carrier's pitch: a Rhodes */
                float m = sine(p0) * idx;
                x = (sine(p0 + m + 1.0f) + 0.07f * sine(2.0f * p0)) * 1.2f + 0.45f * sg * sine(p1);   /* one carrier: no beating; the lowest voice has a sub-octave under it */
                p0 += v->inc[0];
                if (p0 >= 1.0f)
                    p0 -= 1.0f;
                p1 += v->inc[0] * 0.5f;
                if (p1 >= 1.0f)
                    p1 -= 1.0f;
                amp += (tgt - amp) * 0.01f;
                x *= amp;
                padl[j] += x * gl;
                padr[j] += x * gr;
                continue;
            }
            /* as Discreet Music's Synthi: a mellow triangle (a sine's neighbour), a little saw in it */
            x = (p0 < 0.5f ? 4.0f * p0 - 1.0f : 3.0f - 4.0f * p0) * 1.4f + 0.25f * blep_saw(p0, v->inc[0]) + 0.7f * sine(p0);
            p0 += v->inc[0];
            if (p0 >= 1.0f)
                p0 -= 1.0f;
            p1 += v->inc[0] * 0.5f;
            if (p1 >= 1.0f)
                p1 -= 1.0f;
            v3 = x - s1;                         /* the first formant: TPT SVF (Zavalishin), bp and lp */
            v1 = v->c1[0] * s0 + v->c1[1] * v3;
            v2 = s1 + v->c1[1] * s0 + v->c1[2] * v3;
            s0 = 2.0f * v1 - s0;
            s1 = 2.0f * v2 - s1;
            b1 = v1 * v->c1[3];
            l1 = v2;
            v3 = x - s3;                         /* the second */
            v1 = v->c2[0] * s2 + v->c2[1] * v3;
            v2 = s3 + v->c2[1] * s2 + v->c2[2] * v3;
            s2 = 2.0f * v1 - s2;
            s3 = 2.0f * v2 - s3;
            b2 = v1 * v->c2[3];
            amp += (tgt - amp) * 0.01f;
            x = (b1 + 0.5f * b2 + 0.45f * l1 + 0.4f * sg * sine(p1)) * amp;      /* and a sub-octave under the vowel */
            padl[j] += x * gl;                   /* to the pad's bus: smoothed and chorused below */
            padr[j] += x * gr;
        }
        v->ic[0] = fm_flush(s0);
        v->ic[1] = fm_flush(s1);
        v->ic[2] = fm_flush(s2);
        v->ic[3] = fm_flush(s3);
        v->amp = amp;
        v->sg = sg;
        v->ph[0] = p0;
        v->ph[1] = p1;
        en_pad_note[i] = (uint8_t)v->note;
        en_pad_amp[i] = amp;
        lvl = fm_maxf(lvl, amp);
    }
    en_pad_level = lvl;
    pad_bus(n);
}

/* a cheap soft clip: linear at 0, flat at +-1 (from +-1.5) */
static inline float softclip(float x)
{
    x = fm_clampf(x, -1.5f, 1.5f);
    return x - x * x * x * (1.0f / 6.75f);
}

static void render_bass(uint32_t n)
{
    const float g = bass_vol * 0.62f, ka = 1.0f / (bass_tau * EN_SR), kfa = 1.0f - fm_expf(-16.0f / (bass_tau * EN_SR)),
                kr = en_playing ? 1.0f / (0.5f * EN_SR) : 1.0f / (2.5f * EN_SR), kd = 1.0f / (0.012f * EN_SR);
    const float swp = 3.2f * bsweep, fbase = 55.0f * fm_exp2f(5.2f * bcut), res = bres * (0.4f + 0.6f * bres) * 3.85f,
                din = 1.0f + 6.0f * bdrive * bdrive, mk = 1.0f + 0.45f * res;
    uint32_t j = 0;
    if (bass.pend_pc >= 0) {                     /* a note held back until the pad's old notes are gone */
        bass.pend_left -= (int32_t)n;
        if (bass.pend_left <= 0) {
            int pc = bass.pend_pc;
            bass.pend_pc = -1;
            if (en_playing && !bass.rest)
                bass_start((float)bass_pitch(pc), bass.pend_legato);
        }
    }
    if (bass.nx_left > 0) {                      /* the note that follows the fade-out */
        bass.nx_left -= (int32_t)n;
        if (bass.nx_left <= 0) {
            bass.nx_left = 0;
            bass.duck = 0;
            if (en_playing && !bass.rest) {
                bass.note = bass.target = bass.nx_note;
                bass.glide_left = 0;
                bass.gate = 1;
                bass.frise = (uint8_t)(bass_tau > 0.012f && bass.amp < 0.3f);
                bass.fenv = bass.frise ? 0.0f : 1.0f;
            }
        }
    }
    if (bass.amp < 1e-5f && !bass.gate && !bass.duck) {
        bass.amp = 0.0f;
        en_bass_level = 0.0f;
        bass.y[0] = bass.y[1] = bass.y[2] = bass.y[3] = bass.rhp = 0.0f;
        return;
    }
    bass.fdec = fm_expf(-16.0f / ((0.25f + 3.0f * bsweep) * EN_SR));
    while (j < n) {
        const uint32_t m = n - j > 16u ? 16u : n - j;
        uint32_t k;
        float inc1, inc2, incs, fc, gf, lfo, cents;
        if (bass.glide_left > 0) {               /* the glide: a fixed number of ticks, ending on the note */
            bass.note += bass.step;
            if (--bass.glide_left == 0)
                bass.note = bass.target;
        }
        if (bass.frise) {                        /* a slow attack: the filter swells in with the note, then falls */
            bass.fenv += (1.05f - bass.fenv) * kfa;
            if (bass.fenv >= 1.0f) {
                bass.fenv = 1.0f;
                bass.frise = 0;
            }
        } else {
            bass.fenv *= bass.fdec;
        }
        cents = 4.5f + 2.5f * motion * mod[9].v;       /* the second oscillator, a few cents above, drifting a little */
        inc1 = mtof(bass.note + 0.003f * arm_c * mod[9].v) * (1.0f / EN_SR);
        inc2 = inc1 * fm_exp2f(cents * (1.0f / 1200.0f));
        incs = inc1 * 0.5f;
        lfo = 0.8f * motion * mod[10].v + 0.4f * arcm;  /* the cutoff drifts, wider with Motion, and opens as the garden fills */
        fc = fbase * fm_exp2f(swp * bass.fenv + lfo + 0.35f * (bass.note - 36.0f) * (1.0f / 12.0f));
        gf = 1.0f - fm_expf(-FM_TWO_PI * fm_clampf(fc, 40.0f, 6000.0f) * (1.0f / EN_SR));
        gf = fm_minf(gf, 0.45f);
        for (k = 0; k < m; k++) {
            float p2, saw, sq, x, y0, y1, y2, y3, u;
            p2 = bass.ph2 + 0.5f;
            if (p2 >= 1.0f)
                p2 -= 1.0f;
            saw = blep_saw(bass.ph1, inc1);
            sq = (blep_saw(bass.ph2, inc2) - blep_saw(p2, inc2)) * 0.5f;
            x = (0.5f * saw + 0.42f * sq + 0.4f * sine(bass.phs)) * 0.9f * din;
            bass.ph1 += inc1;
            if (bass.ph1 >= 1.0f)
                bass.ph1 -= 1.0f;
            bass.ph2 += inc2;
            if (bass.ph2 >= 1.0f)
                bass.ph2 -= 1.0f;
            bass.phs += incs;
            if (bass.phs >= 1.0f)
                bass.phs -= 1.0f;
            u = fm_tanhf(x - res * bass.y[3]);   /* the ladder: four poles, the last fed back */
            y0 = bass.y[0] + gf * (u - bass.y[0]);
            y1 = bass.y[1] + gf * (y0 - bass.y[1]);
            y2 = bass.y[2] + gf * (y1 - bass.y[2]);
            y3 = bass.y[3] + gf * (y2 - bass.y[3]);
            bass.y[0] = y0;
            bass.y[1] = y1;
            bass.y[2] = y2;
            bass.y[3] = y3;
            bass.amp += ((bass.gate ? 1.0f : 0.0f) - bass.amp) * (bass.gate ? ka : (bass.duck ? kd : kr));
            x = softclip(y3 * mk * 0.9f) * bass.amp * g;
            mixl[j + k] += x;
            mixr[j + k] += x;
            bass.rhp += 0.0097f * (x - bass.rhp);   /* into the plate, without the lowest octave (~70 Hz up): the rest of it rings */
            rsend[j + k] += (x - bass.rhp) * 0.8f;
            esend[j + k] += (x - 0.6f * bass.rhp) * 0.9f;  /* and into the echo, most of the sub taken off */
        }
        j += m;
    }
    for (j = 0; j < 4; j++)
        bass.y[j] = fm_flush(bass.y[j]);
    bass.rhp = fm_flush(bass.rhp);
    en_bass_level = bass.amp;
}

static void render_bells(uint32_t n)
{
    int i;
    const float g = bell_vol * 0.78f, arate = 0.00025f + 0.0030f * fm_minf(btone * 2.0f, 1.0f);
    for (i = 0; i < NBELL; i++) {
        bell_t *v = &bell[i];
        float cph = v->cph, mph = v->mph, amp = v->amp, idx = v->idx, att = v->att, l1 = v->lp1, l2 = v->lp2, la,
              bf = tunefac * v->tinv, cinc = v->cinc * bf, minc = v->minc * bf;   /* a ringing bell follows the arm */
        uint32_t j = 0;
        if (!v->on)
            continue;
        la = 1.0f - fm_expf(-1.425e-4f * v->fc0 * (0.35f + 0.65f * fm_minf(amp * 1.4f, 1.0f)));
        if (v->wait > 0) {
            if ((uint32_t)v->wait >= n) {
                v->wait -= (int32_t)n;
                continue;
            }
            j = (uint32_t)v->wait;
            v->wait = 0;
        }
        for (; j < n; j++) {
            float m = sine(mph) * idx, x;
            float p = cph + m + 4.0f;            /* + 4 turns: positive for the table */
            x = sine(p) * amp * att * g;
            l1 += la * (x - l1);
            l2 += la * (l1 - l2);
            x = l2;
            mixl[j] += x * v->gl;
            mixr[j] += x * v->gr;
            rsend[j] += x * 0.7f;
            esend[j] += x * 0.85f;
            cph += cinc;
            mph += minc;
            if (cph >= 1.0f)
                cph -= 1.0f;
            if (mph >= 1.0f)
                mph -= 1.0f;
            amp *= v->adec;
            idx *= v->idec;
            att += (1.0f - att) * arate;         /* the strike: ~4 ms, or soft as a slowed piano (~50 ms) */
        }
        v->cph = cph;
        v->mph = mph;
        v->amp = amp;
        v->idx = idx;
        v->att = att;
        v->lp1 = fm_flush(l1);
        v->lp2 = fm_flush(l2);
        if (amp < 0.0008f) {
            v->on = 0;
            midi(0x81, v->note, 0);
        }
    }
}

static void render_sonar(uint32_t n, float g)
{
    int m;
    uint32_t j;
    for (m = 0; m < NSON; m++) {
        son_t *v = &son[m];
        int i, any = 0;
        if (!v->on)
            continue;
        for (j = 0; j < n; j++) {
            float x = 0.0f, y;
            for (i = 0; i < v->np; i++) {
                x += sine(v->ph[i]) * v->a[i];
                v->ph[i] += v->inc[i];
                if (v->ph[i] >= 1.0f)
                    v->ph[i] -= 1.0f;
                v->a[i] *= v->dk[i];
            }
            x *= g;
            v->lp[0] += 0.35f * (x * v->pl - v->lp[0]);        /* the top rolled off, per side */
            v->lp[1] += 0.35f * (x * v->pr - v->lp[1]);
            mixl[j] += v->lp[0] * 0.55f;
            mixr[j] += v->lp[1] * 0.55f;
            y = x * 0.5f;
            rsend[j] += y * 1.2f;
            esend[j] += y * 2.6f;
        }
        for (i = 0; i < v->np; i++)
            any |= v->a[i] > 0.0004f;
        v->lp[0] = fm_flush(v->lp[0]);
        v->lp[1] = fm_flush(v->lp[1]);
        v->on = (uint8_t)any;
    }
}

static void render_signal(uint32_t n, float g)   /* the transmissions and shimmers */
{
    int m;
    uint32_t j;
    for (m = 0; m < NSG; m++) {
        sig_t *v = &sg[m];
        float c, f, mf, idx, u;
        if (!v->on)
            continue;
        u = fm_minf(v->t / v->len, 1.0f);
        c = v->slide * v->t + v->d1 * sine(v->d1p) + v->d2 * sine(v->d2p);   /* the pitch, in cents from its note: wandering */
        f = v->inc * fm_exp2f(c * (1.0f / 1200.0f));
        mf = f * v->ratio;
        idx = v->idxp * (0.15f + 0.85f * sine(0.5f * u)) * (1.0f / 6.2832f);  /* the index, in turns: it blooms and falls */
        for (j = 0; j < n; j++) {
            float x, am, e, y;
            if (v->att < 1.0f) {
                v->att += v->atk_k;
                if (v->att > 1.0f)
                    v->att = 1.0f;
            }
            e = 0.5f - 0.5f * sine(0.25f + 0.5f * v->att);                  /* a raised cosine: no edge */
            am = 1.0f - v->amd * (0.5f + 0.5f * sine(v->amp_ph));
            x = sine(v->cph + 8.0f + idx * sine(v->mph)) * v->amp * e * am * v->vel * g;
            v->cph += f;
            v->mph += mf;
            if (v->cph >= 1.0f)
                v->cph -= 1.0f;
            if (v->mph >= 1.0f)
                v->mph -= 1.0f;
            v->amp_ph += v->amr;
            if (v->amp_ph >= 1.0f)
                v->amp_ph -= 1.0f;
            v->amp *= v->dk;
            v->lp[0] += v->lpc * (x * v->pl - v->lp[0]);                    /* dark: two poles a side */
            v->lp[1] += v->lpc * (v->lp[0] - v->lp[1]);
            v->lp[2] += v->lpc * (x * v->pr - v->lp[2]);
            v->lp[3] += v->lpc * (v->lp[2] - v->lp[3]);
            mixl[j] += v->lp[1] * 0.4f;                                    /* a little dry: it lives in the echo and the plate */
            mixr[j] += v->lp[3] * 0.4f;
            y = (v->lp[1] + v->lp[3]) * 0.5f;
            rsend[j] += y * 1.0f;
            esend[j] += y * 2.0f;
        }
        v->t += (float)n;
        v->d1p += v->d1r * (float)n;
        v->d2p += v->d2r * (float)n;
        if (v->d1p >= 1.0f)
            v->d1p -= 1.0f;
        if (v->d2p >= 1.0f)
            v->d2p -= 1.0f;
        for (j = 0; j < 4; j++)
            v->lp[j] = fm_flush(v->lp[j]);
        if (v->amp < 0.0006f || v->t > v->len * 2.0f)
            v->on = 0;
    }
}

static void render_hollow(uint32_t n, float g)   /* the hollow resonances and the sub pulses */
{
    int m;
    uint32_t j;
    for (m = 0; m < NHL; m++) {
        hol_t *v = &hl[m];
        int i, any;
        if (!v->on)
            continue;
        for (j = 0; j < n; j++) {
            float x = 0.0f, e, b, y;
            if (v->att < 1.0f) {
                v->att += v->atk_k;
                if (v->att > 1.0f)
                    v->att = 1.0f;
            }
            e = 0.5f - 0.5f * sine(0.25f + 0.5f * v->att);
            for (i = 0; i < v->np; i++) {
                x += sine(v->ph[i]) * v->a[i];
                v->ph[i] += v->inc[i] * v->bend;
                if (v->ph[i] >= 1.0f)
                    v->ph[i] -= 1.0f;
                v->a[i] *= v->dk[i];
            }
            v->bend += (v->btgt - v->bend) * v->bk;
            if (v->br > 0.0001f) {              /* a breath of noise, low and rounded, in with the attack */
                noise = noise * 1664525u + 1013904223u;
                v->nb1 += 0.03f * ((float)(int32_t)noise * (1.0f / 2147483648.0f) - v->nb1);
                v->nb2 += 0.03f * (v->nb1 - v->nb2);
                b = v->nb2 * 6.0f * v->br * e;
                v->br *= v->brk;
                x += b;
            }
            x *= e * v->vel * g * 0.6f;
            v->lp[0] += 0.25f * (x - v->lp[0]);
            mixl[j] += v->lp[0] * v->pl * 0.7f;
            mixr[j] += v->lp[0] * v->pr * 0.7f;
            y = v->lp[0];
            rsend[j] += y * 1.0f;
            esend[j] += y * 1.6f;
        }
        v->nb1 = fm_flush(v->nb1);
        v->nb2 = fm_flush(v->nb2);
        v->lp[0] = fm_flush(v->lp[0]);
        any = 0;
        for (i = 0; i < v->np; i++)
            any |= v->a[i] > 0.0004f;
        v->on = (uint8_t)any;
    }
}

static void render_drums(uint32_t n)
{
    uint32_t j;
    const float g = pulse_vol * 1.1f;
    drum_t *v;
    v = &drum[0];                                /* thump: a sine falling to its note, warmed by a little saturation */
    if (v->on) {
        float ph = v->ph, inc = v->inc, amp = v->amp, att = v->att;
        for (j = 0; j < n; j++) {
            float x = fm_tanhf(sine(ph) * 1.8f) * 0.8f * amp * att * g;
            mixl[j] += x;
            mixr[j] += x;
            rsend[j] += x * 0.12f;
            ph += inc;
            if (ph >= 1.0f)
                ph -= 1.0f;
            inc += (v->inc_end - inc) * 0.0009f;
            amp *= v->adec;
            att += (1.0f - att) * 0.012f;
        }
        v->ph = ph;
        v->inc = inc;
        v->amp = amp;
        v->att = att;
        v->on = amp > 0.0005f;
    }
    render_sonar(n, g * 0.8f);
    render_hollow(n, g);
    render_signal(n, g);
}

/* the texture: the cosmic wind, a bullroarer and a gong (see texture above) */
static void render_texture(uint32_t n)
{
    const float g = pulse_vol * 1.6f, gust = 1.0f + 0.35f * motion * mod[2].v,
                wg = 1.6f * g * gust * tex_wws * (0.3f + 0.7f * fm_sqrtf(fm_minf(tex, 0.6f)));       /* the wind: louder as the knob goes up */
    int i, wa = 0;
    uint32_t j;
    float wf[NWIND], we0[NWIND], wde[NWIND];
    tex_gain += ((en_playing ? 1.0f : 0.0f) - tex_gain) * fm_minf((float)n * (1.0f / ((en_playing ? 3.0f : 4.0f) * EN_SR)), 1.0f);
    for (i = 0; i < NWIND; i++)
        we0[i] = wind[i].env;                     /* the envelope as the chunk starts, and its step across it */
    wind_step(n);
    for (i = 0; i < NWIND; i++) {
        wind_t *w = &wind[i];
        wde[i] = (w->env - we0[i]) * (1.0f / (float)n);
        if (w->stage != 0 || w->env > 0.0f || we0[i] > 0.0f) {
            float fc = fm_clampf(w->fc * fm_exp2f(w->depth * sine(w->lph + 1.0f) + 0.5f * w->env), 120.0f, 2200.0f);
            wf[i] = fm_minf(FM_TWO_PI * fc * (1.0f / EN_SR), 0.6f);      /* the low-pass's coefficient: a swept, slow thing */
            wa = 1;
        } else {
            wf[i] = 0.0f;
        }
    }
    if (br.on) {                                 /* the bullroarer's swing, once a chunk: speed, pitch, loudness, tone */
        float prog;
        br.t += (float)n * (1.0f / EN_SR);
        prog = br.t / br.dur;
        if (prog >= 1.0f) {
            br.on = 0;
        } else {
            br.v = sine(prog * 0.5f);            /* 0 .. 1 .. 0: slow, fast, slow */
            br.fr = 0.7f + 6.3f * br.v;          /* turns a second */
            br.f = br.f0 * (1.0f + 0.3f * br.v);
            br.env = br.v * (0.35f + 0.65f * br.v);
            br.a = 0.025f + 0.11f * br.v;        /* ~150 .. 900 Hz */
        }
    }
    if (!wa && !br.on && !gong.on && tex_gain < 1e-3f)
        return;
    for (j = 0; j < n; j++) {
        float xl = 0.0f, xr = 0.0f, gsl = 0.0f, gsr = 0.0f, wl = 0.0f, wr = 0.0f, nz = (float)(int32_t)tnext() * (1.0f / 2147483648.0f),
              nz2 = (float)(int32_t)tnext() * (1.0f / 2147483648.0f);
        for (i = 0; i < NWIND; i++) {            /* the wind: noise, left and right apart, through a slow dark low-pass */
            wind_t *w = &wind[i];
            float a, h, q = 1.25f;                /* q = 1/Q: a Q of 0.8, no resonance to speak of */
            if (wf[i] == 0.0f)
                continue;
            we0[i] += wde[i];
            a = we0[i] * w->level;
            h = nz - w->lo[0] - q * w->bd[0];
            w->bd[0] += wf[i] * h;
            w->lo[0] += wf[i] * w->bd[0];
            w->rum[0] += 0.012f * (w->lo[0] - w->rum[0]);     /* no rumble below ~80 Hz: the plate would pile it up */
            wl += (w->lo[0] - w->rum[0]) * a;
            h = nz2 - w->lo[1] - q * w->bd[1];
            w->bd[1] += wf[i] * h;
            w->lo[1] += wf[i] * w->bd[1];
            w->rum[1] += 0.012f * (w->lo[1] - w->rum[1]);
            wr += (w->lo[1] - w->rum[1]) * a;
        }
        if (br.on) {
            float src, am, pan, y;
            br.rph += br.fr * (1.0f / EN_SR);
            if (br.rph >= 1.0f)
                br.rph -= 1.0f;
            br.p1 += br.f * (1.0f / EN_SR);
            if (br.p1 >= 1.0f)
                br.p1 -= 1.0f;
            br.p2 += br.f * (1.006f / EN_SR);
            if (br.p2 >= 1.0f)
                br.p2 -= 1.0f;
            src = (br.p1 + br.p2) - 1.0f + 0.25f * nz;
            br.lp1 += br.a * (src - br.lp1);
            br.lp2 += br.a * (br.lp1 - br.lp2);
            am = 0.5f + 0.5f * sine(br.rph);
            pan = 0.85f * sine(br.rph + 0.25f);  /* round the room */
            y = br.lp2 * (0.3f + 0.7f * am) * br.env * 1.5f * g * tex_bws;
            xl += y * sine(0.125f * (pan + 1.0f) + 0.25f) * 1.4f;
            xr += y * sine(0.125f * (pan + 1.0f)) * 1.4f;
        }
        if (gong.on) {
            float gl = 0.0f, gr = 0.0f, e, wa1, wa2, rm;
            wa1 = 0.72f + 0.28f * sine(gong.w1);   /* two slow waves, swelling in turn */
            wa2 = 0.72f + 0.28f * sine(gong.w2);
            gong.w1 += 0.09f * (1.0f / EN_SR);
            gong.w2 += 0.143f * (1.0f / EN_SR);
            if (gong.w1 >= 1.0f)
                gong.w1 -= 1.0f;
            if (gong.w2 >= 1.0f)
                gong.w2 -= 1.0f;
            for (i = 0; i < GONGP; i++) {
                float v;
                e = gong.rise[i] * gong.rise[i] * gong.dec[i] * GONG_A[i] * (i & 1 ? wa1 : wa2);   /* squared: it starts without an edge */
                v = sine(gong.ph[i]);
                gong.ph[i] += gong.inc[i] * gong.bend;
                if (gong.ph[i] >= 1.0f)
                    gong.ph[i] -= 1.0f;
                if (i < GONG_TWINS) {
                    v += 0.8f * sine(gong.ph2[i]);
                    gong.ph2[i] += gong.inc2[i] * gong.bend;
                    if (gong.ph2[i] >= 1.0f)
                        gong.ph2[i] -= 1.0f;
                }
                v *= e;
                gong.rise[i] += (1.0f - gong.rise[i]) * gong.rk[i];
                gong.dec[i] *= gong.dk[i];
                if (i & 1)
                    gr += v * 0.8f, gl += v * 0.35f;
                else
                    gl += v * 0.8f, gr += v * 0.35f;
            }
            gong.bend *= gong.bk;
            gong.rumv += (1.0f - gong.rumv) * (1.0f / (3.0f * EN_SR));      /* the rumble swells over seconds, and dies over twenty */
            gong.rumd *= fm_expf(-6.9f / (22.0f * EN_SR));
            gong.rum1 += 0.004f * (nz - gong.rum1);
            gong.rum2 += 0.004f * (gong.rum1 - gong.rum2);
            rm = gong.rum2 * 5.0f * gong.rumv * gong.rumd;
            gl = (gl * 0.7f + rm) * tex_gws;
            gr = (gr * 0.7f + rm) * tex_gws;
            xl += gl * g * 1.1f;
            xr += gr * g * 1.1f;
            gsl += gl * g * 1.1f;
            gsr += gr * g * 1.1f;
            if (--gong.left <= 0)
                gong.on = 0;
        }
        wl *= wg * tex_gain;
        wr *= wg * tex_gain;
        xl *= tex_gain;
        xr *= tex_gain;
        mixl[j] += xl + wl;
        mixr[j] += xr + wr;
        rsend[j] += (xl + xr) * 0.35f + (gsl + gsr) * 0.6f * tex_gain + (wl + wr) * TEX_WIND_RSEND;
        esend[j] += (xl + xr) * 0.45f + (gsl + gsr) * 0.3f * tex_gain + (wl + wr) * 0.6f;
    }
    for (i = 0; i < NWIND; i++) {
        wind_t *w = &wind[i];
        for (j = 0; j < 2; j++) {
            w->lo[j] = fm_flush(w->lo[j]);
            w->bd[j] = fm_flush(w->bd[j]);
            w->rum[j] = fm_flush(w->rum[j]);
        }
    }
    br.lp1 = fm_flush(br.lp1);
    br.lp2 = fm_flush(br.lp2);
    gong.mal = fm_flush(gong.mal);
}

/* a dissolve in the tape: now and then the echoes' return darkens, falls away, or swells, slowly, for a second or three */
static void tear(float *el, float *er)
{
    float *p[2], a, tg;
    int i;
    p[0] = el, p[1] = er;
    if (eg.left > 0)
        eg.left--;
    tg = eg.left > 0 ? (eg.kind == 2 ? 0.0f : (eg.kind == 3 ? 1.5f : 1.0f)) : 1.0f;
    eg.gain += (tg - eg.gain) * (eg.left > 0 ? 0.0004f : 0.0003f);
    eg.dkl += ((eg.left > 0 && eg.kind == 1 ? 1.0f : 0.0f) - eg.dkl) * 0.0004f;
    a = 1.0f - 0.95f * eg.dkl;                  /* the cutoff slides from open to ~350 Hz */
    for (i = 0; i < 2; i++) {
        eg.lp[i] += a * (*p[i] - eg.lp[i]);
        *p[i] = eg.lp[i] * eg.gain;
    }
}

static void render_chunk(int32_t *out, uint32_t n, float gain)
{
    uint32_t j;
    const float ing = (1.0f + 0.4f * neb_s) * rev_comp,                 /* the nebula pushes more in, and the tank takes it gently */
                rg = rev_send * rev_in_gain * (1.0f - 0.25f * arcm) * ing, spg = rev_send * 1.6f,
                wetg = 1.3f * (1.0f + 0.7f * neb_s) * (1.0f + 0.18f * neb_s * mod[11].v),   /* the tide lifts it and lets it down */
                dry = 1.0f - 0.25f * neb_s, wide = 1.0f + 0.6f * neb_s;
    for (j = 0; j < n; j++)
        mixl[j] = mixr[j] = rsend[j] = esend[j] = 0.0f;
    render_pad(n);
    render_bass(n);
    render_bells(n);
    render_drums(n);
    render_texture(n);
    for (j = 0; j < n; j++) {
        float wl, wr, l, r, el, er, sl, sr, ein = esend[j] * 0.35f;
        echoes(ein, &el, &er);                   /* the tape's three heads (Echo is the volume of what they play) */
        if (eg.left > 0 || eg.gain < 0.999f || eg.gain > 1.001f || eg.dkl > 0.001f)
            tear(&el, &er);
        el = softclip(el * echo_gain) * 1.25f;
        er = softclip(er * echo_gain) * 1.25f;
        spring(ein, &sl, &sr);                   /* and the spring, in the modes that have it, at the plate's level */
        sl *= spg;
        sr *= spg;
        reverb((rsend[j] * rg + (el + er + sl + sr) * 0.35f * rev_send * ing) * 0.8f, &wl, &wr);
        if (wide > 1.0001f) {                    /* the nebula spreads wider than the room */
            float m = 0.5f * (wl + wr), d = 0.5f * (wl - wr) * wide;
            wl = m + d;
            wr = m - d;
        }
        l = (mixl[j] * dry + el + sl + wetg * wl) * 0.36f * gain;
        r = (mixr[j] * dry + er + sr + wetg * wr) * 0.36f * gain;
        mlp[0] += 0.5f * (l - mlp[0]);
        mlp[1] += 0.5f * (r - mlp[1]);
        out[2 * j] = (int32_t)(fm_tanhf(mlp[0]) * 8300000.0f);
        out[2 * j + 1] = (int32_t)(fm_tanhf(mlp[1]) * 8300000.0f);
    }
    mlp[0] = fm_flush(mlp[0]);
    mlp[1] = fm_flush(mlp[1]);
}

/* the arc: a slow tide, minutes long, between sparse (-1) and full (+1); Motion sets how far it goes */
static float arc, arc_tgt;
static uint32_t arc_left;

float en_tune_bend(void) { return arm_c; }          /* the whammy bar's bend now, in cents (for the tests) */

static void arm_step(uint32_t n)                 /* the whammy bar: a spring to Tune's place, and a drift while it is away */
{
    const float dt = (float)n * (1.0f / EN_SR), w = 6.9f, zeta = 0.42f;    /* about 1.1 Hz, lightly damped: one overshoot */
    float depth, c;
    arm_v += (w * w * (arm_tgt - arm_x) - 2.0f * zeta * w * arm_v) * dt;
    arm_x += arm_v * dt;
    if (arm_tgt == 0.0f && arm_x < 0.02f && arm_x > -0.02f && arm_v < 0.05f && arm_v > -0.05f) {
        arm_x = arm_v = 0.0f;                    /* home: exactly in tune */
    }
    arm_ph[0] += 0.23f * dt;
    arm_ph[1] += 0.61f * dt;
    if (arm_ph[0] >= 1.0f)
        arm_ph[0] -= 1.0f;
    if (arm_ph[1] >= 1.0f)
        arm_ph[1] -= 1.0f;
    depth = fm_minf(fm_fabsf(arm_x) * (1.0f / 40.0f), 1.0f) * 12.0f;   /* the drift, up to +-12 cents, with the bend */
    c = arm_x + depth * (0.6f * sine(arm_ph[0]) + 0.4f * sine(arm_ph[1]));
    arm_c = c;
    tunefac = c == 0.0f ? 1.0f : fm_exp2f(c * (1.0f / 1200.0f));
}

static void control(uint32_t n)                 /* once a chunk: the slow things */
{
    int i;
    arm_step(n);
    tex_wws += (tex_ww - tex_wws) * 0.05f;       /* the knob's crossfade, smoothed */
    tex_bws += (tex_bw - tex_bws) * 0.05f;
    tex_gws += (tex_gw - tex_gws) * 0.05f;
    br_timer(n);
    gong_timer(n);
    mods_step(n);
    heads_step(n);
    if (en_playing && !en_frozen && glit > 0.0f && eg.left <= 0) {      /* the tape tears now and then */
        eg.idle -= (int32_t)n;
        if (eg.idle <= 0) {
            eg.kind = (uint8_t)(1 + irand(3));
            eg.left = (int32_t)((1.5f + 2.5f * frand()) * EN_SR);
            eg.idle = (int32_t)((6.0f + 20.0f * frand()) * EN_SR / (0.25f + glit));
        }
    }
    if (arc_left <= n) {
        float r = frand() * 2.0f - 1.0f;
        arc_tgt = r * (0.6f + 0.4f * frand()) + (r > 0.0f ? 0.25f : -0.25f);   /* away from the middle */
        arc_left = (uint32_t)((50.0f + 100.0f * frand()) * EN_SR);
    } else {
        arc_left -= n;
    }
    if (en_playing)
        arc += (fm_clampf(arc_tgt, -1.0f, 1.0f) - arc) * (float)n * (1.0f / (35.0f * EN_SR));
    arcm = arc * motion;
    en_arc = arcm;
    pl_decay += ((en_frozen ? 0.9995f : pl_decay_t) - pl_decay) * 0.002f;
    pl_dd2 = fm_clampf(pl_decay + 0.15f, 0.25f, 0.5f);
    neb_s += (neb - neb_s) * fm_minf((float)n * (1.0f / (1.5f * EN_SR)), 1.0f);
    lfo_k = 0.0001f * (1.0f + 2.5f * neb_s);                  /* the tank's modulation quickens: a slow warble in the tail */
    pl_dk_e = fm_clampf(pl_dk * (1.0f + 0.5f * neb_s * mod[11].v), 0.04f, 0.7f);   /* and its damping breathes */
    if (pl_decay > 0.95625f) {                   /* a longer ring, a lighter touch: what it takes in falls as (1 - decay) to the 3/4 */
        float c = (1.0f - pl_decay) * (1.0f / 0.04375f), sc = fm_sqrtf(c);   /* (0.04375: 1 - 0.95625) */
        rev_comp = sc * fm_sqrtf(sc);
    } else {
        rev_comp = 1.0f;
    }
    rev_in_gain += ((en_frozen ? 0.0f : 1.0f) - rev_in_gain) * 0.01f;
    if (en_playing && !en_frozen && !change_pending) {
        drift_left -= (float)n;
        if (!fifth_done && drift_left < 0.5f * drift_total && bass.bars >= 2) {   /* (not hard on the heels of another note) */
            fifth_done = 1;                      /* halfway: the bass may lean on the fifth */
            if (frand() < (float)par[P_FIFTH] * 0.01f && chord_nt >= 3)
                bass_to(chord_pcs[2], BM_LEAN);
        }
        if (drift_left <= 0.0f)
            change_pending = 1;
    }
    en_drift = drift_total > 0.0f ? 1.0f - fm_clampf(drift_left / drift_total, 0.0f, 1.0f) : 0.0f;
    for (i = 0; i < EN_NLOOP; i++)
        en_loop_glow[i] *= 0.985f;
    for (i = 0; i < EN_NDRUM; i++)
        en_drum_glow[i] *= 0.95f;
}

void en_render(int32_t *out, uint32_t n, uint32_t gain_q12)
{
    const float gain = (float)gain_q12 * (1.0f / 4096.0f) * 2.0f;
    drain();
    if (en_ext && ++ext_age > 100u)
        en_ext = 0;
    while (n) {
        uint32_t k = n > BLK ? BLK : n;
        int timed = en_playing && !en_ext;
        if (timed) {
            if (pulse_left <= 0.0f) {
                clock_pulse();
                pulse_left += step_len * (1.0f / 6.0f);
            }
            if ((float)k > pulse_left)
                k = (uint32_t)pulse_left + 1u;
        }
        if (k > n)
            k = n;
        {
            int32_t w = drums_wait();            /* a swung hit lands on its sample */
            if (w > 0 && (uint32_t)w < k)
                k = (uint32_t)w;
        }
        if (timed)
            pulse_left -= (float)k;
        control(k);
        render_chunk(out, k, gain);
        drums_wait_step((int32_t)k);
        out += 2 * k;
        n -= k;
    }
}

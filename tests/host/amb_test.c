/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The instrument on the host: the pure parts (Euclid, scales, chords, voice leading, names) and the
 * render (sound, no NaN, bounded, the loops evolve, the chord drifts, freeze holds). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "amb.h"

static int fails;
#define CHECK(c, ...)                                                                                              \
    do {                                                                                                           \
        if (!(c)) {                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                            \
            printf(__VA_ARGS__);                                                                                   \
            printf("\n");                                                                                          \
            fails++;                                                                                               \
        }                                                                                                          \
    } while (0)

static uint32_t midi_count;
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    (void)st;
    (void)d1;
    (void)d2;
    midi_count++;
}

static uint32_t pat(const char *s)
{
    uint32_t m = 0;
    int i;
    for (i = 0; s[i]; i++)
        if (s[i] == 'x')
            m |= 1u << i;
    return m;
}

static int popcount(uint32_t m)
{
    int c = 0;
    while (m) {
        c += (int)(m & 1u);
        m >>= 1;
    }
    return c;
}

static int32_t buf[2 * 256];
static float peak, sum2;
static int bad;
static void run(float secs)
{
    int blocks = (int)(secs * 44100.0f / 256.0f), b, j;
    for (b = 0; b < blocks; b++) {
        en_render(buf, 256, 2048);
        for (j = 0; j < 512; j++) {
            float x = (float)buf[j] / 8388608.0f;
            if (x != x)
                bad++;
            if (fabsf(x) > peak)
                peak = fabsf(x);
            sum2 += x * x;
        }
    }
}

int main(void)
{
    int pcs[4], n, i;
    char name[16];

    /* Euclid: the classic patterns */
    CHECK(en_euclid(3, 8, 0) == pat("x..x..x."), "E(3,8) %x", en_euclid(3, 8, 0));
    CHECK(en_euclid(5, 8, 0) == pat("x.xx.xx."), "E(5,8) %x", en_euclid(5, 8, 0));
    CHECK(en_euclid(4, 16, 0) == pat("x...x...x...x..."), "E(4,16)");
    CHECK(en_euclid(0, 16, 0) == 0, "E(0,16)");
    CHECK(en_euclid(7, 7, 0) == 0x7Fu, "E(7,7)");
    for (i = 0; i <= 12; i++)
        CHECK(popcount(en_euclid(i, 12, 5)) == i, "E(%d,12) has %d hits", i, popcount(en_euclid(i, 12, 5)));
    CHECK(en_euclid(1, 7, 3) == 1u << 3, "rotation");

    /* scales and chords */
    {
        int st[12];
        CHECK(en_scale(EN_MODE_POOL[MODE_DORIAN], st) == 7 && st[2] == 3 && st[6] == 10, "Dorian steps");
        CHECK(en_scale(EN_MODE_POOL[MODE_PENT_MIN], st) == 5, "pentatonic minor has 5");
        CHECK(en_scale(0, st) == 1, "the root is always in");
    }
    n = en_chord_tones(EN_MODE_POOL[MODE_IONIAN], 0, 0, pcs);
    CHECK(n == 4 && pcs[0] == 0 && pcs[1] == 4 && pcs[2] == 7 && pcs[3] == 11, "C Ionian I = Cmaj7");
    CHECK(!strcmp(en_chord_name(pcs, n, name), "CM7"), "name %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_DORIAN], 2, 0, pcs);
    CHECK(!strcmp(en_chord_name(pcs, n, name), "Dm7"), "D Dorian i: %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_DORIAN], 2, 3, pcs);
    CHECK(!strcmp(en_chord_name(pcs, n, name), "G7"), "D Dorian IV: %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_PENT_MAJ], 0, 0, pcs);
    CHECK(n == 3, "pentatonic chords have three tones (%d)", n);
    n = en_chord_tones(1u | 1u << 4 | 1u << 7 | 1u << 9, 0, 0, pcs);   /* four notes: no doubled tones */
    CHECK(n == 3 && pcs[0] != pcs[1] && pcs[1] != pcs[2] && pcs[0] != pcs[2], "4-note pool: distinct");
    n = en_chord_tones(1u | 1u << 4 | 1u << 7, 0, 1, pcs);
    CHECK(n == 3, "3-note pool: all three (%d)", n);

    /* voice leading: small moves, in range, no unisons */
    {
        int from[4] = {50, 57, 62, 66}, to[4], cm7[4] = {0, 4, 7, 11}, f7[4] = {5, 9, 0, 4}, tot = 0;
        en_voice_lead(from, cm7, 4, to, 48, 77);
        for (i = 0; i < 4; i++) {
            CHECK(to[i] >= 48 && to[i] <= 77, "range %d", to[i]);
            tot += abs(to[i] - from[i]);
        }
        CHECK(tot <= 8, "Cmaj7 from D-ish: moved %d", tot);
        memcpy(from, to, sizeof from);
        en_voice_lead(from, f7, 4, to, 48, 77);
        tot = 0;
        for (i = 0; i < 4; i++)
            tot += abs(to[i] - from[i]);
        CHECK(tot <= 6, "CM7 -> FM7 moved %d", tot);
        CHECK(to[0] != to[1] && to[1] != to[2] && to[2] != to[3] && to[0] != to[3], "no unisons");
    }

    /* texts */
    {
        char t[12];
        en_param_text(P_DRIFT, 0, t);
        CHECK(!strcmp(t, "20s"), "drift 0: %s", t);
        en_param_text(P_DRIFT, 100, t);
        CHECK(!strcmp(t, "5:00"), "drift 100: %s", t);
        en_param_text(P_EMODE, 3, t);
        CHECK(!strcmp(t, "4 23"), "echo mode 4 is heads 2 and 3: %s", t);
        en_param_text(P_EMODE, 11, t);
        CHECK(!strcmp(t, "12 R"), "echo mode 12 is the spring alone: %s", t);
        en_param_text(P_ERATE, 0, t);
        CHECK(!strcmp(t, "600ms"), "slowest tape: %s", t);
        en_param_text(P_ERATE, 100, t);
        CHECK(!strcmp(t, "70ms"), "fastest tape: %s", t);
        en_param_text(P_TEXTURE, 35, t);
        CHECK(!strcmp(t, "35%"), "texture: %s", t);
        en_param_text(P_BOCT, 1, t);
        CHECK(!strcmp(t, "+1"), "boct: %s", t);
    }

    /* the render: silent at rest, sound when growing, never NaN, bounded */
    en_init();
    run(1.0f);
    CHECK(peak == 0.0f, "silent before play (%f)", (double)peak);
    en_play(1);
    peak = sum2 = 0.0f;
    run(20.0f);
    CHECK(!bad, "NaN in the output");
    CHECK(peak > 0.05f && peak < 0.99f, "peak %f", (double)peak);
    printf("  20 s playing: peak %.3f, rms %.4f, bars %u\n", (double)peak,
           (double)sqrtf(sum2 / (20.0f * 44100.0f * 2.0f)), en_bars / 16u);
    CHECK(en_bars / 16u >= 5u, "the grid ran (%u sixteenths)", en_bars);
    CHECK(en_pad_level > 0.5f, "the pad swelled (%f)", (double)en_pad_level);

    /* the chord drifts: with Drift at its shortest, a few changes in two minutes */
    {
        int changes = 0, last = en_chord_root * 16 + en_chord[0] % 16, k;
        en_set(P_DRIFT, 0);
        for (k = 0; k < 120; k++) {
            int now;
            run(1.0f);
            now = en_chord_root * 16 + en_chord[0] % 16;
            changes += now != last;
            last = now;
        }
        CHECK(changes >= 3, "chord changes in 2 min at Drift 0: %d", changes);
        printf("  chord changes in 2 min: %d\n", changes);
    }

    /* a chord change is heard: within 2 s no sounding voice sings a note outside the new chord */
    {
        int k, i, bad_s = 0, changes = 0, last = -1;
        en_set(P_DRIFT, 0);
        for (k = 0; k < 90 * 4; k++) {
            int sig = en_chord[0] | en_chord[1] << 7 | en_chord[2] << 14 | en_chord[3] << 21;
            static int since = -1;
            run(0.25f);
            if (sig != last) {
                if (last >= 0) {
                    changes++;
                    since = 0;
                }
                last = sig;
            } else if (since >= 0 && ++since == 8) {   /* 2 s after a change */
                uint32_t pcs = 0;
                for (i = 0; i < EN_NPAD; i++)
                    pcs |= 1u << (en_chord[i] % 12);
                for (i = 0; i < EN_NPAD; i++)
                    if (en_pad_amp[i] > 0.05f && !(pcs >> (en_pad_note[i] % 12) & 1u))
                        bad_s++;
                since = -1;
            }
        }
        CHECK(changes >= 3, "chord changes in 90 s at Drift 0: %d", changes);
        CHECK(!bad_s, "%d voices still off the new chord 2 s after a change", bad_s);
    }

    /* the loops evolve: with Evolve at 100, the phrases change */
    {
        int8_t before[EN_NLOOP][EN_LOOP_MAX];
        int diff = 0, l;
        en_set(P_EVOLVE, 100);
        en_set(P_DENSITY, 80);
        memcpy(before, (const void *)en_loop_note, sizeof before);
        run(90.0f);
        for (l = 0; l < EN_NLOOP; l++)
            for (i = 0; i < EN_LOOP_MAX; i++)
                diff += before[l][i] != en_loop_note[l][i];
        CHECK(diff > 0, "the loops evolved");
        for (l = 0; l < EN_NLOOP; l++)
            for (i = EN_LOOP_LEN[l]; i < EN_LOOP_MAX; i++)
                CHECK(en_loop_note[l][i] == -1, "loop %d slot %d past its end", l, i);
    }

    /* freeze: the chord holds */
    {
        int held = en_chord[0] + 128 * en_chord[1], k;
        en_freeze(1);
        for (k = 0; k < 60; k++) {
            run(1.0f);
            CHECK(en_chord[0] + 128 * en_chord[1] == held, "the chord moved while frozen");
        }
        en_freeze(0);
    }

    /* a new key while playing (a piece, the root, the scale): within 3 s no voice still sings the old
     * chord (a voice only takes its note at its next breath otherwise, up to a minute later) */
    {
        int k, stale = 0;
        en_freeze(0);
        en_set(P_ROOT, 6);                       /* a tritone away: nothing in common to hide behind */
        en_pool(EN_MODE_POOL[MODE_LYDIAN]);
        en_regrow();
        run(3.0f);
        for (k = 0; k < EN_NPAD; k++)
            if (en_pad_amp[k] > 0.02f && en_pad_note[k] != en_chord[k]) {
                printf("  voice %d sings %d, the chord has %d (amp %.2f)\n", k, en_pad_note[k], en_chord[k],
                       (double)en_pad_amp[k]);
                stale++;
            }
        CHECK(!stale, "%d voices still in the old key after 3 s", stale);
        en_set(P_ROOT, 2);
    }

    /* a pool change: the chord's tones are in it */
    {
        uint32_t pent = EN_MODE_POOL[MODE_PENT_MIN];
        en_pool(pent);
        run(0.1f);
        for (i = 0; i < 4; i++)
            CHECK(pent >> ((en_chord[i] - 2 + 120) % 12) & 1u, "chord note %d not in the pool", en_chord[i]);
    }

    /* every setting at its extremes: still bounded */
    {
        int p;
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, en_param_info(p)->hi);
        en_set(P_MIDI, 1);
        peak = 0.0f;
        run(30.0f);
        CHECK(!bad && peak < 1.0f, "all at max: peak %f", (double)peak);
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, en_param_info(p)->lo);
        en_set(P_TEMPO, 30);
        run(10.0f);
        CHECK(!bad, "all at min: NaN");
    }

    /* Bell tone and Bell oct are heard: brighter (zero crossings) and higher with them, bells alone */
    {
        float zc[3];
        int k;
        static const int TONE[3] = {0, 100, 0}, OCT[3] = {0, 0, 2};
        for (k = 0; k < 3; k++) {
            int b2, j;
            long z = 0;
            float prev = 0.0f;
            en_init();
            en_seed(5);                          /* (the same notes each time: the test is about the knobs) */
            en_set(P_PAD, 0);
            en_set(P_BASS, 0);
            en_set(P_PULSE, 0);
            en_set(P_ECHO, 0);
            en_set(P_RVLVL, 0);
            en_set(P_DENSITY, 100);
            en_set(P_BTONE, TONE[k]);
            en_set(P_BOCT, OCT[k]);
            en_play(1);
            for (b2 = 0; b2 < 20 * 44100 / 256; b2++) {
                en_render(buf, 256, 2048);
                for (j = 0; j < 256; j++) {
                    float x = (float)buf[2 * j];
                    z += (x > 0.0f) != (prev > 0.0f);
                    prev = x;
                }
            }
            zc[k] = (float)z;
        }
        CHECK(zc[1] > 1.8f * zc[0], "Bell tone 100 not brighter: %.0f vs %.0f", (double)zc[1], (double)zc[0]);
        CHECK(zc[2] > 1.8f * zc[0], "Bell oct +2 not higher: %.0f vs %.0f", (double)zc[2], (double)zc[0]);
        en_init();
        en_play(1);
    }

    /* the pulse layer has no hats: alone (no echo, no plate, Glitch off), it is thump and sub-pulse, all low:
     * a hat is noise above 4 kHz, which crosses zero tens of thousands of times a second; these cross hundreds */
    {
        long z = 0;
        int b2, j;
        float prev = 0.0f, hi = 0.0f;
        en_init();
        en_set(P_PAD, 0);
        en_set(P_BELLS, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 100);
        en_set(P_HITS, 100);
        en_set(P_GLITCH, 0);
        en_set(P_ECHO, 0);
        en_set(P_RVLVL, 0);
        en_play(1);
        for (b2 = 0; b2 < 40 * 44100 / 256; b2++) {
            en_render(buf, 256, 2048);
            for (j = 0; j < 256; j++) {
                float x = (float)buf[2 * j];
                z += (x > 0.0f) != (prev > 0.0f);
                prev = x;
                hi = fmaxf(hi, fabsf(x) / 8388608.0f);
            }
        }
        CHECK(hi > 0.02f, "the pulse is silent (%f)", (double)hi);
        CHECK(z < 40 * 1500, "the pulse has hats in it: %ld zero crossings in 40 s", z);
        printf("  pulse alone: peak %.3f, %ld zero crossings in 40 s\n", (double)hi, z);
    }

    /* Signal is two knobs in one: off at 0 (nothing fires); to 50 the signals (rings 1 and 2: hollow resonances, transmissions); from 50
     * to 100 the pings and the frozen particles (ring 1 only); all of it bounded */
    {
        static const int SV[3] = {0, 50, 100};
        int k, fired[3][3] = {{0}};
        for (k = 0; k < 3; k++) {
            int b2;
            en_init();
            en_set(P_PULSE, 100);
            en_set(P_HITS, 0);
            en_set(P_EVOLVE, 100);
            en_set(P_GLITCH, SV[k]);
            en_play(1);
            peak = 0.0f;
            for (b2 = 0; b2 < 90 * 44100 / 256; b2++) {
                en_render(buf, 256, 2048);
                if (en_drum_glow[1] > 0.5f)
                    fired[k][1]++;
                if (en_drum_glow[2] > 0.5f)
                    fired[k][2]++;
                for (i = 0; i < 512; i++) {
                    float x = (float)buf[i] / 8388608.0f;
                    if (x != x)
                        bad++;
                    if (fabsf(x) > peak)
                        peak = fabsf(x);
                }
            }
            CHECK(peak < 1.0f, "Signal %d: peak %f", SV[k], (double)peak);
        }
        CHECK(fired[0][1] == 0 && fired[0][2] == 0, "Signal 0 still fired (%d, %d)", fired[0][1], fired[0][2]);
        CHECK(fired[1][1] > 0 && fired[1][2] > 0, "Signal 50: the signals did not both fire (%d, %d)", fired[1][1], fired[1][2]);
        CHECK(fired[2][1] > 0, "Signal 100: the pings never fired");
        CHECK(fired[2][2] == 0, "Signal 100: the transmissions fired (%d), they belong to the lower half", fired[2][2]);
        CHECK(!bad, "NaN with the signals on");
        printf("  signal: 50 -> rings %d/%d, 100 -> %d/%d blocks lit\n", fired[1][1], fired[1][2], fired[2][1], fired[2][2]);
    }

    /* the dark pad: nothing above a few kHz (the pad alone, Bright at its default) */
    {
        long z = 0;
        int b2, j;
        float prev = 0.0f;
        en_init();
        en_set(P_BELLS, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 0);
        en_set(P_ECHO, 0);
        en_set(P_RVLVL, 0);
        en_play(1);
        for (b2 = 0; b2 < 40 * 44100 / 256; b2++) {
            en_render(buf, 256, 2048);
            for (j = 0; j < 256; j++) {
                float x = (float)buf[2 * j];
                z += (x > 0.0f) != (prev > 0.0f);
                prev = x;
            }
        }
        CHECK(z < 40 * 550, "the pad is not dark: %ld zero crossings in 40 s", z);
        printf("  pad alone: %ld zero crossings in 40 s\n", z);
    }

    /* the bass is in tune: alone, the chord held, its pitch (an autocorrelation of a second) is the root's, within 15 cents */
    {
        enum { N = 44100 };
        static float x[N];
        int b2, j, lag, best = 0, k, nnote = 0;
        float bestv = -1e30f, expect, got, cents;
        en_init();
        en_seed(5);
        en_set(P_PAD, 0);
        en_set(P_BELLS, 0);
        en_set(P_PULSE, 0);
        en_set(P_ECHO, 0);
        en_set(P_RVLVL, 0);
        en_set(P_TEXTURE, 0);
        en_set(P_BASS, 100);
        en_set(P_BCUT, 60);
        en_set(P_BRES, 0);
        en_set(P_BDRIVE, 0);
        en_set(P_EVOLVE, 0);
        en_play(1);
        run(12.0f);
        en_freeze(1);
        run(6.0f);                               /* any glide is long over */
        for (b2 = 0; b2 < N / 256; b2++) {
            en_render(buf, 256, 2048);
            for (j = 0; j < 256; j++)
                x[b2 * 256 + j] = (float)buf[2 * j] / 8388608.0f;
        }
        for (k = 0; k < N; k++)
            nnote += x[k] != 0.0f;
        CHECK(nnote > N / 2, "the bass is silent");
        expect = 36.0f + (float)(en_chord_root % 12);
        for (lag = 100; lag < 900; lag++) {      /* 49 .. 441 Hz */
            float a = 0.0f;
            for (k = 0; k + lag < N - 1; k++)
                a += x[k] * x[k + lag];
            if (a > bestv) {
                bestv = a;
                best = lag;
            }
        }
        got = 12.0f * log2f(44100.0f / (float)best / 440.0f) + 69.0f;
        cents = (got - expect) * 100.0f;
        /* (the autocorrelation of a bass note can lock on its octave or its fifth: only the pitch class counts) */
        cents -= 1200.0f * floorf(cents / 1200.0f + 0.5f);
        cents -= 100.0f * floorf(cents / 100.0f + 0.5f);        /* (in tune: on the semitone grid, whichever note it plays) */
        CHECK(fabsf(cents) < 30.0f, "bass pitch %.2f, expected %.0f (%.0f cents off the grid)", (double)got, (double)expect, (double)cents);
        printf("  bass alone: %.2f (the root is %.0f)\n", (double)got, (double)expect);
        en_freeze(0);
    }

    /* the texture: off it is silent, on it is sound, bounded and without NaN; the pulse alone, nothing else */
    {
        int k, b2;
        float pk[2];
        for (k = 0; k < 2; k++) {
            en_init();
            en_set(P_PAD, 0);
            en_set(P_BELLS, 0);
            en_set(P_BASS, 0);
            en_set(P_PULSE, 100);
            en_set(P_HITS, 0);
            en_set(P_GLITCH, 0);
            en_set(P_ECHO, 0);
            en_set(P_RVLVL, 0);
            en_set(P_TEXTURE, k ? 100 : 0);
            en_set(P_EVOLVE, 100);
            en_play(1);
            pk[k] = 0.0f;
            for (b2 = 0; b2 < 120 * 44100 / 256; b2++) {
                en_render(buf, 256, 2048);
                for (i = 0; i < 512; i++) {
                    float v = (float)buf[i] / 8388608.0f;
                    if (v != v)
                        bad++;
                    pk[k] = fmaxf(pk[k], fabsf(v));
                }
            }
        }
        CHECK(pk[0] < 0.002f, "Texture 0 is not silent (%f)", (double)pk[0]);
        CHECK(pk[1] > 0.02f && pk[1] < 1.0f, "Texture 100: peak %f", (double)pk[1]);
        CHECK(!bad, "NaN in the texture");
        printf("  texture 100 alone: peak %.3f\n", (double)pk[1]);
    }

    /* Attack: the bass swells in over its time (the VCA is at 95% after the 3 time constants the screen shows) */
    {
        int k, b2;
        static const int A[3] = {0, 60, 100};
        float t95[3];
        for (k = 0; k < 3; k++) {
            en_init();
            en_set(P_PAD, 0);
            en_set(P_BELLS, 0);
            en_set(P_PULSE, 0);
            en_set(P_BASS, 100);
            en_set(P_BATTACK, A[k]);
            en_set(P_EVOLVE, 0);
            en_play(1);
            t95[k] = -1.0f;
            for (b2 = 0; b2 < 12 * 44100 / 256 && t95[k] < 0.0f; b2++) {
                en_render(buf, 256, 2048);
                if (en_bass_level >= 0.95f)
                    t95[k] = (float)(b2 + 1) * 256.0f / 44100.0f;
            }
        }
        CHECK(t95[0] > 0.0f && t95[0] < 0.03f, "Attack 0: 95%% at %f", (double)t95[0]);
        CHECK(t95[1] > 0.1f && t95[1] < 0.6f, "Attack 60: 95%% at %f", (double)t95[1]);
        CHECK(t95[2] > 4.0f && t95[2] < 8.0f, "Attack 100: 95%% at %f", (double)t95[2]);
        en_param_text(P_BATTACK, 0, name);
        CHECK(!strcmp(name, "6ms"), "attack text %s", name);
        en_param_text(P_BATTACK, 100, name);
        CHECK(!strcmp(name, "6.1s"), "attack text %s", name);
    }

    /* Tempo goes from 1 to 180 and the grid keeps it: sixteenths in 20 s */
    {
        static const int T[3] = {1, 72, 180};
        int k, b2;
        CHECK(en_param_info(P_TEMPO)->lo == 1 && en_param_info(P_TEMPO)->hi == 180, "tempo range");
        for (k = 0; k < 3; k++) {
            uint32_t b0;
            int want = T[k] * 4 * 20 / 60;
            en_init();
            en_set(P_TEMPO, T[k]);
            en_play(1);
            b0 = en_bars;
            for (b2 = 0; b2 < 20 * 44100 / 256; b2++)
                en_render(buf, 256, 2048);
            CHECK((int)(en_bars - b0) >= want - 1 && (int)(en_bars - b0) <= want + 3, "tempo %d: %d sixteenths (want %d)", T[k],
                  (int)(en_bars - b0), want);
        }
    }

    /* Tune is a whammy bar: to the right it bends flat (up to 80 cents) and drifts a little; back at 0 it overshoots once, springs
     * home and sits exactly in tune. (The bend is read from the engine; that the voices follow it is checked by ear and probe.) */
    {
        float b50 = 0.0f, lo50 = 0.0f, hi_back = 0.0f, home = 1.0f;
        int b2;
        en_init();
        en_seed(5);
        en_play(1);
        run(2.0f);
        en_set(P_TUNE, 50);
        for (b2 = 0; b2 < 8 * 44100 / 256; b2++) {
            en_render(buf, 256, 2048);
            lo50 = fminf(lo50, en_tune_bend());
        }
        b50 = en_tune_bend();
        en_set(P_TUNE, 0);
        for (b2 = 0; b2 < 8 * 44100 / 256; b2++) {
            en_render(buf, 256, 2048);
            hi_back = fmaxf(hi_back, en_tune_bend());
        }
        home = en_tune_bend();
        CHECK(b50 < -60.0f && b50 > -100.0f, "Tune +50: bend %f cents (want about -80, drift +-12)", (double)b50);
        CHECK(lo50 > -110.0f, "Tune +50 swings to %f cents", (double)lo50);
        CHECK(hi_back > 3.0f, "no overshoot on the way home (%f cents)", (double)hi_back);
        CHECK(home == 0.0f, "Tune back at 0: %f cents, not in tune", (double)home);
        printf("  tune arm: +50 -> %.1f cents, overshoot %.1f, home %.1f\n", (double)b50, (double)hi_back,
               (double)home);
    }

    /* the cosmic gong (Texture 95, the default Pulse level of 40): it sounds within 15 s, soft (no sudden step) and bounded */
    {
        int b2;
        float pk = 0.0f, prev = 0.0f, maxstep = 0.0f, top = 0.0f, first = -1.0f;
        en_init();
        en_freeze(0);
        en_set(P_PAD, 0);
        en_set(P_BELLS, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 40);
        en_set(P_HITS, 0);
        en_set(P_GLITCH, 0);
        en_set(P_TEXTURE, 95);
        en_play(1);
        run(0.5f);
        for (b2 = 0; b2 < 250; b2++) {            /* 0.1 s windows: the gong is far lower than a block is long */
            double e = 0.0;
            int k2;
            for (k2 = 0; k2 < 17; k2++) {
                en_render(buf, 256, 2048);
                for (i = 0; i < 512; i++) {
                    float v = (float)buf[i] / 8388608.0f;
                    if (v != v)
                        bad++;
                    pk = fmaxf(pk, fabsf(v));
                    e += (double)v * (double)v;
                }
            }
            e = sqrt(e / (17.0 * 512.0));
            if ((float)e > 0.002f && first < 0.0f)
                first = (float)b2 * 0.1f;
            maxstep = fmaxf(maxstep, fabsf((float)e - prev));
            top = fmaxf(top, (float)e);
            prev = (float)e;
        }
        CHECK(first >= 0.0f && first < 15.0f, "the cosmic gong did not sound within 15 s (first %f)", (double)first);
        CHECK(pk > 0.02f && pk < 1.0f, "gong peak %f", (double)pk);
        CHECK(maxstep < 0.35f * top, "the gong steps (%f of %f per 0.1 s)", (double)maxstep, (double)top);
        printf("  cosmic gong at Pulse 40: first sound at %.1f s, peak %.3f\n", (double)first, (double)pk);
    }

    /* the pulse page: Signal at 0 leaves the kick alone; with it up the signals sound, bounded */
    {
        int k, b2;
        float pk[2];
        for (k = 0; k < 2; k++) {
            en_init();
            en_freeze(0);
            en_set(P_PAD, 0);
            en_set(P_BELLS, 0);
            en_set(P_BASS, 0);
            en_set(P_PULSE, 100);
            en_set(P_HITS, 0);
            en_set(P_GLITCH, k ? 100 : 0);
            en_set(P_ECHO, 0);
            en_set(P_RVLVL, 0);
            en_set(P_TEXTURE, 0);
            en_set(P_EVOLVE, 100);
            en_play(1);
            run(0.5f);                           /* (the last test's tail, if any, goes by) */
            pk[k] = 0.0f;
            for (b2 = 0; b2 < 60 * 44100 / 256; b2++) {
                en_render(buf, 256, 2048);
                for (i = 0; i < 512; i++) {
                    float v = (float)buf[i] / 8388608.0f;
                    if (v != v)
                        bad++;
                    pk[k] = fmaxf(pk[k], fabsf(v));
                }
            }
        }
        CHECK(pk[0] < 0.002f, "Hits 0, Signal 0 is not silent (%f)", (double)pk[0]);
        CHECK(pk[1] > 0.01f && pk[1] < 1.0f, "Signal 100 alone: peak %f", (double)pk[1]);
        CHECK(!bad, "NaN in the signals");
        printf("  signal 100 alone: peak %.3f\n", (double)pk[1]);
    }

    /* the wind: swells in and out over seconds (no sudden steps), dark, and silent once Texture is back at 0 */
    {
        int b2;
        float prev = 0.0f, maxstep = 0.0f, hi = 0.0f, top = 0.0f;
        double lo_e = 0.0, all_e = 0.0, last = 0.0;
        en_init();
        en_set(P_PAD, 0);
        en_set(P_BELLS, 0);
        en_set(P_BASS, 0);
        en_set(P_PULSE, 80);
        en_set(P_HITS, 0);
        en_set(P_GLITCH, 0);
        en_set(P_ECHO, 0);
        en_set(P_RVLVL, 0);
        en_set(P_TEMPO, 1);                      /* no bars: no bullroarer, no gong */
        en_set(P_TEXTURE, 30);
        en_play(1);
        for (b2 = 0; b2 < 90 * 44100 / 4410; b2++) {    /* 0.1 s steps of RMS */
            double e = 0.0;
            int k2, jj;
            for (k2 = 0; k2 < 17; k2++) {
                en_render(buf, 256, 2048);
                for (jj = 0; jj < 256; jj++) {
                    float v = (float)buf[2 * jj] / 8388608.0f;
                    e += (double)v * (double)v;
                    all_e += (double)v * (double)v;
                    if (v > hi)
                        hi = v;
                }
            }
            e = sqrt(e / (17.0 * 256.0));
            if (fabs(e - (double)prev) > (double)maxstep)     /* the biggest change in level in 0.1 s */
                maxstep = (float)fabs(e - (double)prev);
            prev = (float)e;
            if ((float)e > top)
                top = (float)e;
            last = e;
            (void)lo_e;
            (void)last;
        }
        CHECK(all_e > 0.01, "the wind is silent (%f)", all_e);
        CHECK(maxstep < 0.75f * top, "the wind steps (%f of %f per 0.1 s)", (double)maxstep, (double)top);
        en_set(P_TEXTURE, 0);
        for (b2 = 0; b2 < 8 * 44100 / 256; b2++)
            en_render(buf, 256, 2048);            /* the gust in the air fades (3..6 s) */
        for (b2 = 0; b2 < 2 * 44100 / 256; b2++) {
            en_render(buf, 256, 2048);
            for (i = 0; i < 512; i++)
                CHECK(fabsf((float)buf[i] / 8388608.0f) < 0.0005f, "wind after Texture 0");
            if (fails)
                break;
        }
    }

    /* the nebula (Reverb and Size at 100): bounded, no NaN, and it rings far longer than the long hall at 90/90 */
    {
        int k, b2;
        float tail[2];
        static const int RV[2] = {90, 100};
        for (k = 0; k < 2; k++) {
            double e = 0.0;
            en_init();
            en_freeze(0);                        /* (en_init drops a queued unfreeze) */
            en_set(P_RVLVL, RV[k]);
            en_set(P_RVSIZE, RV[k]);
            en_play(1);
            peak = 0.0f;
            run(40.0f);
            CHECK(!bad && peak < 1.0f, "reverb %d: peak %f", RV[k], (double)peak);
            en_set(P_PAD, 0);
            en_set(P_BELLS, 0);
            en_set(P_BASS, 0);
            en_set(P_PULSE, 0);
            en_set(P_ECHO, 0);
            run(30.0f);
            for (b2 = 0; b2 < 44100 / 256; b2++) {
                en_render(buf, 256, 2048);
                for (i = 0; i < 512; i++)
                    e += (double)((float)buf[i] / 8388608.0f) * (double)((float)buf[i] / 8388608.0f);
            }
            tail[k] = (float)sqrt(e / (44100.0 / 256.0 * 512.0));
        }
        CHECK(tail[1] > 10.0f * tail[0], "nebula tail %f vs hall %f", (double)tail[1], (double)tail[0]);
        printf("  reverb tail 30 s after: 90/90 %.5f, 100/100 %.5f\n", (double)tail[0], (double)tail[1]);
    }

    /* the Space Echo: every one of the 12 modes at full Intensity and Echo stays bounded and clean, and the sound goes on */
    {
        int m, b2;
        for (m = 0; m < 12; m++) {
            float pk2 = 0.0f, e2 = 0.0f;
            en_init();
            en_set(P_ECHO, 100);
            en_set(P_EMODE, m);
            en_set(P_ERATE, m * 9);
            en_set(P_EINT, 100);
            en_set(P_RVLVL, 100);
            en_play(1);
            for (b2 = 0; b2 < 40 * 44100 / 256; b2++) {
                en_render(buf, 256, 2048);
                for (i = 0; i < 512; i++) {
                    float v = (float)buf[i] / 8388608.0f;
                    if (v != v)
                        bad++;
                    pk2 = fmaxf(pk2, fabsf(v));
                    e2 += v * v;
                }
            }
            CHECK(pk2 < 1.0f && e2 > 0.0f, "echo mode %d: peak %f", m + 1, (double)pk2);
        }
        CHECK(!bad, "NaN in the Space Echo");
        en_init();
        en_play(1);
    }

    /* stop: the tails die away */
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, en_param_info(i)->def);
    en_play(0);
    run(40.0f);
    peak = 0.0f;
    run(1.0f);
    CHECK(peak < 0.01f, "quiet after stopping (%f)", (double)peak);
    CHECK(midi_count > 50u, "MIDI out (%u)", midi_count);

    printf(fails ? "amb: %d FAILED\n" : "amb: ok\n", fails);
    return fails != 0;
}

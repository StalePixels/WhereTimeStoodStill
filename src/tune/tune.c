/* The music and the effects, from the player's file: notes, envelopes, instruments, effects.
 * This plays them on the AY the way the original does, once in a frame of 50 Hz.
 *
 * docs/map.md has the tables. They are copied to `data` at the start. */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "../game.h"

#define FROM    0x7000
#define SIZE    0xC00
/* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn. So each array
 * here has a pointer, and the code uses that. The plain form is the array alone. */
static u8 data_all[SIZE];
static u8 *data = data_all;
#define D(a)    (data[(u16)(a) - FROM])

#define EFFECTS     0x7795              /* 16 bytes each */
#define INSTRUMENTS 0x777D
#define LIMITS      0x70FB              /* the steps of each part of the music */
#define PITCHES     0x7995              /* envelopes of the pitch */
#define VOLUMES     0x7A45              /* envelopes of the volume, 16 steps */
#define PERIODS     0x7AA5              /* 48 of an octave */
#define DRUM        0x22                /* the steps with a drum, the first in bit 7 */

typedef struct {
    u16 count;                          /* frames until the next effect */
    u8 next, asked;
    u16 goal, now, speed;               /* the pitch, in quarters of a semitone */
    s16 off;                            /* from the envelope */
    u16 period, age;
    u8 pitch_from, pad, pitch;
    u8 loud, volume, at, wait, rate, mix;
} voice_t;
static voice_t voices[3];

static u8 part, part_next, key_, noise, mixer, beat;
static u16 pos;

static void note_begins(voice_t *v)     /* 0x7604 */
{
    v->age = 0;
    v->wait = 1;
    v->at = 0xFF;
}

static void note(voice_t *v, u8 n, u8 up)
{
    u8 p = n & 0x7F;

    if (!p)
        return;
    p = (u8)(p + key_ + up) << 2;
    v->goal = p;
    if (!(n & 0x80))
        v->now = p;
    note_begins(v);
}

static void instrument(voice_t *v, u8 n)
{
    const u8 *p = &D(INSTRUMENTS + n);

    v->speed = p[0] | p[1] << 8;
    v->pitch_from = p[2];
    v->pad = p[3];
    v->pitch = p[4];
    v->volume = p[5];
    v->rate = p[6];
    v->mix = p[7];
}

static void instruments(u8 a)
{
    instrument(voices, a);
    instrument(voices + 1, 8);
    instrument(voices + 2, 16);
    part_next = part + 1;
}

/* A part of the music: the patterns of the three voices, how high the second one is, and how
 * the steps go: LONG all in one row, SHORT the third voice in rows of 8, KEYS a new key for
 * each 32 steps. DRUMS: with the drum. */
enum { LONG, SHORT, KEYS, DRUMS = 4 };
typedef struct {
    u16 a, b, c;
    u8 b_up, way;
} pattern_t;

static void step(const pattern_t *p)    /* 10 frames for each */
{
    u8 v;
    u16 a = pos, b = pos, c = pos;

    if (++beat != 10)
        return;
    beat = 0;
    if (p->way)
        c &= 7;
    if (p->way == KEYS) {
        key_ = pos >> 5;
        a &= 15;
        b &= 7;
    }
    v = D(p->a + a);
    if (v) {
        voices[0].pitch = v & 0xF0;
        note(voices, v & 15, 0x18);
    }
    note(voices + 1, D(p->b + b), p->b_up);
    note(voices + 2, D(p->c + c), 0);
    mixer = 0x38;
    if (p->way & DRUMS && DRUM & 0x80 >> (u8)c) {
        noise = 0;
        mixer = 0x30;
    }
    if (++pos == D(LIMITS + part))
        part_next = part + 1;
}

static void music(void)
{
    static const pattern_t patterns[7] = {
        { 0x733F, 0x7405, 0x74CB, 0x18, LONG }, { 0x71F2, 0x71B2, 0x71B2, 0x13, SHORT | DRUMS }, { 0x7212, 0x71D2, 0x71B2, 0x13, SHORT | DRUMS },
        { 0x723C, 0x725C, 0x71B2, 0x13, SHORT | DRUMS }, { 0x723C, 0x727C, 0x71B2, 0x13, SHORT | DRUMS },
        { 0x729C, 0x71B2, 0x71B2, 0x13, KEYS }, { 0x71F2, 0x71B2, 0x71B2, 0x13, SHORT }
    };
    static const u8 which[11] = { 1, 1, 2, 3, 3, 4, 4, 0, 5, 6, 6 };     /* for parts 15 to 25 */

    if (part_next) {
        part = part_next;
        part_next = 0;
        pos = 0;
        beat = 0;
    }
    switch (part) {
    case 0:
    case 4:
        return;
    case 2:
        step(patterns);
        return;
    case 3:
        key_ ^= 1;
        part_next = 2;
        return;
    case 22:
        instruments(8);
        return;
    }
    if (part < 15)
        instruments(0);
    else if (part > 25)
        part_next = 14;
    else
        step(patterns + which[part - 15]);
}

/* --- effects: only while no music plays ------------------------------------------------------------ */

static void effect(voice_t *v)          /* 0x76D3 */
{
    const u8 *p;
    u8 n;

    if (part != 4)
        return;
    if (!++v->count) {
        n = v->next;
    } else {
        n = v->asked;
        v->asked = 0;
    }
    if (!n)
        return;
    p = &D(EFFECTS + ((u16)n << 4));
    v->count = p[0] | p[1] << 8;
    v->next = p[2];
    memcpy(&v->goal, p + 3, 6);
    v->pitch_from = p[9];
    v->pad = p[10];
    v->pitch = p[11];
    v->volume = p[12];
    v->rate = p[13];
    v->mix = p[14];
    mixer = voices[0].mix ^ 0x39;
    noise = voices[0].now;
    note_begins(v);
}

static void voice(voice_t *v)
{
    u16 p, n;
    u8 octave;

    effect(v);
    if (!--v->wait) {
        v->wait = v->rate;
        if (v->at != 15) {
            ++v->at;
            v->loud = D(VOLUMES + v->volume + v->at);
        }
    }
    ++v->age;
    v->off = v->pitch_from >= v->age ? 0 : (s8)D(PITCHES + (v->pitch | (u8)v->age & 15));
    if (v->now > v->goal)
        v->now -= v->speed;
    else if (v->now < v->goal)
        v->now += v->speed;
    p = v->now + v->off;
    for (octave = 1; p >= 48 && octave < 15; ++octave)
        p -= 48;
    n = D(PERIODS + (p << 1)) | D(PERIODS + 1 + (p << 1)) << 8;
    v->period = n >> octave;
}

static void ay(u8 n, u8 v)
{
    z80_outp(0xFFFD, n);
    z80_outp(0xBFFD, v);
}

/* Once in a frame. noise_a, noise_b and noise_c ask for an effect, one in each voice. */
void sound_frame(void)
{
    u8 i;
    voice_t *v = voices;

    if (noise_a)
        voices[0].asked = noise_a;
    if (noise_b)
        voices[1].asked = noise_b;
    if (noise_c)
        voices[2].asked = noise_c;
    noise_a = noise_b = noise_c = 0;
    music();
    for (i = 0; i < 3; ++i, ++v) {
        voice(v);
        ay(i << 1, v->period);
        ay((i << 1) + 1, (u8)(v->period >> 8) & 15);
        ay(8 + i, v->loud & 15);
    }
    ay(6, noise & 31);
    ay(7, mixer & 0x3F);
}

/* arg[0]: 14 the music of the game, 1 the menu's, 4 no music but the effects. */
void sound_tune(void)                   /* 0x7924 */
{
    u8 i;

    part_next = arg[0];
    part = 0;
    key_ = 0;
    mixer = 0x38;
    for (i = 0; i < 3; ++i) {
        voices[i].loud = 0;
        voices[i].next = 0;
        voices[i].asked = 0;
        voices[i].at = 15;
    }
}

void sound_start(void)
{
    ZXN_NEXTREG(REG_MMU3, PAGE_LOW);
    memcpy(data, WIN3 + (FROM - 0x6000), SIZE);
    memset(voices, 0, sizeof voices);
    voices[0].wait = voices[1].wait = voices[2].wait = 1;
    voices[0].rate = voices[1].rate = voices[2].rate = 1;
    arg[0] = 4;
    sound_tune();
}

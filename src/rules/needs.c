/* Strength, food and water of the four, and what they say about it. */
#include "rules.h"

/* 8 bytes each: strength, food, water, shots, 0xFF, patience, 0xFF, 0xFF. */
#define LEVELS(who) (0xD5C4 + ((u16)(who) << 3))
#define LIMITS(who) (0xD5E4 + ((u16)(who) << 3))

static u8 b_text;

static void grows(u16 p)
{
    if (B3(p) != NONE)
        ++B3(p);
}

static void falls(u16 p, u8 who)        /* 0xD69A. The limit is 32 bytes on */
{
    u8 v;

    if (!B3(p))
        return;
    --B3(p);
    if (who == NONE)
        return;
    v = B3(p) - B3(p + 32);
    if (v == 0x20)
        say(b_text, who);
    ++b_text;
    if (v == 0x10)
        say(b_text, who);
}

static void needs_of(rec_t *t)
{
    u8 who = t->who, c = who, way = t->face & 0xFC;
    u16 p = LEVELS(who);

    b_text = 0x15;
    if (way == WET) {                   /* he rests */
        if (t->want == 10)
            c = NONE;
        grows(p);
    } else if (way == LOW) {
        falls(p, c);
    }
    if (!t->want)
        grows(p);
    else
        falls(p, c);
    b_text = 0x17;
    falls(p + 1, c);
    b_text = 0x19;
    falls(p + 2, c);
    b_text = 0x1B;
    if ((RECS->face & 0xFC) != WET)
        grows(p + 5);
    else if (B3(p + 2) >= 0x40)
        falls(p + 5, c);
}

void needs(void)
{
    rec_t *t = RECS;
    u8 n;

    if (pass_low & 0x1F)
        return;
    for (n = 8; n; --n, ++t)
        if (t->who < 4 && t->does < 8)
            needs_of(t);
}

static void weaker(u16 p)
{
    if (B3(p))
        --B3(p);
}

/* What someone does when he is weak, or has had enough. */
void feels(rec_t *t)
{
    u8 who = t->who, v;
    u16 p;

    if (who >= 39) {
        if (who >= 45)
            return;
        if (!(pass_low & 3))
            noise_a = 0x10;
        if (t->face >= 12)
            return;
        v = t->want & 0x7F;
        if (v && v < 5)
            t->want = v + 5;
        return;
    }
    if (who >= 4 || (t->does & 0x1F) >= 2)
        return;
    p = LEVELS(who);
    v = B3(p);
    if (!v) {
        t->want = NEW | 11;
        t->does = DEAD | FIXED;
        return;
    }
    if (v < B3(p + 32)) {
        v -= B3(p + 32);
        if ((t->face & 0xFC) == WET) {
            t->want = NEW;
        } else if (v < 0xE0) {
            say(5, who);
            t->want = NEW | 10;
        }
    }
    if (!B3(p + 1))
        weaker(p);
    if (!B3(p + 2))
        weaker(p);
    v = B3(p + 5);
    if (v >= B3(p + 37)) {
        t->does = DOES_FOLLOW;
        return;
    }
    v -= B3(p + 37);
    if (v >= 0xFE || !t->does)
        return;
    if (v == 0xFD)
        say(6, who);
    nearest(map_now, B3(0xDB08), B3(0xDB09));
    t->does = DOES_PATH;
    t->to_x = aim[1];
    t->to_y = aim[2];
}


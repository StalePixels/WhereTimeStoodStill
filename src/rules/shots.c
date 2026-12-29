/* Bullets, spears and arrows. Each of the eight near the window can have one in the air.
 * A bullet is a line that is there for one pass. Spears and arrows fly on
 * until they meet something or leave the window. */
#include <string.h>
#include "rules.h"

#define SHOTS   0xC100
#define NEXT    24
#define SLOW    0x40                    /* a spear or an arrow */
#define DIR     0                       /* direction, SLOW, 0x80 */
#define AGE     1                       /* 0x80: drawn in this pass. From 5 on it sticks */
#define FROM    2                       /* x, y, height, then the place in the picture: words */
#define TO      12
#define HITS    0xC208                  /* the hits that a large animal can take */

static u16 word(u16 p)
{
    return W3(p);
}
static void put(u16 p, u16 v)
{
    B3(p) = v;
    B3(p + 1) = v >> 8;
}

/* Someone shoots, when his last shot is over. */
void shot_starts(rec_t *t)              /* 0xC75A */
{
    u16 s, by, v;
    u8 who = t->who, dir = t->face & 3, i, b;
    const u8 *xyh = (const u8 *)&t->x;

    if (who >= 16)
        return;
    s = SHOTS + (low_of(t) >> 5) * NEXT;
    if ((who < 4 && !B3(0xD5C7 + 8 * who)) || B3(s) != NONE)
        return;
    if (who < 4) {
        b = B3(0xD5C7 + 8 * who);
        B3(0xD5C7 + 8 * who) = b < 2 ? 0 : b - 2;
        if (b < 2)
            say(1, who);
        B3(s) = 0x80 | dir;
    } else {
        noise_c = 2;
        B3(s) = 0x80 | SLOW | dir;
        who = 4;
    }
    B3(s + AGE) = 0;
    /* where the end of the weapon is */
    by = 0xC1C0 + 12 * who + 3 * dir;
    for (i = 0; i < 6; i += 2) {
        b = B3(by++);
        v = xyh[i] | xyh[i + 1] << 8;
        v = b & 0x80 ? v - (b & 0x7F) : v + b;
        put(s + FROM + i, v);
        put(s + TO + i, v);
    }
}

static void dies(rec_t *t)
{
    t->does = DEAD | FIXED;
    t->want = NEW | 11;
}

static void hurts(rec_t *t)             /* 0xC7B6 */
{
    u8 who = t->who & 0x3F, v;
    u16 p;

    if ((who >= 16 && who < 24) || who >= 40)
        return;
    if (who < 4) {
        p = 0xD5C3 + 8 * who;
        v = B3(p) - 12;
        if (B3(p) < 12) {
            B3(p + 1) = 1;
            v = 1;
        }
        B3(p) = v;
        if (!(v & 0x30))
            say(0, who);
        if (v == 1)
            dies(t);
        return;
    }
    if (who < 8) {                      /* the tribe of the chief */
        B3(0xEFED) = 9;
        B3(0xEFEE) = 7;
        if (B3(0xFB5D) == 4 && L8D(0x8D15) && L8D(0x8D15) != NONE)
            far_free();
        L8D(0x8D0D) = NONE;
    } else if (who >= 24) {
        p = HITS + who - 24;
        if (--B3(p))
            return;
        B3(p) = who < 0x1C ? 4 : 2;
        score_at(0x8D08, who < 0x1C ? 25 : 10);
    }
    score_at(0x8D08, 15);
    dies(t);
}

/* What the shot meets, to seen_far, seen_wall, seen. */
static void meets(u16 s)                /* 0xC638 */
{
    u8 dir = B3(s) & 7, odd = dir & 1, less = dir >> 1 & 1, i, v, high;
    u16 x = word(s + FROM), y = word(s + FROM + 2), h = word(s + FROM + 4), p;
    s8 step;

    look_people(odd ? y : x, odd ? x : y, h, odd, less, 6);
    look_walls((odd ? y : x) >> 2, (odd ? x : y) >> 2, odd, less);
    at_x = x;
    at_y = y;
    p = plan_at();
    step = odd ? 1 : 64;
    if (less)
        step = -step;
    high = (h >> 3) & 0x7F;
    for (i = 0; i < 16; ++i, p += step) {
        if (p < 0xC000)                 /* outside the map */
            return;
        v = B1(p);
        if (v >= 0x3F)
            v = 0;
        if (v < high)
            continue;
        i <<= 4;
        if (i < seen_far) {
            seen_far = i;
            seen_wall = 0xFE;
        }
        return;
    }
}

/* The end of the shot, and what it does there. */
static void lands(u16 s)                /* 0xC282 */
{
    u8 dir = B3(s), odd = dir & 1, less = dir & 2, off;
    u16 to = s + TO + (odd << 1), v = word(s + FROM + (odd << 1));

    if (seen_far == NONE) {
        if (!(dir & SLOW))
            noise_a = 3;
        put(to, less ? v - 0x80 : v + 0x80);
        return;
    }
    if (seen_wall == NONE || seen_wall == 0xFE) {
        if (!(dir & SLOW))
            noise_a = 0x17;
        if (seen_wall == NONE) {
            put(to, (u16)B3(seen_at + (odd << 1) + (less >> 1)) << 2);
            return;
        }
        off = (odd ? plan_y : plan_x) & 15;
        v += off;
        if (less)
            v = ((v - seen_far) & 0xFFF0) + 16;
        else
            v = (v + seen_far) & 0xFFF0;
        put(to, v - off);
        return;
    }
    hurts(seen);
    if (!(dir & SLOW))
        noise_a = 3;
    put(to, odd ? seen->y : seen->x);
}

/* Leaves the part of the shot that is in the window. 0: nothing is. */
static u8 clips(u16 s)                  /* 0xE7C7 */
{
    u8 dir = B3(s) & 7, odd = dir & 1;
    u16 from = s + FROM + (odd << 1), to = from + TO - FROM, lo, hi, v, w;

    if (dir == 4)
        return 1;
    v = word(s + FROM + (odd ? 0 : 2));
    w = ((L96(0x9635) | L96(0x9636) << 8) >> 1) + 1;
    if (odd) {
        lo = w + v - 0x200;
        hi = lo + 0x6E;
    } else {
        hi = v + 0x200 - w;
        lo = hi - 0x6E;
    }
    w = L96(0x9638) << 8 | (u8)(L96(0x9637) + L96(0x9632));
    v = 0x607 - (v + w + word(s + FROM + 4));
    if (v < hi)
        hi = v;
    v -= 0x8F;
    if (v > lo)
        lo = v;
    if (dir & 2) {
        if (word(from) >= hi)
            put(from, hi);
        if (word(to) < lo)
            put(to, lo);
        return word(from) >= word(to);
    }
    if (word(from) <= lo)
        put(from, lo);
    if (word(to) >= hi)
        put(to, hi);
    return word(from) < word(to);
}

static void shows(u16 s)                /* 0xC260 */
{
    if (!clips(s)) {
        B3(s) = NONE;
        return;
    }
    place(&B3(s + FROM));
    place(&B3(s + TO));
}

void shots_fly(void)
{
    rec_t *t = RECS;
    u16 s = SHOTS;
    u8 n;

    for (n = 8; n; --n, ++t, s += NEXT) {
        if (B3(s) == NONE)
            continue;
        B3(s + AGE) &= 0x7F;
        if (B3(s) < 0x7F)
            continue;
        if (B3(s) & SLOW) {
            memcpy(&B3(s + TO), &B3(s + FROM), 6);
        } else {
            t->who |= 0x80;
            meets(s);
            lands(s);
            shows(s);
        }
        t->who &= 0x7F;
    }
}

/* A spear or an arrow, once in each pass when the picture is made. */
void shot_flies(u16 s)                  /* 0xC58A */
{
    rec_t *t;
    u8 dir = B3(s) & 3, odd = dir & 1, v;
    u16 from = s + FROM + (odd << 1), to = from + TO - FROM, p;

    if ((B3(s + AGE) & 0x7F) < 5) {     /* 0xC6DC: does it reach someone now? */
        t = RECS + (u8)(s - SHOTS) / NEXT;
        t->who |= 0x80;
        meets(s);
        if (t->who != NONE)
            t->who &= 0x7F;
        if (seen_far < 0x15) {
            noise_b = 8;
            lands(s);
            B3(s + AGE) = 5;
            put(from, dir & 2 ? word(to) + 12 : word(to) - 12);
        }
    }
    put(to, dir & 2 ? word(from) - 0x80 : word(from) + 0x80);
    shows(s);
    if (B3(s) == NONE)
        return;
    if (word(s + FROM + 8) == word(s + TO + 8)) {
        B3(s) = NONE;
        return;
    }
    v = B3(s + AGE) & 0x7F;
    if (v < 5) {
        p = 0xC558 + 10 * (u16)dir;
        for (v = 0; v < 10; v += 2)
            put(s + FROM + v, word(s + FROM + v) + word(p + v));
    } else {
        at_x = word(s + FROM);
        at_y = word(s + FROM + 2);
        at_h = word(s + FROM + 4);
        v = B1(plan_at());
        put(s + FROM + 4, v < 0x1F ? v << 3 : 0);
    }
    v = B3(s + AGE) & 15;
    if (v == 15)                        /* it was stuck for eleven passes */
        B3(s) = NONE;
    B3(s + AGE) = (v == 4 ? 4 : (v + 1) & 15) | 0x80;
}

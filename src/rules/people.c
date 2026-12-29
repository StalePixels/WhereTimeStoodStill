/* Who is near the window has a record. travel.c has the others. */
#include "rules.h"

#define PEOPLE  46
#define PERSON(n) (0xEB05 + ((u16)(n) << 3))    /* who, does, map, x, y, height, path, step */


/* --- into the records and out of them ------------------------------------------------------------- */

void person_leaves(rec_t *t)                    /* 0xDE58 */
{
    u16 p = PERSON(t->who & 0x7F);
    u8 v = t->does;

    if (v == NONE)
        return;
    t->flags = 0;
    v &= ~FIXED;
    B3(p + 1) = (v & 0x3F) == DOES_FOLLOW && t->who >= 4 ? 0 : v;
    B3(p + 2) = t->map;
    B3(p + 3) = t->x >> 2;
    B3(p + 4) = t->y >> 2;
    v = t->does;
    t->does = NONE;
    if ((t->who & 0x3F) < 4 && v) {
        B3(p + 6) = 0;
        return;
    }
    B3(p + 6) = t->to_x;
    B3(p + 7) = t->to_y;
}

void people_leave(void)
{
    rec_t *t = RECS;
    u8 x = less(L96(0x9633), 13), y = less(L96(0x9634), 13), n, v;

    for (n = 8; n; --n, ++t) {
        if (t->does == NONE)
            continue;
        if (t->map == map_now) {
            v = (t->sy + 4) >> 3;
            if (y < v && more(y, 0x2C) >= v) {
                v = (t->sx + 4) >> 3;
                if (x < v && more(x, 0x36) >= v)
                    continue;
            }
        }
        person_leaves(t);
    }
}

static u8 kind_of(u8 who)
{
    static const u8 last[7] = { 0x10, 0x14, 0x18, 0x1C, 0x20, 0x28, 0x2D };
    u8 i;

    if (who < 4)
        return who;
    for (i = 0; i < 7; ++i)
        if (who < last[i])
            break;
    return 4 + i;
}

/* Someone comes to at_x, at_y, at_h. 1: there is no place for him. */
u8 person_comes(u16 p)                          /* 0xDD1C */
{
    rec_t *t = RECS;
    u8 who = B3(p) & 0x3F, does = B3(p + 1), n = 8, g;
    u16 k;

    if (does & 0x80)
        return 1;
    if (who != leader) {
        ++t;
        --n;
    }
    for (; n; --n, ++t)
        if (t->does == NONE)
            break;
    if (!n)
        return 1;
    t->who = who;
    t->does = NEW;
    if (bumps(t) || wall_there(t)) {
        t->does = NONE;
        return 1;
    }
    g = B1(plan_at());
    if (g >= 0x77 && g != 0x7D && g != 0x7B && (who & 0xFC) != 0x14 && !(g == 0x7C && who >= 16)) {
        t->does = NONE;
        return 1;
    }
    if (who < 7 && does < 7)
        does = who < 4 ? DOES_FOLLOW : B3(0xF012);
    B3(p + 1) |= 0x80;
    t->does = does & 0x3F;
    t->x = at_x;
    t->y = at_y;
    t->h = at_h;
    t->map = map_now;
    k = 0xEAC8 + 5 * kind_of(who);
    t->bank = B3(k);
    t->pics = W3(k + 1);
    t->moves = W3(k + 3);
    place((u8 *)&t->x);
    t->to_x = B3(p + 6);
    t->to_y = B3(p + 7);
    t->wait = 0;
    t->foe = NONE;
    t->want = NEW;
    t->face = 2;
    t->pic = 0;
    t->step = NEW;
    if (who == 45) {
        t->does = FIXED;
        t->face = 0;
    } else if ((who & 0xFC) == 0x14) {
        noise_c = 10;
    }
    return 0;
}

/* at_x and at_y from a place in units of 4, and the ground there. */
u8 spot_ground(u16 p)                           /* 0xDCA0 */
{
    at_x = (u16)B3(p) << 2;
    at_y = (u16)B3(p + 1) << 2;
    return B1(plan_at());
}

void people_come(void)
{
    u8 x = less(L96(0x9633), 8), y = less(L96(0x9634), 8), n, v;
    u16 p = PERSON(0), w;

    for (n = PEOPLE; n; --n, p += 8) {
        v = B3(p + 1);
        if (v & 0x80 || (v & 0x1F) == DOES_STAND || B3(p + 2) != map_now)
            continue;
        v = B3(p + 4) - B3(p + 3) + 0x80;
        if (x >= v || more(x, 0x2C) < v)
            continue;
        v = spot_ground(p + 3);
        if (v > 0x3F)
            v = 0;
        v = (v << 1) + B3(p + 5);
        at_h = (u16)v << 2;
        w = (u16)v + B3(p + 3) + B3(p + 4);
        v = 0xC0 - (u8)(w >> 1);
        if (y >= v || more(y, 0x22) < v)
            continue;
        person_comes(p);
    }
    things_mark();
}

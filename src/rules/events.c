/* What happens at the end of a movement, the bridge of rope, and the end of the game. */
#include <string.h>
#include "rules.h"

#define LOWH(t) (*(u8 *)&(t)->h)

/* --- things on the ground --------------------------------------------------------------------------- */

/* --- events -------------------------------------------------------------------------------------------- */

void rolls_again(rec_t *t)              /* 0xF0A3 */
{
    u16 p = 0xEB05 + ((u16)(t->who & 0x7F) << 3), s;
    u8 v = B3(p) & 0x3F;

    if (v >= 0x18)
        v -= 8;
    s = 0xEC75 + 3 * (u8)(v - 4);
    B3(p + 1) = 0;
    B3(p + 2) = B3(s);
    B3(p + 3) = B3(s + 1);
    B3(p + 4) = B3(s + 2);
    B3(p + 5) = 0;
    B3(p + 7) = 0;
    t->does = NONE;
}

/* He has someone in his mouth, or in his claws. */
rec_t *grabs(rec_t *t)                  /* 0xF31D */
{
    rec_t *o = rec_of(t->foe);

    say(14, o->who);
    o->does |= FIXED;
    o->want = NEW;
    memcpy(&o->x, &t->x, 6);
    return o;
}

/* Where the victim hangs, for each direction. */
void hangs(rec_t *t, rec_t *o, u16 table)       /* 0xF2BE */
{
    table += (t->face & 3) << 1;
    o->x += (s8)B3(table);
    o->y += (s8)B3(table + 1);
    place((u8 *)&o->x);
}

static void pulled_down(rec_t *t)       /* 0xF2F5: by the snake */
{
    rec_t *o;
    u8 v;

    if (t->foe == NONE)
        return;
    o = grabs(t);
    v = DEPTH(t->who & 0x7F) + 3;
    DEPTH(t->who & 0x7F) = v < 12 ? v : 12;
    DEPTH(o->who) += 3;
}

static void carried_off(rec_t *t)       /* 0xF26E: by the one that flies */
{
    rec_t *o = rec_of(t->foe);

    if (o->who == leader) {
        idle = 0;
        L8D(0x8D16) = t->face & 3;
    }
    grabs(t);
    if (LOWH(t) > 0xC0) {
        noise_c = 11;
        t->want = (t->face & 3) + 1;
        L8D(0x8D16) = NONE;
        return;
    }
    hangs(t, o, 0xF024);
    o->want = NEW | 11;
    o->does = DEAD | FIXED;
}

static void snores(rec_t *t)            /* 0xE8D7 */
{
    u8 v = pass_low, n = v >> 4 & 3;

    if (v & 15)
        return;
    if (!n)
        B3(0xED5E) = 0;
    if ((t->who & 0x3F) != n)
        return;
    thing_drop(0xED5E, t);
    --B3(0xED63);
    if (n == 1) {
        B3(0xED62) += 3;
        return;
    }
    --B3(0xED63);
    if (n != 3)
        --B3(0xED63);
}

static void drops_all(rec_t *t)         /* 0xFAC0 */
{
    u16 p = 0xECD9;
    u8 n;

    if (t->who >= 4)
        return;
    for (n = 17; n; --n, p += 7)
        if (B3(p) == (t->who | 0x20))
            thing_drop(p, t);
}

void event(rec_t *t, u8 kind)           /* 0x9052 */
{
    switch (kind) {
    case 1:
        shot_starts(t);
        break;
    case 2:
        if (t->who >= 4) {
            t->want = NEW | 10;
            t->does |= FIXED;
        }
        break;
    case 3:
        rolls_again(t);
        break;
    case 4:
        pulled_down(t);
        break;
    case 6:
        carried_off(t);
        break;
    case 7:
        t->want = 0;
        break;
    case 8:
        snores(t);
        break;
    case 9:
        drops_all(t);
        break;
    }
}

/* --- the bridge of rope --------------------------------------------------------------------------------- */

#define rope_state  B3(0xFA9C)          /* 3: number 3 hangs on it */
#define rope_him    B3(0xFA9D)          /* his record */
#define rope_helper B3(0xFA9F)          /* the record of the one who holds it */
#define rope_pull   L8D(0x8D12)

static void rope_moves(void)            /* 0xE68D */
{
    if ((B3(0xED4F) & 0x1F) != 0x11)
        return;
    if (++B3(0xED55) < 0x48)
        return;
    B3(0xED4F) = 0x12;
    B3(0xED54) = 0x6F;
    B3(0xED55) = 0x30;
    B3(0xED51) = B3(0xED52) = NONE;
}

void rope_breaks(rec_t *t)              /* 0xE609 */
{
    u8 c;

    rope_state = 3;
    if ((t->does & 0x3F) == DOES_ROPE_SWING)
        return;
    rope_him = low_of(t);
    B3(0xFA9E) = 0x83;
    t->does = DOES_STAND;
    if (rope_turns == NONE) {
        t->want = NEW;
        t->face = (t->face & 3) + FALLS;
        noise_b = 4;
        return;
    }
    if (!rope_turns) {
        noise_a = 5;
        at_h = 0xFFE8;
        say(14, 3);
        t->want = NEW;
        B3(0xED50) = 14;
        B3(0xED51) = at_x >> 2;
        B3(0xED52) = at_y >> 2;
        B3(0xED53) = 0;
        thing_cell(0xED50);
    }
    ++rope_turns;
    c = (rope_turns & 3) + 2;
    if (t->face & 2)
        c += 4;
    if (t->face & 1)
        c |= 0x80;
    at_pic = c;
    rope_moves();
    if (rope_turns == 0xC0)
        say(15, 3);
}

static void walks_free(rec_t *t)        /* 0xE5A8 */
{
    if (t->does != NONE)
        t->does = DOES_FOLLOW;
    t->face &= 3;
    t->want = NEW;
}

static u8 at_the_rope(rec_t *t)
{
    at_x = t->x;
    at_y = t->y;
    return B1(plan_at());
}

static void rope_wants(rec_t *t, u8 v)
{
    if (t->want != v)
        t->want = v | NEW;
}

void does_rope(rec_t *t)
{
    rec_t *him, *o;
    u8 v, w;

    switch (t->does & 15) {
    case DOES_ROPE_GO:                  /* 0xE4C2 */
        if (rope_state != 3) {
            walks_free(rec_of(rope_helper));
            return;
        }
        rope_him = 0;
        if (!(him = rec_find(3))) {
            walks_free(rec_of(rope_helper));
            return;
        }
        rope_him = low_of(him);
        v = at_the_rope(t);
        if (v != 0x75 && v != 0x76) {
            t->does = DOES_FOLLOW;
            say(16, t->who);
            return;
        }
        v = him->x >> 2;
        if (B3(0xDB08) != v) {
            rope_wants(t, B3(0xDB08) < v ? 1 : 3);
            return;
        }
        t->face = B3(0xDB09) >= (u8)(him->y >> 2) ? 0x17 : 0x15;
        t->does = DOES_ROPE_HOLD;
        him->does = DOES_ROPE_SWING;
        return;
    case DOES_ROPE_HOLD:                /* 0xE535 */
        rope_pull = NONE;
        him = rec_find(3);
        if (!him) {
            walks_free(rec_of(rope_helper));
            return;
        }
        v = 3;
        w = 0;
        if (rope_turns != NONE) {
            v = 1;
            w = 0x80;
            if (LOWH(rec_of(rope_him)) < 0xB0) {
                v = 3;
                rope_turns = NONE;
            }
        }
        v = (him->want + v) & 3;
        rope_wants(t, (v ? v : 4) | w);
        return;
    default:                            /* 0xE576 */
        rope_moves();
        if (at_the_rope(t) != 0x75) {
            score_at(0x8D06, 10);
            rope_pull = 0;
            rope_turns = NONE;
            rope_state = NONE;
            walks_free(t);
            walks_free(rec_of(rope_helper));
            return;
        }
        o = rec_of(rope_helper);
        if (rope_turns == NONE) {
            t->face = o->face ^ 2;
            if (t->h & 0x8000) {
                t->h += 4;
                if (t->h < 4)
                    t->h = 0;
            } else {
                rope_wants(t, o->want);
            }
            return;
        }
        v = LOWH(t);
        if (v & 0x80) {
            v -= 4;
            if (v >= 0xA8)
                LOWH(t) = v;
        }
        t->face = (t->face + 1) & 3;
    }
}

/* --- water, and the end ---------------------------------------------------------------------------------- */

/* The one who swam is out of the food that he had. 1: he is stopped. */
void swims_ashore(rec_t *t)             /* 0xFA02 */
{
    t->does = DOES_FOLLOW;
    t->want = NEW | 10;
    B3(0xF61B) = 0x47;
    B3(0xF62F) = 0xFF;
    menu_changed = 1;
}

/* The leader is on the way out. Each of the four who is there adds a number for the time. */
void game_won(void)                     /* 0xE910 */
{
    rec_t *t;
    u8 v, i, f;

    if (ended)
        return;
    ended = NONE;
    RECS->does &= ~NEW;
    v = 10 * L8D(0x8D05) + L8D(0x8D06);
    if (v < 60)
        v = 60;
    v = (u8)(100 - v) >> 2 & 31;
    for (i = 0; i < 4; ++i) {
        f = fate(i, &t);
        B3(0xE4BE + i) = !f ? 0 : f == 1 ? t->does : f == 2 ? B3(0xEB06 + 8 * i) & 0x3F : (B3(0xEB06 + 8 * i) & 0x3F) | 1;
        if (!f)
            score_at(0x8D06, v);
    }
    menu_state = 0x0A;
    B3(0xC89C) = 0x09;
    B3(0xC89D) = 0x04;
    B3(0xC899) = 0x03;
    B3(0xC89A) = 0x01;
    RECS->does |= NEW;
}

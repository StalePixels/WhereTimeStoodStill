/* What everyone wants to do. */
#include "rules.h"

#define MINE    0xDB08                  /* x, y, height of the one who thinks, in units of 4 */
#define HIS     0xDB05                  /* and of the leader */
#define HATES   0xEFED                  /* who >> 2: 1 animals go for them, 2 they are after the four, 4, 8 */

static u8 ahead;                        /* 0xF00D: the direction of what he saw */
static void units(const u8 *xyh, u16 to)        /* 0xDEC4 */
{
    u8 i;

    for (i = 3; i; --i, xyh += 2)
        B3(to++) = (xyh[0] | xyh[1] << 8) >> 2;
}

static void wants(rec_t *t, u8 v)       /* 0xDF7E */
{
    if (t->want != v)
        t->want = v | NEW;
}

/* --- sight --------------------------------------------------------------------------------------- */

static u8 apart8(u16 a, u16 b)          /* only the low byte counts */
{
    u16 d = a - b;

    return a < b ? -(u8)d : (u8)d;
}

void look_people(u16 along, u16 across, u16 h, u8 odd, u8 less, u8 wide)
{
    rec_t *o = RECS;
    u8 n, d;
    u16 v;

    seen_far = NONE;
    for (n = 8; n; --n, ++o) {
        if ((o->does & 15) >= 8 || o->who & 0x80)
            continue;
        if (apart8(odd ? o->x : o->y, across) >= wide)
            continue;
        v = odd ? o->y : o->x;
        if (less) {
            if (v >= along)
                continue;
            d = -(u8)(v - along);
        } else {
            if (v < along)
                continue;
            d = v - along;
        }
        if (apart8(h, o->h) >= 0x1B || seen_far < d)
            continue;
        seen_far = d;
        seen_wall = 0;
        seen = o;
    }
}

void look_walls(u8 along, u8 across, u8 odd, u8 less)
{
    u16 w = 0xC000;
    u8 n, d;

    for (n = walls; n; --n, w += 4) {
        d = odd ? 0 : 2;
        if (across < B3(w + d) || across >= B3(w + d + 1))
            continue;
        d = 2 - d;
        if (less) {
            if (along < B3(w + d + 1))
                continue;
            d = along - B3(w + d + 1);
        } else {
            if (along >= B3(w + d))
                continue;
            d = B3(w + d) - along;
        }
        if (d >= 0x40 || seen_far < (u8)(d << 2))
            continue;
        seen_far = d << 2;
        seen_wall = NONE;
        seen_at = w;
    }
}

/* Looks in up to n directions. 1: there is someone whom he hates. */
static u8 sees(rec_t *t, u8 n)          /* 0xF341 */
{
    u8 c = 1, odd, less, mine, r;
    u16 h = (t->who & 0x3C) == 0x14 ? 0 : t->h;

    ahead = t->face & 3;
    for (;;) {
        odd = ahead & 1;
        less = ahead >> 1;
        if (odd)
            look_people(t->y, t->x, h, 1, less, 4);
        else {
            look_people(t->x, t->y, h, 0, less, 4);
            if (seen_far == NONE) {
                /* the original then looks from a place that it reads from the leader's aim */
                look_people(L83(0x8304) | L83(0x8305) << 8, RECS->to_x | RECS->to_y << 8, h, 1, 0, 4);
                if (seen_far != NONE)
                    look_walls((L83(0x8304) | L83(0x8305) << 8) >> 2, (RECS->to_x | RECS->to_y << 8) >> 2, 1, 0);
                goto judge;
            }
        }
        if (seen_far != NONE) {
            if (odd)
                look_walls(t->y >> 2, t->x >> 2, 1, less);
            else
                look_walls(t->x >> 2, t->y >> 2, 0, less);
        }
judge:
        if (seen_far != NONE && seen_wall != NONE) {
            mine = t->who & 0x3C;
            r = B3(HATES + ((seen->who & 0x3C) >> 2)) & (!mine ? 4 : mine >= 8 ? 1 : 8);
            if (r)
                return 1;
        }
        if (!--n)
            return 0;
        c ^= 3;
        ahead ^= c;
    }
}

/* --- what he does about it ------------------------------------------------------------------------- */

static u8 at_once(rec_t *t, u8 v)       /* 0xF50F */
{
    t->wait = 2;
    if (t->want != v)
        t->want = v | NEW;
    return v;
}

static u8 hunts(rec_t *t)               /* 0xF232 */
{
    u8 x = seen->x >> 2, y = seen->y >> 2;

    if ((u8)(B3(MINE) - x + 2) < 5 && (u8)(B3(MINE + 1) - y + 2) < 5) {
        t->foe = (u8)((u8 *)seen - (u8 *)RECS);
        seen->foe = 12;
        return at_once(t, 5);
    }
    return at_once(t, (ahead & 3) + 6);
}

static void shoots(rec_t *t)            /* 0xF4E9 */
{
    if (!((ahead ^ 2 ^ seen->face) & 3) && (t->who & 0x3F) < 4)
        return;
    at_once(t, (t->face & 3) == ahead ? 5 : ahead + 1);
}

/* He has it in his mouth. */
static void shakes(rec_t *t)            /* 0xF18A */
{
    rec_t *o = grabs(t);

    hangs(t, o, (t->who & 0x3F) >= 0x1C ? 0xF014 : 0xF01C);
    if (o->who == leader)
        L8D(0x8D17) = t->face;
    if (--o->foe)
        return;
    o->does = DEAD | FIXED;
    o->want = NEW | 11;
    t->foe = NONE;
    L8D(0x8D17) = NONE;
    place((u8 *)&o->x);
}

static void fights(rec_t *t)            /* 0xF116 */
{
    u8 who = t->who, v = 0;

    if (t->does >= 8 || who >= 40)
        return;
    t->who |= 0x80;
    if (who >= 0x18) {
        if (!(t->step & 1)) {
            if (who < 0x1C)
                noise_a = 15;
            else if (who < 0x20 && !(pass_low & 3))
                noise_a = 5;
        }
        if (t->foe != NONE) {
            t->who = who;
            shakes(t);
            return;
        }
        if (sees(t, 4))
            hunts(t);
        t->who = who;
        if ((t->want & 0x7F) == 5)
            t->want = (ahead & 3) + 1;
        return;
    }
    if (who >= 0x14) {
        if (t->want == 5) {
            t->who = who;
            t->wait = 5;
            return;
        }
        if (sees(t, 1))
            v = hunts(t);
        if (v == 5)
            noise_c = 11;
        t->who = who;
        if ((u8)t->h < 0x20)
            *(u8 *)&t->h = 0x20;
        return;
    }
    if (who >= 0x10) {
        if ((t->want & 0x7F) != 5)
            LA0(0xA03F + who) = 0;
        if (sees(t, 4))
            v = hunts(t);
        t->who = who;
        if (v >= 6 && !(pass_low & 7))
            noise_b = 0x12;
        return;
    }
    if (t->does >= 2) {
        v = (u8)((u8 *)t - (u8 *)RECS) >> 1;
        if ((who >= 4 || B3(0xD5C7 + 8 * who)) && B3(0xC100 + v + (v >> 1)) == NONE && sees(t, 4))
            shoots(t);
    }
    t->who = who;
}

/* --- where he goes ------------------------------------------------------------------------------------ */

static u8 axis(u16 v, u8 to, u8 low_, u8 high)  /* 0xE14C */
{
    s16 d = v - ((u16)to << 2);

    if (d < 0)
        return d >= -2 ? 0 : low_;
    return d < 3 ? 0 : high;
}

/* The way to a place: 0 he is there, else 1 to 4. */
static u8 way_to(rec_t *t, u8 x, u8 y)  /* 0xE115 */
{
    u8 r;

    if (t->flags & F_TURN) {
        r = axis(t->y, y, 2, 4);
        if (r)
            return r;
        t->flags &= ~F_TURN;
        return axis(t->x, x, 1, 3);
    }
    r = axis(t->x, x, 1, 3);
    if (r)
        return r;
    t->flags |= F_TURN;
    return axis(t->y, y, 2, 4);
}

static void next_place(rec_t *t)
{
    if (t->to_x & 0x80)
        --t->to_y;
    else
        ++t->to_y;
}

static void does_path(rec_t *t)
{
    u8 v = 0;

    if (t->to_x) {
        if (path_aim(t->to_x, t->to_y)) {
            if (t->who < 40) {
                t->to_x ^= 0x80;
                next_place(t);
                return;
            }
            rolls_again(t);             /* a rock begins again at its top */
            return;
        }
        v = way_to(t, aim[1], aim[2]);
        if (!v)
            next_place(t);
    }
    wants(t, v);
}

static void does_circle(rec_t *t)
{
    u8 x = B3(HIS), y = B3(HIS + 1), v;
    u16 s;

    if (t->who == leader) {
        x = B3(0xF00B);
        y = B3(0xF00C);
    }
    s = 0xEFFB + ((u8)((pass_low >> 4) + t->who) & 7) * 2;
    v = way_to(t, x + B3(s), y + B3(s + 1));
    t->want = v ? v + 5 : 0;
}

/* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn. So each array
 * here has a pointer, and the code uses that. The plain form is the array alone. */
static const s8 by_all[4] = { 1, -1, 64, -64 };
static const s8 *by = by_all;

/* The nearest ground of this height, from where the leader stands along the axes. */
static u8 ground_find(u8 height, s8 *dx, s8 *dy)        /* 0x95C0 */
{
    u16 p;
    u8 i, k;

    for (i = 0; i < 4; ++i) {
        p = leader_plan;
        for (k = 0; k < 8; ++k) {
            if (B1(p) == height) {
                *dx = *dy = 0;
                *(i < 2 ? dy : dx) = i & 1 ? -k : k;
                return 1;
            }
            if (i < 2)
                p = (p & 0xFF00) | (u8)(p + by[i]);
            else
                p += by[i];
        }
    }
    return 0;
}

static void walks_after(rec_t *t, u8 x, u8 y)
{
    u8 v = way_to(t, x, y);

    if ((RECS->face & 0xFC) == LOW && v)
        v += 5;
    wants(t, v);
}

static void does_follow(rec_t *t)
{
    u8 v, who = t->who & 0x3F, sleeps;
    s8 dx, dy;

    if (leader_ground != 0x7B) {
        v = B3(MINE + 2) - B3(HIS + 2);
        if ((u8)(v + 1) >= 3
            && ground_find((B3(MINE + 2) >> 1) + (v & 0x80 ? 1 : -1), &dx, &dy)) {
            walks_after(t, B3(HIS) + (dx << 2), B3(HIS + 1) + (dy << 2));
            return;
        }
        if ((u8)(B3(HIS) - B3(MINE) + 5) < 11 && (u8)(B3(HIS + 1) - B3(MINE + 1) + 5) < 11 && who < 4) {
            sleeps = (RECS->face & 0xFC) == WET;
            if (!sleeps) {
                B3(0xED5E) = 0;
                if (!(chance() & 7)) {
                    t->want = 0;
                    return;
                }
            } else if ((t->face & 0xFC) != WET) {
                t->want = chance() & 7 ? 0 : 10;
                return;
            } else if ((LBF(0xBF2E) & 0x1F) == 5) {      /* at night they wake up in turn */
                if (t->want != 10)
                    t->want = chance() & (0x7F >> (who - 1) << (4 - who) | (1 << (4 - who)) - 1) ? 0 : 10;
                return;
            } else {
                B3(0xED5E) = 0;
                if (!(chance() & 15))
                    t->want = 0;
                return;
            }
        }
    }
    walks_after(t, B3(HIS), B3(HIS + 1));
}

/* The things: map and flags, x, y, height, column, row, one more. */
#define THING(n) (0xECD9 + 7 * (u16)(n))

static void does_fetch(rec_t *t)
{
    u16 p = THING(t->way), slot;
    u8 v = B3(p);

    if (!(v & 0x80)) {
        t->does = DOES_FOLLOW;
        wants(t, 0);
        return;
    }
    if ((u8)(B3(MINE) - B3(p + 1) + 2) >= 5 || (u8)(B3(MINE + 1) - B3(p + 2) + 2) >= 5) {
        v = way_to(t, B3(p + 1), B3(p + 2));
        if (v) {
            wants(t, v);
            return;
        }
    }
    t->does = (t->who & 0x7F) < 4 ? DOES_FOLLOW : DOES_PATH;
    t->want = NEW;
    B3(p) = (t->who & 7) | 0x20;
    v = B3(0xC898) & 3;
    if (v) {
        B3(0xC898) = v & 2;
        slot = bag_free(B3(0xD0B0) & 0x7F);
        if (slot) {
            B3(slot) = t->way;
            B3(p) = 0x24;
        }
    }
}

/* zsdcc turns the switch into a table and warns that it changed the flow (110). */
#pragma save
#pragma disable_warning 110
static void thinks(rec_t *t)            /* 0xDF24 */
{
    if (t->wait & 15) {
        --t->wait;
        if (t->wait)
            return;
    }
    if (t->does == NONE)
        return;
    switch (t->does & 15) {
    case DOES_PATH:
        does_path(t);
        break;
    case DOES_FOLLOW:
        does_follow(t);
        break;
    case DOES_CIRCLE:
        does_circle(t);
        break;
    case DOES_FETCH:
        does_fetch(t);
        break;
    case DOES_ROPE_GO:
    case DOES_ROPE_SWING:
    case DOES_ROPE_HOLD:
        does_rope(t);
        break;
    case DOES_GO:
        wants(t, t->way);
        break;
    case DEAD:
        t->does = DEAD | FIXED;
        wants(t, 11);
        break;
    default:
        wants(t, 0);
    }
}
#pragma restore

/* Who of them are after whom. */
static void hates(void)                 /* 0xF02C */
{
    rec_t *t = RECS + 1;
    u8 n, all = 1, some = B3(0xF012);

    for (n = 7; n; --n, ++t)
        if (!(t->does & FIXED) && B3(HATES + (t->who >> 2)) & 2)
            break;
    if (n) {
        B3(0xED5E) = 0;
        all = some = 2;
        B3(0xF013) = 2;
    } else {
        if (B3(0xF013) == 1)
            return;
        B3(0xF013) = 1;
    }
    for (n = 8, t = RECS; n; --n, ++t) {
        if ((t->who & 0x3C) >= 0x1C || ((t->who & 0x3C) >= 0x10 && (t->who & 0x3C) < 0x18) || t->does >= 3)
            continue;
        t->does = t->who >= 4 && t->who < 8 ? some : all;
    }
}

void think_all(void)
{
    rec_t *t = RECS;
    u8 n;

    here = map_now;
    hates();
    units((const u8 *)&t->x, HIS);
    if ((t->does & 15) < (idle == NONE ? 2 : 3))
        ++t;
    for (n = t == RECS ? 8 : 7; n; --n, ++t) {
        if (t->does & FIXED)
            continue;
        units((const u8 *)&t->x, MINE);
        fights(t);
        thinks(t);
        feels(t);
    }
}

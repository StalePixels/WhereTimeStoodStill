/* How everyone moves: a step of his movement, and what is at the place where it leads. */
#include "rules.h"

/* Movements in bank 1. A head: steps, face before, face after, what happens at the end.
 * A step: x, y, height, picture. */
#define TURNS 0xE2F2                    /* face * 12 + want: number of a movement. 0x80: backwards */

/* --- what stops him: every one of these returns 1 ---------------------------------------------- */

static u8 stopped(rec_t *t)
{
    t->flags |= F_BLOCKED;
    if ((t->does & 0x7F) < 5)
        t->wait = (t->wait & 0xF0) | 5;
    return 1;
}

static u8 turns(rec_t *t, u8 by)
{
    if (t->does & FIXED)
        return 1;
    t->want = (((t->face + by) & 3) + 1) | NEW;
    return stopped(t);
}

static u8 turns_back(rec_t *t)
{
    t->flags ^= F_TURN;
    return turns(t, 2);
}

/* --- walls: low and high x, low and high y, in units of 4 ---------------------------------------- */

static u8 apart(u8 a, u8 b)
{
    return a < b ? b - a : a - b;
}

u8 wall_there(rec_t *t)
{
    u8 x = at_x >> 2, y = at_y >> 2, n, v;
    u16 w = 0xC000;

    if (t->who >= 40)
        return 0;
    for (n = walls; n; --n, w += 4) {
        if (B3(w) > x || (B3(w) != x && B3(w + 1) < x))
            continue;
        if (B3(w + 2) > y || (B3(w + 2) != y && B3(w + 3) < y))
            continue;
        if (t->face & 1) {
            v = 1;
        } else {
            v = 2;
            x = y;
            w += 2;
        }
        if (apart(x, B3(w + 1)) >= apart(x, B3(w)))
            v += 2;
        t->want = v | NEW;
        return stopped(t);
    }
    return 0;
}

/* --- other people ---------------------------------------------------------------------------------- */

static u8 near4(u16 a, u16 b)
{
    a = a + 4 - b;
    return a <= 8;
}

u8 bumps(rec_t *t)
{
    rec_t *o = RECS;
    u8 n, v;

    if (t->who >= 16 || t->does & FIXED)
        return 0;
    for (n = 8; n; --n, ++o) {
        if (o->does & NEW || (o->who >= 16 && o->who < 24))
            continue;
        if (!near4(o->x, at_x) || !near4(o->y, at_y))
            continue;
        if (o->who >= 40) {
            if (o->who == 45)
                return 0;
            if (o->want && t->who < 4) {        /* a rock that rolls */
                t->does = DEAD | FIXED;
                t->want = NEW | 11;
                return 1;
            }
        }
        v = o->want;
        if (v != 5 && v & 0x7F && o->face < 8 && ((o->face & 3) ^ 2) != t->face) {
            t->want = NEW;
            return stopped(t);
        }
        return turns(t, 3);
    }
    t->flags &= ~F_BLOCKED;
    return 0;
}

/* --- the ground --------------------------------------------------------------------------------------- */

static u8 falls(rec_t *t)               /* 0x91B8 */
{
    if (t->who == leader && !(at_h & 0x8000))
        way_now = 0x10;
    t->does |= FIXED;
    t->face = (t->face & 3) + FALLS;
    t->want = NEW | 1;
    return 0;
}

static u8 rises(rec_t *t)               /* 0x9396 */
{
    if ((t->face & 0xFC) == DEEP)
        t->face &= ~DEEP;
    return 0;
}

static u8 climbs(rec_t *t, u8 face)     /* 0x9352 */
{
    if (!(at_h & 0xFF))
        return turns_back(t);
    if (t->who != leader && t->who <= 39)
        return turns_back(t);
    t->flags |= F_BLOCKED;
    if ((t->face & 3) != face)
        return 1;
    t->flags &= ~F_BLOCKED;
    t->face = face + FALLS;
    t->want = NEW | 3;
    t->does |= FIXED;
    return 0;
}

static u8 special(rec_t *t, u8 kind, u8 *deep)
{
    u8 v;

    switch (kind) {
    case 0x72:                          /* a ledge. Past its end it is a slope */
        if (at_x <= 0x210 && at_x > 0x208) {
            *deep = 0;
            return rises(t);
        }
        /* fall through */
    case 0x7E:                          /* deep water */
        if ((t->does & 0x1F) == DOES_GO) {
            swims_ashore(t);
            return stopped(t);
        }
        if (t->who != leader)
            return turns_back(t);
        t->does &= ~FIXED;
        if ((at_h & 0xFF) >= 0x10)
            return falls(t);
        t->face = (t->face & 3) + DEEP;
        *deep = (pass_low & 1) + 0x14;
        idle = 0;
        return 0;
    case 0x73:                          /* the way to the end */
        if (t->who != leader)
            return turns_back(t);
        game_won();
        L83(0x830C) = 0;
        return 0;
    case 0x74:                          /* only for animals */
        if (t->who < 40)
            return turns_back(t);
        at_h = 0xA0;
        return 0;
    case 0x75:                          /* the bridge of rope */
        if (t->who == 3) {
            rope_breaks(t);
            return 0;
        }
        /* fall through */
    case 0x76:
        if (leader_ground != 0x75 && leader_ground != 0x76)
            return 0;
        if (t->who == leader || (t->does & 0x7F) >= 4)
            return 0;
        v = L83(0x830C) & 0x7F;
        if (!v)
            return 0;
        if (v >= 5)
            v -= 5;
        t->want = v;
        t->wait = 3;
        return 0;
    case 0x7F:                          /* over the edge */
        v = L8D(0x8D0C);
        if (v & 0x80 && (v & 0x7F) == t->who) {
            t->does = DOES_STAND | FIXED;
            *deep = 0;
        } else if (t->who == leader) {
            t->does = DOES_STAND | FIXED;
            *deep = 0;
        } else if (t->who <= 39) {
            return turns_back(t);
        }
        t->want = NEW;
        t->face = (t->face & 3) + FALLS;
        noise_b = 4;
        return 0;
    case 0x77:                          /* a slope that one slides down */
        if (!(at_h & 0xFF))
            return turns_back(t);
        if (t->who != leader && t->who <= 27)
            return turns_back(t);
        t->flags |= F_BLOCKED;
        v = t->face & 3;
        if (v < 2)
            return 1;
        t->flags &= ~F_BLOCKED;
        t->face = v + FALLS;
        t->want = NEW | 4;
        t->does |= FIXED;
        return 0;
    case 0x78:
        return climbs(t, 3);
    case 0x79:
        return climbs(t, 2);
    case 0x7A:
        if (t->who & 0x3C)
            return turns_back(t);
        return 0;
    case 0x7C:                          /* a side that he falls down */
        if (t->who != leader && !(t->does & FIXED))
            return turns_back(t);
        rises(t);
        t->does |= FIXED;
        if (t->want != 11)
            t->want = NEW;
        ++*deep;
        return 0;
    case 0x7D:
        at_h = 0;
        return 0;
    default:                            /* 0x7B: swamp */
        if (menu_state)
            return 0;
        if (!(t->does & FIXED)) {
            if (*deep >= 16) {
                t->does |= FIXED;
                t->want = NEW;
            }
            if (t->want & 0x3F) {
                if (*deep)
                    --*deep;
                return 0;
            }
        }
        ++*deep;
        return 0;
    }
}

/* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn. So each array
 * here has a pointer, and the code uses that. The plain form is the array alone. */
static const s8 beside_all[4] = { -1, -64, 1, 64 };
static const s8 *beside = beside_all;

static u8 ground(rec_t *t)              /* 0x9104 */
{
    u16 p = plan_at();
    u8 g = B1(p), *deep, i, v, feet;

    if (t->who == 45)
        return 0;
    if ((t->who & 0x3C) == 16)
        return !g || g == 0x7B ? turns_back(t) : 0;
    if ((t->who & 0x3C) == 20)
        return 0;
    if (t->who == leader) {
        leader_plan = p;
        leader_ground = g;
    }
    deep = &DEPTH(t->who);
    if (g >= 0x72) {
        if ((g == 0x7C || g == 0x7B) && (at_h & 0xFF) >= 8)
            return falls(t);
        return special(t, g, deep);
    }
    *deep = 0;
    rises(t);
    feet = (at_h >> 3) & 0x3F;
    v = feet - g;
    if (feet < g) {
        if ((u8)-v >= 2 && t->who < 40)
            return turns_back(t);
    } else if (v >= 2 && v < 0x80) {
        if (v >= 7 && !(t->who > 39)) {
            if (t->who != leader && !(t->does & FIXED))
                return turns_back(t);
            t->does = DEAD;
            noise_b = 4;
        }
        return falls(t);
    }
    if (t->does & FIXED) {
        if ((t->does & 0x1F) == DEAD) {
            t->want = 11;
        } else {
            t->does &= ~FIXED;
            t->face &= 3;
            t->want = NEW;
        }
    }
    /* the ground rises to a place beside this one that is 1 higher */
    v = 0;
    for (i = 0; i < 4; ++i)
        if (B1(p + beside[i]) == g + 1) {
            if (t->who == (leader & 0x7F))
                way_now = i + 1;
            v = i & 1 ? (u8)at_x + plan_x : (u8)at_y + plan_y;
            v >>= 1;
            if (i < 2)
                v = ~v;
            break;
        }
    at_h = ((u16)g << 3) + (v & 7);
    return 0;
}

/* Whether he can be at at_x, at_y. If so, he is there. */
static u8 steps(rec_t *t)               /* 0x9097 */
{
    u8 r;

    if (wall_there(t) || bumps(t))
        return 1;
    if (idle == NONE || (L83(0x8301) & 0x7F) == DOES_FETCH)
        leader |= 0x80;
    r = ground(t);
    leader &= 0x7F;
    if (r)
        return 1;
    t->x = at_x;
    t->y = at_y;
    t->h = at_h;
    t->pic = at_pic;
    return 0;
}

static void look(rec_t *t, u16 m, u8 back)
{
    s8 x = B1(m), y = B1(m + 1), h = B1(m + 2);

    if (back) {
        at_x = t->x - x;
        at_y = t->y - y;
        at_h = t->h - h;
    } else {
        at_x = t->x + x;
        at_y = t->y + y;
        at_h = t->h + h;
    }
}

void move_all(void)
{
    rec_t *t = RECS;
    u16 m;
    u8 i, n, v;

    way_now = 0;
    for (i = 8; i; --i, ++t) {
        if (t->does == NONE)
            continue;
        t->flags |= F_DRAW;
        t->does |= NEW;
        n = t->step & 0x7F;
        if (t->want & NEW || (t->step & NEW ? !n : B1(t->move) == t->step)) {
            /* the next movement */
            t->want &= ~NEW;
            v = B1(TURNS + 12 * t->face + t->want);
            m = t->moves + (u8)(v << 1);
            m = t->move = W1(m);
            if (!(v & 0x80)) {
                t->step = 0;
                if (B1(m + 2) != NONE)
                    t->face = B1(m + 2);
                m += 4;
                look(t, m, 0);
                at_pic = B1(m + 3);
            } else {
                n = B1(m);
                t->step = n | NEW;
                if (B1(m + 1) != NONE)
                    t->face = B1(m + 1);
                m += 4;
                at_pic = B1(m + (u8)(n << 2) - 1);
                look(t, m, 1);
            }
        } else if (t->step & NEW) {
            m = t->move + (u8)((n + 1) << 2);
            at_pic = B1(m - 1);
            look(t, m, 1);
        } else {
            m = t->move + (u8)((n + 1) << 2);
            at_pic = B1(m + 3);
            look(t, m, 0);
        }
        if (!steps(t)) {
            if (t->step & NEW) {
                --t->step;
            } else {
                ++t->step;
                v = B1(t->move + 3) >> 4;
                if (B1(t->move) == t->step && v)
                    event(t, v);
            }
            place((u8 *)&t->x);
        }
        if (t->does != NONE)
            t->does &= ~NEW;
    }
}

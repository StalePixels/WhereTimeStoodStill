/* What more than one bank of the rules needs. Links in main memory. */
#include "rules.h"

/* The variables of the original below 0xC000. rules.h has their places. */
u8 recs_mem[256], vars8d[96], vars96[16], varsa0[21], varsbf[8], walls, colour;
u16 at_x, at_y, at_h;
u8 at_pic, way_now, plan_x, plan_y;
u8 noise_a, noise_b, noise_c;
u16 leader_plan;                 /* 0x8ECE */
u8 leader_ground;                /* 0x8ED0 */

u8 menu_changed;                        /* the view draws again */
u8 window_new;
u8 restarts;                            /* the game begins again */
u8 box_text, box_who;                   /* the message in the box */
u8 clicks, pauses, tune_off, hour, space_key;

u8 seen_far;                     /* 0xF00E: how far. NONE: nothing */
u8 seen_wall;                    /* 0xF011 */
u16 seen_at;                             /* the wall */
rec_t *seen;                     /* 0xF00F */

u8 box_mem[7];                          /* the window of the message: w, h, column, x, y, full w and h */
u8 here;                                /* 0xEAC7: the map from which a path is seen */
u8 aim[3];                              /* 0xDAFF: map, x, y */

void place(u8 *p)
{
    u16 x = p[0] | p[1] << 8, y = p[2] | p[3] << 8, h = p[4] | p[5] << 8, v;

    v = (y + 0x200 - x) << 1;
    p[6] = v;
    p[7] = v >> 8;
    /* the original takes one more away for each result below 0 */
    v = 0x607 - h;
    if (h > 0x607)
        ++y;
    if (v < y)
        ++x;
    v -= y;
    v -= x;
    p[8] = v;
    p[9] = v >> 8;
}

u16 plan_at(void)
{
    return 0xC000 + ((u16)((at_x + plan_x) & 0xFFF0) << 2) + ((u8)((at_y + plan_y) >> 4) & 63);
}

/* Messages wait in a list. One that is the last already is not put there again. */
void say(u8 text, u8 who)
{
    u16 p = L8D(0x8D39) | L8D(0x8D3A) << 8;

    if (L8D(p) == NONE || (L8D(p - 2) == text && L8D(p - 1) == who))
        return;
    L8D(p) = text;
    L8D(p + 1) = who;
    p += 2;
    L8D(0x8D39) = p;
    L8D(0x8D3A) = p >> 8;
}

rec_t *rec_of(u8 low_)
{
    return (rec_t *)((u8 *)RECS + low_);
}

u8 low_of(rec_t *t)
{
    return (u8 *)t - (u8 *)RECS;
}

/* The record of someone, or 0. */
rec_t *rec_find(u8 who)                 /* 0xFB60 */
{
    rec_t *t = RECS;
    u8 n;

    for (n = 8; n; --n, ++t)
        if (t->who == who && t->does != NONE)
            return t;
    return 0;
}

/* 0: he is near and well. 1: he is near and dead. 2: he is elsewhere. 3: elsewhere and dead. */
u8 fate(u8 who, rec_t **where)          /* 0xFB7C */
{
    rec_t *t = rec_find(who);

    *where = t;
    if (t)
        return t->does > 7;
    return (B3(0xEB06 + 8 * who) & 0x3F) < 7 ? 2 : 3;
}

/* v more at a digit of a score, with what is carried to the digits before it. */
void score_at(u16 p, u8 v)
{
    u16 q;

    for (; v; --v)
        for (q = p; ++L8D(q) == 10; --q)
            L8D(q) = 0;
}

/* The place of a thing in the picture, in cells. p is its first byte. */
void thing_cell(u16 p)                  /* 0xF818 */
{
    u8 x = B3(p + 1), y = B3(p + 2);

    B3(p + 4) = 0x80 + y - x;
    B3(p + 5) = (0x17E - x - y - B3(p + 3)) >> 1 & 0x7F;
}

void thing_drop(u16 p, const rec_t *t)  /* 0xF801 */
{
    B3(p) = map_now;
    B3(p + 1) = t->x >> 2;
    B3(p + 2) = t->y >> 2;
    B3(p + 3) = t->h >> 2;
    thing_cell(p);
}

/* A number that nobody can foresee: the next byte of bank 3. */
u8 chance(void)                         /* 0xE481 */
{
    u16 p = (W3(0xE490) + 1) | 0xC000;

    B3(0xE490) = p;
    B3(0xE491) = p >> 8;
    return B3(p);
}

/* A free place in the bag, or 0. */
u16 bag_free(u8 who)                    /* 0xCCB7 */
{
    u16 p;

    for (p = 0xC894; p < 0xC898; ++p)
        if (!B3(p))
            return p;
    say(33, who);
    return 0;
}

u8 less(u8 v, u8 by)
{
    return v < by ? 0 : v - by;
}

u8 more(u8 v, u8 by)
{
    v += by;
    return v < by ? 255 : v;
}

/* Marks the things that are on this map and near the window. */
void things_mark(void)                   /* 0xF633 */
{
    u16 p = 0xECD9;
    u8 n, x = less(L96(0x9633), 4), y = less(L96(0x9634), 4), v;

    for (n = 20; n; --n, p += 7) {
        v = B3(p) & 0x3F;
        if (v == map_now && x <= B3(p + 4) && more(x, 0x24) >= B3(p + 4) && y <= B3(p + 5) && (u8)(y + 0x1A) >= B3(p + 5))
            v |= 0xC0;
        B3(p) = v;
    }
}

/* --- paths ---------------------------------------------------------------------------------- */

#define PATHS   0xED68                          /* first place, count */
#define SPOT(n) (0xEDB0 + 3 * (u16)(n))         /* map, x, y */

/* The nearest place on paths 1 to 4: path and step in aim[1], aim[2]. */
void nearest(u8 map, u8 x, u8 y)         /* 0xE253 */
{
    u8 path, step, best = 255, d, e;
    u16 s;

    aim[1] = aim[2] = 0;
    for (path = 1; path < 5; ++path) {
        s = SPOT(B3(PATHS + 2 * path));
        for (step = 0; step < B3(PATHS + 1 + 2 * path); ++step, s += 3) {
            if (B3(s) != map)
                continue;
            d = B3(s + 1) < x ? x - B3(s + 1) : B3(s + 1) - x;
            e = B3(s + 2) < y ? y - B3(s + 2) : B3(s + 2) - y;
            d += e;
            if (d < e || d >= best)
                continue;
            best = d;
            aim[1] = path;
            aim[2] = step;
        }
    }
}

void path_nearest(u16 p)                        /* the person at p begins to walk there */
{
    nearest(B3(p + 2), B3(p + 3), B3(p + 4));
    B3(p + 6) = aim[1];
    B3(p + 7) = aim[2];
}

/* A place on another map as the edge that leads there. */
static void aim_from(u16 s)                     /* 0xE3BB */
{
    s16 x, y;
    u8 a, b;

    aim[0] = B3(s);
    aim[1] = B3(s + 1);
    aim[2] = B3(s + 2);
    if (aim[0] == here)
        return;
    x = aim[1];
    y = aim[2];
    a = here & 3;
    b = aim[0] & 3;
    if (a > b) {
        x += 0x72;
        y -= 0x72;
    } else if (a < b) {
        x -= 0x72;
        y += 0x72;
    }
    a = here & 12;
    b = aim[0] & 12;
    if (a > b) {
        x += 0x6C;
        y += 0x6C;
    } else if (a < b) {
        x -= 0x6C;
        y -= 0x6C;
    }
    aim[1] = x < 0 ? 0 : x > 255 ? 255 : x;
    aim[2] = y < 0 ? 0 : y > 255 ? 255 : y;
}

/* 1: the path is at its end. Otherwise the next place is in aim. */
u8 path_aim(u8 path, u8 step)                   /* 0xE399 */
{
    u16 p = PATHS + (u8)(path << 1);

    if (step == NONE || step >= B3(p + 1))
        return 1;
    aim_from(SPOT((u8)(B3(p) + step)));
    return 0;
}

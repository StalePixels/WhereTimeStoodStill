/* The window goes with the leader, and from map to map. */
#include "rules.h"

#define row_px  L96(0x9632)              /* rows inside a cell, 0 to 7 */
#define half    L96(0x9631)              /* the window is 4 pixels to the right */
#define col     L96(0x9633)
#define row     L96(0x9634)

static void word_at(u16 a, u16 v)
{
    L96(a) = v;
    L96(a + 1) = v >> 8;
}

/* --- from map to map ------------------------------------------------------------------------------- */

static void thing_moves(u16 p, s8 map, s8 x, s8 y)
{
    B3(p) += map;
    B3(p + 1) += x;
    B3(p + 2) += y;
    thing_cell(p);
}

/* The things of the maps around, as places on this one. */
static void things_near(void)           /* 0xF72A */
{
    u16 p = 0xECD9;
    u8 n;
    s8 d;

    for (n = 20; n; --n, p += 7) {
        B3(p) &= 0x3F;
        d = B3(p) - map_now;
        if (d == 1) {
            if (B3(p + 4) <= 0x1C)
                thing_moves(p, -1, -0x72, 0x72);
        } else if (d == -1) {
            if (B3(p + 4) > 0xE3)
                thing_moves(p, 1, 0x72, -0x72);
        } else if (d >= 3 && d <= 5) {
            if (B3(p + 5) <= 0x14)
                thing_moves(p, -4, -0x6C, -0x6C);
        } else if (d <= -3 && d >= -5) {
            if (B3(p + 5) > 0x6C)
                thing_moves(p, 4, 0x6C, 0x6C);
        }
    }
}

/* Everyone who is over the edge belongs to the next map. */
static void all_move(u8 low_side, u16 edge, s16 x, s16 y, u8 upright)
{
    rec_t *t = RECS;
    u8 n;
    u16 v;

    for (n = 8; n; --n, ++t) {
        if (t->who == 45 || t->does == NONE)
            continue;
        v = upright ? t->sy : t->sx;
        if (low_side ? v >= edge : v < edge)
            continue;
        t->map = map_now;
        t->x += x;
        t->y += y;
        place((u8 *)&t->x);
    }
}

void map_follows(void)                  /* 0xDB0B */
{
    u8 was = map_now;

    if (col >= 0xF2) {
        --map_now;
        col = 0xE3;
        all_move(1, 0x00E0, -0x1C8, 0x1C8, 0);
    } else if (col >= 0xE4) {
        ++map_now;
        col = 0;
        all_move(0, 0x0720, 0x1C8, -0x1C8, 0);
    }
    if (row & 0x80) {
        map_now -= 4;
        row = 0x6B;
        all_move(1, 0x00A0, -0x1B0, -0x1B0, 1);
    } else if (row >= 0x6C) {
        map_now += 4;
        row = 0;
        all_move(0, 0x0360, 0x1B0, 0x1B0, 1);
    }
    if (map_now == was)
        return;
    things_near();
    things_near();
    things_mark();
    map_load();
}

/* --- with the leader ----------------------------------------------------------------------------------- */

static void left(void)
{
    if (half ^= 1) {
        --col;
        map_follows();
    }
}

static void right(void)
{
    if (!(half ^= 1)) {
        ++col;
        map_follows();
    }
}

static u8 leader_row(void)
{
    return (u8)RECS->sy - L96(0x9637) - row_px;
}

static void up(u8 by)                   /* 0x9693. The leader stays 72 rows from the top */
{
    u8 v = leader_row() - by;

    if (v < 0x48)
        ++by;
    else if (v > 0x48)
        --by;
    row_px -= by;
    if (row_px & 0x80 || row_px >= 248) {
        --row;
        map_follows();
    }
    row_px &= 7;
}

static void down(u8 by)                 /* 0x96D9 */
{
    u8 v = leader_row() + by;

    if (v < 0x50)
        --by;
    else if (v > 0x50)
        ++by;
    row_px += by;
    if (row_px >= 8) {
        ++row;
        map_follows();
    }
    row_px &= 7;
}

/* On a slope he goes up or down more than on the plain: `more` and `few` are the ways for that. */
static u8 rows_of(u8 plain, u8 more, u8 few)
{
    if (way_now == more)
        return plain == 2 ? 3 : 6;
    if (way_now == few)
        return plain == 2 ? 1 : 2;
    return plain;
}

/* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn. So these have a
 * pointer, and the code uses that. The plain form is the array alone. */
static const u8 rows_up_all[4] = { 4, 3, 4, 3 }, rows_down_all[4] = { 2, 1, 2, 1 };
static const u8 *rows_up = rows_up_all, *rows_down = rows_down_all;

/* The window's way for the movement n: across in half cells, and rows. */
static void goes(u8 n)
{
    static const s8 ways[18][2] = {     /* half cells, -1 up or 1 down */
        { 1, 1 }, { -1, 1 }, { -1, -1 }, { 1, -1 }, { 2, 1 }, { -2, 1 }, { -2, -1 }, { 2, -1 }, { 2, 0 },
        { 0, 8 }, { 1, 6 }, { -1, 6 }, { 0, 8 }, { 0, 6 }, { -2, -8 }, { 2, -8 }, { 2, 0 }, { -2, 0 } };
    s8 x = ways[n][0], y = ways[n][1];
    u8 by, whole;

    if (n == 8 || n >= 16) {            /* across only */
        if (half) {
            if (x > 0)
                right();
            else
                left();
        } else if (x > 0) {
            ++col;
            map_follows();
        } else {
            --col;
            map_follows();
        }
        return;
    }
    if (n == 9 || n == 12) {
        down(8);
        return;
    }
    if (n == 13) {
        down(6);
        return;
    }
    if (n == 10 || n == 11) {
        down(6);
        if (x > 0)
            right();
        else
            left();
        return;
    }
    whole = (x == 2 || x == -2) && !half;
    if (n >= 14)
        by = whole ? 8 : rows_of(2, n == 14 ? 4 : 3, n == 14 ? 2 : 1);
    else {
        /* the way that is uphill for this direction */
        by = rows_of(whole ? 4 : 2, rows_up[n & 3], rows_down[n & 3]);
    }
    if (whole && y < 0) {
        /* the picture first */
        if (x > 0) {
            up(by);
            ++col;
        } else {
            --col;
            map_follows();
            up(by);
            return;
        }
        map_follows();
        return;
    }
    if (y > 0) {
        down(by);
        if (whole) {
            col += x > 0 ? 1 : -1;
            map_follows();
        } else if (x > 0) {
            right();
        } else {
            left();
        }
        return;
    }
    if (x > 0) {
        up(by);
        right();
    } else {
        left();
        up(by);
    }
}

static void places_window(void)
{
    word_at(0x9635, (u16)col << 3);
    word_at(0x9637, (u16)row << 3);
}

void window_follows(void)               /* 0x98FF */
{
    rec_t *t = RECS;
    u8 v;

    if (t->who == leader) {
        v = L8D(0x8D16);
        if (v != NONE) {                /* he is carried through the air */
            L8D(0x8D16) = NONE;
            goes(v + 13);
        } else if ((v = L8D(0x8D17)) != NONE) {  /* an animal shakes him */
            L8D(0x8D17) = NONE;
            goes(v ^ 2);
        } else if (!(t->flags & F_BLOCKED)) {
            if (way_now == 0x10) {
                goes(9);
            } else {
                v = B1(t->move + 3);
                if (!(v & 0xF0)) {
                    if (t->step & 0x80)
                        v ^= 2;
                    goes(v);
                }
            }
        }
    }
    places_window();
    t->flags &= ~F_BLOCKED;
}

void window_jumps(void)
{
    row_px ^= 4;
}

/* The window around the leader, after a change of the leader. */
void window_to_leader(void)             /* 0xF5C3 */
{
    u16 v = ((RECS->sx & 0xFFF8) - 0x68);

    word_at(0x9635, v);
    col = v >> 3;
    v = (RECS->sy & 0xFFF8) - 0x48;
    word_at(0x9637, v);
    row = v >> 3;
    map_follows();
    window_new = 1;
}

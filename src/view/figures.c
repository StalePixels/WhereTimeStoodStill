/* People: a list from back to front after each pass, and sprites for each picture.
 *
 * Someone has 6 sprites of 16 x 16 with 16 colours, 2 across and 3 down. There are two sets of
 * patterns: one shows while the other gets the next picture. */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "view.h"

#define MOST 10                         /* people, the second part of an animal, and things */
#define KIND_THINGS 12
#define TILES 6
#define DARTS 20                        /* shots, and pieces of the rope */

typedef struct {
    u16 x, y;                           /* on the plateau, before the pass */
    s8 dx, dy;                          /* the way to the place after it */
    u16 pic;
    u8 flip, wide, tall, group;
    u8 nears;
    near_t near[MASKS_MOST];
} figure_t;

/* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn. So each array
 * here has a pointer, and the code uses that. The plain form is the array alone. */
static figure_t list_all[MOST];
static figure_t *list = list_all;
static u8 count;
static u16 last_x[8], last_y[8];
static u8 last_who_all[8];
static u8 *last_who = last_who_all;
static u8 people_all[8], things_all[20][8];
static u8 *people = people_all, (*things)[8] = things_all;
static u8 set;
static u16 has_all[2][MOST];                 /* the picture in each set of patterns, + 1 */
static u16 (*has)[MOST] = has_all;
static u16 cut_x_all[2][MOST], cut_y_all[2][MOST];      /* where it was cut out. 0xFFFF: it is whole */
static u8 cut_flip_all[2][MOST];
static u16 (*cut_x)[MOST] = cut_x_all, (*cut_y)[MOST] = cut_y_all;
static u8 (*cut_flip)[MOST] = cut_flip_all;
static u8 attr_all[MOST * TILES + DARTS][5];
static u8 (*attr)[5] = attr_all;
static u8 used, used_before;
static u8 cut[1][128];

static u8 kind_of(u8 who)
{
    return who < 4 ? who : who < 16 ? 4 : who < 20 ? 5 : who < 24 ? 6 : who < 28 ? 7 : who < 32 ? 8 : who < 40 ? 9 : who < 45 ? 10 : 11;
}

/* The masks that can hide f on his way. The cells are those of this map. */
static void nears_find(figure_t *f)
{
    u16 left = (MAP_W * 8) * (u16)(map_now & 3), top = (MAP_H * 8) * (u16)(map_now >> 2);
    u16 x = f->x - left, y = f->y - top, x2 = x + f->dx, y2 = y + f->dy, t;

    if (x2 < x) {
        t = x;
        x = x2;
        x2 = t;
    }
    if (y2 < y) {
        t = y;
        y = y2;
        y2 = t;
    }
    f->nears = 0;
    if (x > 2040 || y > 1020)
        return;
    f->nears = masks_find(f->near, x >> 3, (x2 + f->wide + 7) >> 3, y >> 3, (y2 + f->tall - 1) >> 3);
}

/* The 16 colours of each kind. 7 is for shots. */
static const u8 groups_all[13] = { 0, 1, 2, 3, 4, 5, 8, 5, 9, 10, 11, 11, 6 };
static const u8 *groups = groups_all;

static void add(u8 kind, u8 pic, u8 flip, u16 x, u16 y)
{
    figure_t *f = list + count;

    f->pic = kind_first[kind] + pic;
    if (f->pic >= kind_first[kind + 1])
        f->pic = kind_first[kind];
    f->flip = flip;
    f->wide = figs[f->pic].w;
    f->tall = figs[f->pic].h;
    f->group = groups[kind];
    f->x = x;
    f->y = y;
    f->dx = f->dy = 0;
}

static void add_person(u8 i, u8 fresh)
{
    /* the second picture of the large animals: picture, across, down, picture */
    static u8 parts[4];
    rec_t *t = RECS + i;
    figure_t *f = list + count;
    u8 who = t->who & 0x3F, k = kind_of(who), pic = t->pic & 0x7F, flip = t->pic & 0x80, two = who >= 20 && who < 28;
    u16 x = t->sx + (MAP_W * 8) * (u16)(t->map & 3), y = t->sy + (MAP_H * 8) * (u16)(t->map >> 2);
    s16 d;

    if (two) {
        far_read(who < 24 ? 1 : 6, (who < 24 ? 0xF26A : 0xE2EF) + ((u16)pic << 2), parts, 4);
        pic = parts[0];
    }
    add(k, pic, flip, x, y);
    if (!fresh && last_who[i] == t->who) {
        d = x - last_x[i];
        if (d >= -24 && d <= 24) {
            f->dx = d;
            f->x = last_x[i];
        }
        d = y - last_y[i];
        if (d >= -24 && d <= 24) {
            f->dy = d;
            f->y = last_y[i];
        }
    }
    last_x[i] = x;
    last_y[i] = y;
    mask_x = (t->x + 2) >> 2;
    mask_y = t->y >> 2;
    mask_h = t->h >> 3;
    nears_find(f);
    ++count;
    if (two && count < MOST) {
        x = f->x;
        y = f->y;
        add(k, parts[3], flip, flip ? x - (s8)parts[1] : x + (s8)parts[1], y + (s8)parts[2]);
        list[count].dx = f->dx;
        list[count].dy = f->dy;
        nears_find(list + count);
        ++count;
    }
}

static void add_thing(const u8 *p)
{
    figure_t *f = list + count;

    add(KIND_THINGS, p[0], 0, ((u16)p[5] << 3) + (MAP_W * 8) * (u16)(map_now & 3), ((u16)p[6] << 3) + 16 + (MAP_H * 8) * (u16)(map_now >> 2));
    mask_x = p[2];
    mask_y = p[3];
    mask_h = p[4] >> 1;
    nears_find(f);
    ++count;
}

/* From back to front, by the rule of the original: who has more x and more y is behind. */
void figures_list(u8 fresh)
{
    rec_t *t;
    u8 i, best, who = 0, what = 0, n = 0, thing;
    u16 x, y, v, w;

    orig_in();
    count = 0;
    for (i = 0; i < 20; ++i)
        if ((B3(0xECD9 + 7 * (u16)i) & 0xC0) == 0xC0) {
            memcpy(things[n], &B3(0xECD8 + 7 * (u16)i), 7);
            things[n][7] = 1;
            ++n;
        }
    for (i = 0, t = RECS; i < 8; ++i, ++t)
        people[i] = t->does != NONE;
    while (count < MOST) {
        x = y = 0;
        best = NONE;
        thing = 0;
        for (i = 0, t = RECS; i < 8; ++i, ++t)
            if (people[i] && t->x + 0x100 >= x && t->y >= y) {
                best = who = i;
                x = t->x + 0x100;
                y = t->y;
            }
        for (i = 0; i < n; ++i) {
            if (!things[i][7])
                continue;
            v = ((u16)things[i][2] << 2) + 0x100;
            w = (u16)things[i][3] << 2;
            if (v >= x && w >= y) {
                best = what = i;
                thing = 1;
                x = v;
                y = w;
            }
        }
        if (best == NONE)
            break;
        if (thing) {
            things[what][7] = 0;
            add_thing(things[what]);
        } else {
            people[who] = 0;
            add_person(who, fresh);
        }
    }
    for (i = 0, t = RECS; i < 8; ++i, ++t)
        last_who[i] = t->does == NONE ? NONE : t->who;
}

/* --- shots and the rope ------------------------------------------------------------------------------ */

#define P_DOT   124
#define P_SPEAR 125
#define G_SHOT  7

typedef struct {
    s16 x, y, dx, dy;                   /* in the picture of this map, before the pass, and the way */
    u8 kind;                            /* 0 a bullet, 1 a spear, 2 a piece of the rope. 0x80: mirrored */
} dart_t;
static dart_t darts[DARTS];
static u8 darts_n;

static void dart(s16 x, s16 y, s16 dx, s16 dy, u8 kind)
{
    dart_t *d = darts + darts_n;

    if (darts_n == DARTS)
        return;
    d->x = x;
    d->y = y;
    d->dx = dx;
    d->dy = dy;
    d->kind = kind;
    ++darts_n;
}

/* The shots of this pass, before the bullets are taken away. */
void shots_list(void)
{
    rec_t *a, *b;
    u16 s = 0xC100, x, y;
    u8 n, v;
    s16 dx, dy;

    orig_in();
    darts_n = 0;
    for (n = 8; n; --n, s += 24) {
        v = B3(s);
        if (v == NONE || (v & 7) > 3)
            continue;
        x = W3(s + 8);
        y = W3(s + 10);
        if (v & 0x40) {
            if ((B3(s + 1) & 15) >= 5)
                dart(x, y, 0, 0, v & 1 ? 0x81 : 1);
            else                        /* 12 units in a pass */
                dart(x, y, (v & 3) == 0 || (v & 3) == 3 ? -24 : 24, v & 2 ? 12 : -12, v & 1 ? 0x81 : 1);
        } else {
            dart(x, y, W3(s + 18) - x, W3(s + 20) - y, 0);
        }
    }
    if (B3(0xFA9C) == 3 && L8D(0x8D12)) {       /* the rope, from the one who holds it to number 3 */
        a = rec_of(B3(0xFA9F));
        b = rec_of(B3(0xFA9D));
        if (a->does != NONE && b->does != NONE) {
            dx = b->sx - a->sx;
            dy = b->sy - a->sy;
            for (n = 0; n < 12; ++n)
                dart(a->sx + 8 + dx * n / 12, a->sy + 12 + dy * n / 12, 0, 0, 2);
        }
    }
}

/* A dot of 3 x 3, and a spear that points up and to the left. */
void figures_start(void)
{
    static u8 p[128];
    u8 i, x;

    memset(p, 0x33, 128);
    p[7 * 8 + 3] = 0x31;
    p[7 * 8 + 4] = 0x13;
    p[8 * 8 + 3] = 0x12;
    p[8 * 8 + 4] = 0x21;
    p[9 * 8 + 3] = 0x31;
    p[9 * 8 + 4] = 0x13;
    z80_outp(0x303B, P_DOT >> 1);
    z80_otir(p, 0x5B, 128);
    memset(p, 0x33, 128);
    for (x = 0; x < 16; ++x) {
        i = 4 + (x >> 1);
        p[(i << 3) + (x >> 1)] = p[(i << 3) + (x >> 1)] & (x & 1 ? 0xF0 : 0x0F) | (x < 3 ? 2 : 4) << (x & 1 ? 0 : 4);
    }
    z80_outp(0x303B, P_SPEAR >> 1 | 0x80);
    z80_otir(p, 0x5B, 128);
}

static void patterns_send(const u8 *from, u8 to, u8 n)
{
    z80_outp(0x303B, (to >> 1) | (to & 1 ? 0x80 : 0));
    for (; n; --n, from += 128)
        z80_otir((void *)from, 0x5B, 128);
}

void figures_make(u8 part)
{
    figure_t *f = list;
    u8 (*a)[5] = attr;
    s16 px, py, qx;
    u16 x, y;
    const u8 *src;
    u8 i, k, n, base, cut_out;

    set ^= 1;
    for (i = 0; i < count; ++i, ++f) {
        x = f->x + ((s16)(f->dx * (s8)part) >> 4);
        y = f->y + ((s16)(f->dy * (s8)part) >> 4);
        px = x - cam_x;
        py = y - cam_y;
        if (px <= -32 || px >= VIEW_W || py <= -48 || py >= VIEW_H)
            continue;
        base = (set << 6) + i * TILES;
        if (f->nears && has[set][i] == f->pic + 1 && cut_x[set][i] == x && cut_y[set][i] == y && cut_flip[set][i] == f->flip)
            goto ready;                 /* he stands still behind something, and the patterns are there */
        cut_out = 0;
        if (f->nears) {
            k = ((x - (MAP_W * 8) * (u16)(map_now & 3)) >> 3) - 1;
            cut_out = cover_make(f->near, f->nears, k, (y - (MAP_H * 8) * (u16)(map_now >> 2)) >> 3);
        }
        src = WIN3 + (f->pic % 10) * FIG_SIZE;
        if (cut_out) {
            ZXN_NEXTREGA(REG_MMU3, PAGE_FIGS + (u8)(f->pic / 10));
            b_shift = x & 7;
            b_flip = f->flip;
            for (n = 0; n < TILES; ++n) {
                if ((n & 1 && f->wide <= 16) || (n & 0xFE) << 3 >= f->tall)
                    continue;
                b_src = src + ((u16)n << 7);
                b_dst = cut[0];
                /* the column of the cover where this sprite starts */
                k = !f->flip || f->wide <= 16 ? 1 + ((n & 1) << 1) : n & 1 ? 0 : 2;
                b_cover = cover[k] + (y & 7) + ((n >> 1) << 4);
                tile_cover();
                patterns_send(cut[0], base + n, 1);
            }
            has[set][i] = f->pic + 1;
            cut_x[set][i] = x;
            cut_y[set][i] = y;
            cut_flip[set][i] = f->flip;
        } else if (has[set][i] != f->pic + 1 || cut_x[set][i] != 0xFFFF) {
            ZXN_NEXTREGA(REG_MMU3, PAGE_FIGS + (u8)(f->pic / 10));
            patterns_send(src, base, TILES);
            has[set][i] = f->pic + 1;
            cut_x[set][i] = 0xFFFF;
        }
ready:
        px += VIEW_X + 32;
        py += VIEW_Y + 32;
        for (n = 0; n < TILES; ++n) {
            if (n & 1 && f->wide <= 16)
                continue;
            if ((n & 0xFE) << 3 >= f->tall)
                break;
            qx = px;
            if (n & 1)
                qx += f->flip ? -8 : 16;
            else if (f->flip && f->wide > 16)
                qx += 8;
            (*a)[0] = qx;
            (*a)[1] = py + ((n >> 1) << 4);
            (*a)[2] = f->group << 4 | (f->flip ? 8 : 0) | ((u8)(qx >> 8) & 1);
            k = base + n;
            (*a)[3] = 0xC0 | (k >> 1);
            (*a)[4] = 0x80 | (k & 1) << 6;
            ++a;
        }
    }
    for (i = 0; i < darts_n; ++i) {
        const dart_t *d = darts + i;

        px = d->x + (s16)(((int32_t)d->dx * part) >> 4) + (MAP_W * 8) * (u16)(map_now & 3) - cam_x;
        py = d->y + (s16)(((int32_t)d->dy * part) >> 4) + (MAP_H * 8) * (u16)(map_now >> 2) - cam_y;
        if (px < -8 || px >= VIEW_W || py < -8 || py >= VIEW_H)
            continue;
        qx = px + VIEW_X + 24;
        k = (d->kind & 0x7F) == 1 ? P_SPEAR : P_DOT;
        (*a)[0] = qx;
        (*a)[1] = py + VIEW_Y + 24;
        (*a)[2] = G_SHOT << 4 | (d->kind & 0x80 ? 8 : 0) | ((u8)(qx >> 8) & 1);
        (*a)[3] = 0xC0 | (k >> 1);
        (*a)[4] = 0x80 | (k & 1) << 6;
        ++a;
    }
    used = a - attr;
}

static u8 off[5] = { 0, 0, 0, 0x40, 0 };       /* a sprite that does not show */

/* The attributes of this picture. Those of the last one that are over go off. */
void figures_send(void)
{
    u8 n;

    z80_outp(0x303B, 0);
    for (n = 0; n < used; ++n)
        z80_otir((void *)attr[n], 0x57, 5);
    for (; n < used_before; ++n)
        z80_otir(off, 0x57, 5);
    used_before = used;
}

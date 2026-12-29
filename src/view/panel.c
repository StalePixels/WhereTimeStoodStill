/* The tilemap: the frame and the panel of the original, the two menus, and the message. */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "panel.h"

#define NR_TILES_CONTROL 0x6B
#define NR_TILES_ATTR    0x6C
#define NR_TILES_MAP     0x6E
#define NR_TILES_DEFS    0x6F
#define NR_TILES_CLEAR   0x4C
#define NR_CLIP_TILES    0x1B
#define NR_ULA_CONTROL   0x68

#define COLS 32
#define ROWS 24
#define CELL(tile, group) ((u16)(group) << 12 | (u16)(tile))

/* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn. So each array
 * here has a pointer, and the code uses that. The plain form is the array alone. */
static u8 cells_all[COLS * ROWS];           /* the original's screen, in its tiles. 0xFF: the window */
static u8 *cells = cells_all;
static u8 inks_all[160];                    /* the colour group of each of its tiles */
static u8 *inks = inks_all;
static u16 shown_all[COLS * ROWS];          /* what the tilemap has */
static u16 *shown = shown_all;
static u16 now_all[COLS * ROWS];
static u16 *now = now_all;
static u16 menu_all[21 * 9];                /* the menu that is open */
static u16 *menu = menu_all;
static u8 menu_w, menu_which, was_open, was_steady, was_mode;
static u16 was_pointer;
static u8 was_leader, was_score_all[5], was_bars_all[3], was_day, was_month, was_sky, was_text;
static u8 *was_score = was_score_all, *was_bars = was_bars_all;
static u8 rows_all[8], b_all[18], left_all[8], right_all[8], pix_all[48], mask_all[48], g_all[3];      /* shared by those who never call each other */
static u8 *rows = rows_all, *b = b_all, *left = left_all, *right = right_all, *pix = pix_all, *mask = mask_all, *g = g_all;
static const u8 ends_all[3] = { 0x16, 0x19, 0x1C };      /* the tile for the end of each bar */
static const u8 *ends = ends_all;

/* --- tiles --------------------------------------------------------------------------------------- */

void copy_orig(u8 page, u16 off, u8 *to, u8 n)
{
    page += off >> 13;
    off &= 0x1FFF;
    ZXN_NEXTREGA(REG_MMU3, page);
    for (; n; --n) {
        *to++ = WIN3[off];
        if (++off == 0x2000) {
            off = 0;
            ZXN_NEXTREGA(REG_MMU3, page + 1);
        }
    }
}

/* A tile of 4 bits: ink is 1 to 4 from the top row down, so letters shine at the top. */
void tile_put(u16 n, const u8 *rows, u8 paper)
{
    static u8 t[32];
    u8 *q = t, y, x, v, ink, k;
    u16 a = TILES_AT - 0x4000 + (n << 5);

    for (y = 0; y < 8; ++y) {
        v = rows[y];
        ink = 1 + (y >> 1);
        for (x = 0; x < 4; ++x, v <<= 2) {
            k = v & 0x80 ? ink << 4 : paper << 4;
            *q++ = k | (v & 0x40 ? ink : paper);
        }
    }
    ZXN_NEXTREGA(REG_MMU3, PAGE_MAP + (u8)(a >> 13));
    memcpy(WIN3 + (a & 0x1FFF), t, 32);
}

static u8 group_of(u8 attr)
{
    return attr & 0x38 ? 8 + ((attr & 7) == 2 ? 6 : (attr & 7) == 0 ? 7 : 5) : attr & 7;
}

static void palette(void)
{
    /* the light tone of each group's ink, as red, green, blue */
    static const u8 light[16][3] = { { 2, 2, 2 }, { 2, 3, 7 }, { 7, 1, 1 }, { 7, 2, 7 }, { 2, 7, 1 }, { 2, 7, 7 }, { 7, 6, 1 }, { 7, 7, 7 },
        { 7, 7, 7 }, { 7, 6, 3 }, { 7, 7, 5 }, { 3, 3, 2 }, { 7, 7, 7 }, { 0, 0, 5 }, { 7, 1, 0 }, { 1, 1, 1 } };
    u8 n, i, r, gr, b, paper;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x30);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    for (n = 0; n < 16; ++n) {
        paper = n < 8 ? 0 : n < 12 ? 0x20 : 0xDB;
        for (i = 0; i < 16; ++i) {
            if (i && i < 5) {
                r = light[n][0] * (9 - i) >> 3;
                gr = light[n][1] * (9 - i) >> 3;
                b = light[n][2] * (9 - i) >> 3;
                r = r << 5 | gr << 2 | b >> 1;
            } else {
                r = i == 15 ? 0xE3 : i == 6 ? 0xFF : i == 7 ? 0x00 : paper;
            }
            ZXN_NEXTREGA(REG_PALETTE_VALUE_8, r);
        }
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0);
}

/* The palette, the place of the tiles, and the clip window. */
void panel_look(void)
{
    palette();
    ZXN_NEXTREG(NR_ULA_CONTROL, 0x80);          /* the ULA screen is off, or it shows through the tiles */
    ZXN_NEXTREG(NR_TILES_CLEAR, 15);
    ZXN_NEXTREG(NR_TILES_ATTR, 0);
    ZXN_NEXTREG(NR_TILES_MAP, 0);
    ZXN_NEXTREG(NR_TILES_DEFS, 0x0A);
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 8);
    ZXN_NEXTREG(NR_CLIP_TILES, 0);
    ZXN_NEXTREG(NR_CLIP_TILES, 159);
    ZXN_NEXTREG(NR_CLIP_TILES, 0);
    ZXN_NEXTREG(NR_CLIP_TILES, 255);
}

#define MONTHS      0xF57E              /* bank 0: two tiles for the name of each month */
#define CALENDAR    0xF586              /* 3 rows of 4. The day has two tiles for each digit, one below the other */

void panel_start(void)
{
    u16 i, j;

    for (i = 0; i < COLS * ROWS; i += 128)
        copy_orig(PAGE_B0, i, cells + i, 128);
    for (i = 0; i < 157; ++i) {
        copy_orig(PAGE_B0, 0xED25 - 0xC000 + 9 * i, b, 9);
        tile_put(T_PANEL + i, b, 0);
        inks[i] = group_of(b[8]);
    }
    for (i = 0; i < 113; ++i) {
        copy_orig(PAGE_B3, 0xD218 - 0xC000 + 8 * i, b, 8);
        tile_put(T_MENU + i, b, 0);
    }
    for (i = 0; i < 3; ++i)
        copy_orig(PAGE_B0, CALENDAR - 0xC000 + 4 * i, cells + (21 + i) * COLS + 23, 4);
    memset(b, 0, 8);
    tile_put(T_PLAIN, b, 0);
    tile_put(T_CLEAR, b, 15);
    ZXN_NEXTREG(REG_MMU3, PAGE_MAP);
    for (j = 0; j < 40 * 32; ++j)
        ((u16 *)WIN3)[j] = CELL(T_CLEAR, 0);
    memset(shown, 0, sizeof shown_all);
    panel_look();
    was_leader = was_sky = was_text = was_day = was_month = NONE;
    memset(was_score, NONE, sizeof was_score_all);
    memset(was_bars, NONE, sizeof was_bars_all);
    menu_which = 0;
    was_open = 1;
}

void panel_on(void)
{
    ZXN_NEXTREG(NR_TILES_CONTROL, 0x82);        /* on, 40 x 32, 512 tiles */
}

/* --- the panel -------------------------------------------------------------------------------------- */

static void square(u8 *to, u8 first)
{
    u8 y, x;

    for (y = 0; y < 3; ++y, to += COLS)
        for (x = 0; x < 3; ++x)
            to[x] = first++;
}

/* A bar of up to 63 pixels, in 8 cells: full tiles, then the one that this bar has for its end. */
static void bar(u8 n, u8 v)
{
    u8 *to = cells + 20 * COLS + 4 + (u16)n * COLS;
    u8 i, end = ends[n];

    for (i = 0; i < 8; ++i, ++to) {
        if (v >= 8) {
            *to = end - 1;
            v -= 8;
        } else if (v) {
            memset(rows, 0xFF << (8 - v), 7);
            rows[7] = 0;
            tile_put(end, rows, 0);
            *to = end;
            v = 0;
        } else {
            *to = 0;
        }
    }
}

static u8 panel_now(void)
{
    u8 i, v, d, other = 0;
    u16 p;

    if (leader != was_leader && leader < 4) {
        other = 1;
        was_leader = leader;
        square(cells + 20 * COLS + 1, 0x65 + 9 * leader);
    }
    for (i = 0; i < 5; ++i) {
        v = L8D(0x8D04 + i);
        if (v == was_score[i])
            continue;
        other = 1;
        was_score[i] = v;
        d = 16 + i + (i > 2);
        cells[20 * COLS + d] = 0x42 + 2 * v;
        cells[21 * COLS + d] = 0x43 + 2 * v;
    }
    p = 0xD5C3 + 8 * (leader & 3);
    for (i = 0; i < 3; ++i, p += 2) {
        v = (u8)(((u16)B3(p) * B3(p + 1)) >> 10);
        if (v != was_bars[i]) {
            other = 1;
            was_bars[i] = v;
            bar(i, v);
        }
    }
    v = L8D(0x8D14);
    if (v != was_day) {
        /* the digits are 8 x 16 in the original. One digit stands in the middle of two tiles */
        was_day = v;
        for (i = 0; i < 2; ++i) {
            u8 y, t;

            t = v / 10;
            d = v % 10;
            copy_orig(PAGE_B0, 0xEF77 - 0xC000 + 18 * (u16)t + 9 * i, b, 8);
            copy_orig(PAGE_B0, 0xEF77 - 0xC000 + 18 * (u16)d + 9 * i, b + 9, 8);
            for (y = 0; y < 8; ++y)
                if (t) {
                    left[y] = b[y];
                    right[y] = b[9 + y];
                } else {
                    left[y] = b[9 + y] >> 4;
                    right[y] = b[9 + y] << 4;
                }
            tile_put(T_PANEL + 1 + i, left, 0);
            tile_put(T_PANEL + 3 + i, right, 0);
        }
    }
    v = month;
    if (v != was_month) {
        other = 1;
        was_month = v;
        copy_orig(PAGE_B0, MONTHS - 0xC000 + ((u16)v << 1), cells + 20 * COLS + 24, 2);
    }
    v = colour & 7;
    if (v != was_sky) {
        other = 1;
        was_sky = v;
        copy_orig(PAGE_B0, (v == 7 ? 0xF5C2 : v == 6 ? 0xF5D4 : 0xF5CB) - 0xC000, b, 9);
        for (i = 0; i < 9; ++i)
            cells[20 * COLS + 27 + (i / 3) * COLS + i % 3] = b[i];
    }
    return other;
}

/* --- the menus --------------------------------------------------------------------------------------- */

#define MENU1 0xC8A6
#define MENU2 0xC899
enum { W, H, COL, X, Y, FULL_W, FULL_H };

static void icon(u16 e, u8 slot)
{
    static u8 d[6];
    u8 id = B3(e), x = B3(e + 1), y = B3(e + 2) >> 3, w, h, i, j, k, group = B3(e + 3) || (id & 0x80) == 0 ? G_MENU : G_DARK;
    u16 a, t;

    if (id == 5 || !id)
        return;
    if (id & 0x80 || id < 13) {
        /* made of tiles: 3 across, and 3 down for the four faces */
        id &= 0x7F;
        h = id < 5 ? 3 : 2;
        a = W3(0xD106 + ((u16)id << 1)) + 1;
        for (j = 0; j < h; ++j)
            for (i = 0; i < 3; ++i)
                menu[(u16)(y + j) * menu_w + x + i] = CELL(T_MENU + B3(a++), group);
        return;
    }
    /* a thing: its picture as 3 x 2 tiles */
    copy_orig(PAGE_B6, 0xF1B1 - 0xC000 + 6 * (u16)(id - 13), d, 6);
    w = d[0] - 1;
    h = d[1];
    memset(pix, 0, sizeof pix_all);
    copy_orig(PAGE_B6, (d[2] | d[3] << 8) - 0xC000, pix, w * h);
    t = T_THINGS + 6 * (u16)slot;
    k = (16 - h) >> 1;
    for (j = 0; j < 2; ++j)
        for (i = 0; i < 3; ++i) {
            u8 r;

            for (r = 0; r < 8; ++r) {
                u8 at = (j << 3) + r - k;

                rows[r] = i < w && at < h ? pix[at * w + i] : 0;
            }
            tile_put(t, rows, 0);
            menu[(u16)(y + j) * menu_w + x + i] = CELL(t, G_TEXT);
            ++t;
        }
}

/* --- the message ---------------------------------------------------------------------------------------- */

/* The box has 12 x 7 cells. The one who speaks is at the left, and two letters fit in a cell. */
static u8 bits_all[7 * 8 * 12];             /* 12 bytes in a row. The last page has 4 lines of 21 */
static u8 *bits = bits_all;
static u8 pen_x, pen_y, pen_w = 12;                 /* in letters, and in rows */

static void letter(u8 c)
{
    u8 i, r, v, *to;

    if (pen_x >= pen_w << 1 || pen_y > 48)
        return;
    for (i = 0; i < 3; ++i)
        g[i] = B3(0xDA8A + 3 * (u16)c + i);
    for (r = 0; r < 6; ++r) {
        v = r & 1 ? g[r >> 1] << 4 : g[r >> 1] & 0xF0;
        to = bits + (u16)(pen_y + r + 1) * pen_w + (pen_x >> 1);
        *to |= pen_x & 1 ? v >> 4 : v;
    }
    ++pen_x;
}

static void line(u8 x)
{
    pen_x = x;
    pen_y += 8;
}

static u8 low_byte(u16 a)
{
    u8 v;

    copy_orig(PAGE_LOW, a - 0x6000, &v, 1);
    return v;
}

/* A name. 0 to 3 are the four. */
static void name(u8 n)
{
    u16 a = 0x7FA0;
    u8 c;

    for (++n; n; --n)
        while (low_byte(a++) != 0xFF)
            ;
    while ((c = low_byte(a++)) != 0xFF)
        if (c < 0xF8)
            letter(c);
}

static void message_make(void)
{
    u16 a = low_byte(0x7B7D + ((u16)box_text << 1)) | low_byte(0x7B7E + ((u16)box_text << 1)) << 8, at = a + 1;
    u8 c, x, y, r;

    was_text = box_text;
    pen_w = 12;
    memset(bits, 0, sizeof bits_all);
    pen_x = 10;
    pen_y = 8;
    for (;; ++at) {
        c = low_byte(at);
        if (at == 0x7D9E)               /* the hour has two places */
            c = hour > 9 ? 1 : 0x23;
        else if (at == 0x7D9F)
            c = hour % 10;
        if (c == 0xFF)
            break;
        switch (c) {
        case 0xF8:                      /* the one who speaks */
            name(box_who);
            break;
        case 0xF9:
            break;
        case 0xFA:                      /* number 2 has a word more */
            if (box_who == 2)
                name(4);
            break;
        case 0xFB:                      /* the prisoner */
            name(L8D(0x8D0C) & 3);
            break;
        case 0xFC:                      /* the leader, unless he speaks himself */
            if (box_who != leader)
                name(leader & 3);
            break;
        case 0xFD:
            line(2);
            break;
        case 0xFE:
            line(10);
            break;
        default:
            letter(c);
        }
    }
    for (y = 0; y < 7; ++y)
        for (x = 0; x < 12; ++x) {
            for (r = 0; r < 8; ++r)
                rows[r] = bits[(u16)((y << 3) + r) * 12 + x];
            tile_put(T_TEXT + (u16)y * 12 + x, rows, 0);
        }
}

/* The last page: how many days, who did not come back, and the score. In bank 3 its four texts
 * are at 0xEA58, with places for the numbers. A line is made in one row of 21 tiles. */
static u8 page_row;

static void page_line(u16 a)
{
    u8 c, x, r;

    memset(bits, 0, sizeof bits_all);
    pen_w = 21;
    pen_x = 4;
    pen_y = 0;
    for (; (c = B3(a)) != 0xFF; ++a)
        if (c == 0xFC) {
            name(leader & 3);
            orig_in();
        } else if (c < 0xF8) {
            letter(c);
        }
    if (a > 0xEABA)                     /* the names of those who are lost */
        for (c = 0; c < 4; ++c)
            if (B3(0xE4BE + c)) {
                ++pen_x;
                name(c);
                orig_in();
            }
    for (x = 0; x < 21; ++x) {
        u16 t = T_THINGS + (u16)page_row * 21 + x;

        for (r = 0; r < 8; ++r)
            rows[r] = bits[(u16)r * 21 + x];
        tile_put(t, rows, 0);
        menu[(u16)(page_row + 1) * menu_w + x] = CELL(t, G_TEXT);
    }
    orig_in();
    ++page_row;
}

static void last_page(void)
{
    u16 a = 0xEA58;
    u8 n, v = LBF(0xBF2D);

    B3(0xEA91) = v > 99 ? v / 100 : 0xF9;
    B3(0xEA92) = v > 9 ? v / 10 % 10 : 0xF9;
    B3(0xEA93) = v % 10;
    B3(0xEAAA) = L8D(0x8D04) ? L8D(0x8D04) : 0xF9;
    B3(0xEAAB) = L8D(0x8D05);
    B3(0xEAAC) = L8D(0x8D06);
    page_row = 0;
    for (n = 0; n < 4; ++n) {
        if (B3(a) == 0x80) {
            if (B3(0xE4BE) | B3(0xE4BF) | B3(0xE4C0) | B3(0xE4C1))
                page_line(0xEABA);
            ++a;
        }
        page_line(a);
        while (B3(a++) != 0xFF)
            ;
    }
}

/* The cells of the box: the letters, and the face of the one who speaks. */
static void letters_make(u16 *to)
{
    u8 i, x, y;
    u16 a;

    for (i = 0; i < 12 * 7; ++i)
        to[i] = CELL(T_TEXT + i, G_TEXT);
    if (box_who > 3)
        return;
    a = W3(0xD106 + ((u16)box_who << 1)) + 1;
    for (y = 1; y < 4; ++y)
        for (x = 1; x < 4; ++x)
            to[y * 12 + x] = CELL(T_MENU + B3(a++), G_MENU);
}

static void menu_make(void)
{
    /* the last page has only the way out: its letters use the tiles of the things */
    u8 i, n = menu_which == 1 ? 8 : ended ? 2 : 10;
    u16 e = menu_which == 1 ? 0xD088 : 0xD0B0, k;

    menu_w = B3((menu_which == 1 ? MENU1 : MENU2) + FULL_W);
    for (k = 0; k < (u16)menu_w * 9; ++k)
        menu[k] = CELL(T_PLAIN, G_MENU);
    for (i = 0; i < n; ++i, e += 5)
        icon(e, i);
    if (ended && menu_which == 2)
        last_page();
}

/* --- the pointer ----------------------------------------------------------------------------------------- */

static u8 tile_all[32];                     /* a tile while the pointer goes over it */
static u8 *tile = tile_all;

/* The pointer, or the thing that it has, over 4 x 3 cells. They get tiles of their own, which
 * are made from the tiles that are there and the picture. */
static void pointer_put(void)
{
    static u8 d[6];
    u8 x = L8D(0x8D23), y = L8D(0x8D24), w, h, i, j, r, k, v, m, sx, sy, shift = x & 7;
    u16 a, n, *cell, line_, under;
    u8 *q;

    if (B3(0xC890) & 0x80) {
        copy_orig(PAGE_B6, 0xF1B1 - 0xC000 + 6 * (u16)B3(0xC891), d, 6);
    } else {
        d[0] = 3;
        d[1] = 13;
        memcpy(d + 2, &B3(0xC8BC), 4);
    }
    w = d[0] - 1;
    h = d[1];
    copy_orig(PAGE_B6, (d[2] | d[3] << 8) - 0xC000, pix, w * h);
    if (w == 2) {                       /* a narrow picture has no mask: docs/map.md */
        for (r = 0; r < h; ++r) {
            q = pix + (r << 1);
            copy_orig(PAGE_LOW, 0x2100 + q[0], mask + (r << 1), 1);
            copy_orig(PAGE_LOW, 0x2200 + q[1], mask + (r << 1) + 1, 1);
            if (!q[0] && q[1])
                --mask[r << 1];
            if (!q[1] && q[0])
                mask[(r << 1) + 1] &= 0x7F;
        }
    } else {
        copy_orig(PAGE_B6, (d[4] | d[5] << 8) - 0xC000, mask, w * h);
    }
    sx = menu_col + (x >> 3);
    sy = menu_row + (y >> 3);
    n = T_POINTER;
    for (j = 0; j < 3; ++j)
        for (i = 0; i < 4; ++i, ++n) {
            if (sx + i >= COLS || sy + j >= ROWS)
                continue;
            cell = now + (u16)(sy + j) * COLS + sx + i;
            under = (*cell & 0xFF) | (*cell >> 8 & 1) << 8;
            a = TILES_AT - 0x4000 + (under << 5);
            ZXN_NEXTREGA(REG_MMU3, PAGE_MAP + (u8)(a >> 13));
            memcpy(tile, WIN3 + (a & 0x1FFF), 32);
            for (r = 0, q = tile; r < 8; ++r) {
                k = (j << 3) + r - (y & 7);
                v = 0;
                m = 0xFF;
                if (k < h) {
                    /* 8 pixels of the picture, moved by the shift */
                    line_ = i <= w && i ? pix[k * w + i - 1] << 8 : 0;
                    if (i < w)
                        line_ |= pix[k * w + i];
                    v = line_ >> shift;
                    line_ = i <= w && i ? mask[k * w + i - 1] << 8 : 0xFF00;
                    line_ |= i < w ? mask[k * w + i] : 0xFF;
                    m = line_ >> shift;
                }
                for (k = 0; k < 4; ++k, ++q, v <<= 2, m <<= 2) {
                    if (v & 0x80)
                        *q = *q & 0x0F | 0x60;
                    else if (!(m & 0x80))
                        *q = *q & 0x0F | 0x70;
                    if (v & 0x40)
                        *q = *q & 0xF0 | 0x06;
                    else if (!(m & 0x40))
                        *q = *q & 0xF0 | 0x07;
                }
            }
            a = TILES_AT - 0x4000 + (n << 5);
            ZXN_NEXTREGA(REG_MMU3, PAGE_MAP + (u8)(a >> 13));
            memcpy(WIN3 + (a & 0x1FFF), tile, 32);
            *cell = *cell & 0xFE00 | n & 0xFF | (n >> 8) << 8;
        }
}

/* --- all of it, once in a pass --------------------------------------------------------------------------------- */

static void window_put(const u16 *from, u8 across, u8 col, u8 row, const u8 *w)
{
    u8 y, x, sx, sy;

    for (y = 0; y < w[H]; ++y) {
        sy = row + w[Y] + y;
        if (w[Y] + y >= w[FULL_H] || sy >= ROWS)
            break;
        for (x = 0; x < w[W]; ++x) {
            sx = col + w[X] + x;
            if (w[X] + x < across && sx < COLS)
                now[(u16)sy * COLS + sx] = from[(u16)(w[Y] + y) * across + w[X] + x];
        }
    }
}

void panel_pass(void)
{
    static u8 w[7], text_w[7];
    static u16 letters[12 * 7];
    u16 i, *q;
    u8 which, y, x, c;

    which = menu_state & 7 ? 1 : menu_state & 0x38 ? 2 : 0;
    orig_in();
    i = L8D(0x8D23) | L8D(0x8D24) << 8;         /* the pointer */
    x = B3(0xC890);
    y = panel_now() | menu_changed | (which != was_open) | L8D(0x8D25);
    if (!y && (!which || ((menu_state == 3 || menu_state == 0x18) && was_steady && i == was_pointer && x == was_mode)))
        return;                         /* as in most passes */
    was_pointer = i;
    was_mode = x;
    was_steady = menu_state == 3 || menu_state == 0x18;
    was_open = L8D(0x8D25) ? 0xFF : which;
    for (i = 0; i < COLS * ROWS; ++i) {
        c = cells[i];
        now[i] = c == NONE ? CELL(T_CLEAR, 0) : CELL(c, inks[c]);
    }
    if (which) {
        orig_in();
        if (which != menu_which || menu_changed) {
            menu_which = which;
            menu_make();
            orig_in();
            menu_changed = 0;
        }
        i = which == 1 ? MENU1 : MENU2;
        memcpy(w, &B3(i), 7);
        i = W3(i + 11);
        menu_row = 1 + (u8)((i - 0x8D5D) >> 4);
        menu_col = w[COL];
        window_put(menu, menu_w, menu_col, menu_row, w);
        if (menu_state == 3 || menu_state == 0x18)
            pointer_put();
        orig_in();
    }
    menu_which = which;
    if (L8D(0x8D25)) {
        orig_in();
        if (box_text != was_text)
            message_make();
        letters_make(letters);
        memcpy(text_w, box_mem, 7);
        window_put(letters, 12, 3 + (text_w[COL] >> 1), 2, text_w);
    } else {
        was_text = NONE;
    }
    /* only what is another now */
    ZXN_NEXTREG(REG_MMU3, PAGE_MAP);
    i = 0;
    for (y = 0; y < ROWS; ++y) {
        q = (u16 *)WIN3 + (u16)(y + 4) * 40 + 4;
        for (x = 0; x < COLS; ++x, ++i, ++q)
            if (now[i] != shown[i]) {
                shown[i] = now[i];
                *q = now[i];
            }
    }
}

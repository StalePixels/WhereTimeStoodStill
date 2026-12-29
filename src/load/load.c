/* The start: the original's tiles, maps and people as the hardware wants them. */
#include <string.h>
#include <arch/zxn.h>

#include "../game.h"

#include "looks.h"

/* expand.asm */
extern u8 *x_dst;
extern const u8 *p_bits, *p_floor, *p_looks, *p_grain;
void paint_cell(void);                  /* a small tile of the scenery */
extern u8 f_pix, f_mask, f_was, f_colour;
void figure8(void);                     /* 8 pixels of someone */

/* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn. So each array
 * here has a pointer, and the code uses that. The plain form is the array alone. */
/* used: the large tiles that a map has, a bit for each. */
static u8 bits_all[33 * 5], room_all[511], bases_all[0x63], used_all[64], pix_all[3], mask_all[3];
static u8 *bits = bits_all, *used = used_all, *pix = pix_all, *mask = mask_all, *room = room_all, *bases = bases_all;
static u16 larges_all[256];
static u16 *larges = larges_all;

#define SMALL_AT    0xCD40              /* bank 4 */
#define SMALL_N     1624
#define LARGE_AT    0xC8F0              /* bank 0 */

static void page2(u8 page)
{
    ZXN_NEXTREGA(REG_MMU2, page);
}
static void page3(u8 page)
{
    ZXN_NEXTREGA(REG_MMU3, page);
}

/* A byte of a bank of the original, by its address and the first page of the bank. */
static u8 peek(u8 page, u16 a)
{
    a -= 0xC000;
    page3(page + (u8)(a >> 13));
    return WIN3[a & 0x1FFF];
}
static u16 peek2(u8 page, u16 a)
{
    u8 v = peek(page, a);

    return v | peek(page, a + 1) << 8;
}

/* The 16 small tiles of a large one, 4 across and 4 down: 5 bytes in a row, the first is empty. */
static void large_bits(u16 n, u8 *to)
{
    const u8 *t;
    u16 a;
    u8 i, k, v, low_ = n;

    if (!bases[0])
        for (i = 0; i < sizeof bases_all; ++i)
            bases[i] = peek(PAGE_B0, 0xE840 + i);
    if (low_ == 0xFF)
        --low_;
    t = n > 255 ? bases + 0x24 : bases;
    while (low_ >= t[0])
        t += 3;
    for (i = 0; i < 16; ++i) {
        v = peek(PAGE_B0, LARGE_AT + (n << 4) + i);
        a = (t[1] | t[2] << 8) + v;
        if (a >= SMALL_N)
            a = 0;
        a = SMALL_AT - 0xC000 + (a << 3);
        page3(PAGE_B4 + (u8)(a >> 13));
        a &= 0x1FFF;
        for (k = 0; k < 8; ++k)
            to[(i & 0xFC) * 10 + (i & 3) + 1 + k * 5] = WIN3[a + k];
    }
}

/* Every large tile in colour, 1024 bytes each: its 16 small tiles one after the other. */
static void scenery(void)
{
    u8 *table = (u8 *)(((u16)room + 255) & 0xFF00);
    const u8 *floor;
    u16 n;
    u8 look = 0, i, x, y;

    p_looks = table;
    memcpy(table + 16, looks[0], 16);
    for (n = 0; n < 512; ++n) {
        while (look + 1 < LOOKS_N && look_first[look + 1] <= n)
            ++look;
        if (!(used[n >> 3] & 1 << ((u8)n & 7)))
            continue;
        memcpy(table, looks[look_of[look]], 16);
        large_bits(n, bits + 5);
        page3(PAGE_GROUND + (u8)(n >> 6));
        floor = WIN3 + ((n & 63) << 7);
        page2(PAGE_TILES + (u8)(n >> 3));
        x_dst = WIN2 + ((n & 7) << 10);
        for (i = 0; i < 16; ++i) {
            x = i & 3;
            y = (i & 0xFC) << 1;
            p_bits = bits + 5 + y * 5 + x + 1;
            p_floor = floor + (y << 2) + x;
            p_grain = texture + ((u16)y << 3) + (x << 1);
            paint_cell();
        }
    }
}

/* --- the maps -------------------------------------------------------------------------------------- */

static void numbers_of(u8 map)
{
    u16 a = peek2(PAGE_B0, 0xE8A3 + ((u16)map << 2)), i;
    u8 last = peek(PAGE_B0, a++), v, n;

    memset(larges, 0, sizeof larges_all);
    i = 0;
    for (;;) {
        v = peek(PAGE_B0, a);
        n = peek(PAGE_B0, a + 1);
        if (n == 0xFF)
            break;
        a += 2;
        do {
            if (i < 256)
                larges[i] = i > last ? 256 + v : v;
            ++i;
            ++v;
        } while (--n);
    }
    larges[0] = 4;
}

/* The big tables of a map can be in low memory too. */
static u8 peek7(u16 a)
{
    if (a >= 0xC000)
        return peek(PAGE_B7, a);
    if (a < 0x6000)
        return 0;
    a -= 0x6000;
    page3(PAGE_LOW + (u8)(a >> 13));
    return WIN3[a & 0x1FFF];
}

static void map_make(u8 map)
{
    u16 a, at, *to, g, n;
    u8 count, v, k, x, y, w, h, i, j;
    s8 gx, gy;

    numbers_of(map);
    a = peek2(PAGE_B7, 0xDB00 + ((u16)map << 1));
    a += 1 + ((u16)peek7(a) << 3);
    a += 1 + ((u16)peek7(a) << 2);
    page2(PAGE_MAPS + (map >> 1));
    to = (u16 *)(WIN2 + (map & 1 ? 0x1000 : 0));
    memset(to, 0, 4096);
    for (at = 0; at < 2048;) {
        v = peek7(a++);
        count = 1;
        if (v == 0xFF) {
            if (a >= 0xFFFE)            /* map 14 goes on in the ROM */
                break;
            count = peek7(a++);
            v = peek7(a++);
        }
        do {
            to[at++] = larges[v];
            used[larges[v] >> 3] |= 1 << ((u8)larges[v] & 7);
        } while (--count && at < 2048);
        if (!a)
            break;
    }
    a = peek2(PAGE_B6, 0xC76A + ((u16)map << 1));
    for (count = peek(PAGE_B6, a++); count; --count) {
        gx = peek(PAGE_B6, a++);
        gy = peek(PAGE_B6, a++);
        v = peek(PAGE_B6, a++);
        if (v & 0x80)
            v = peek(PAGE_B6, a++);
        g = peek2(PAGE_B6, 0xD482 + ((u16)v << 1));
        g += 1 + peek(PAGE_B6, g);
        g += 1 + peek(PAGE_B6, g);
        k = peek(PAGE_B6, g++);
        w = peek(PAGE_B6, g++);
        h = peek(PAGE_B6, g++);
        numbers_of(k);
        for (j = 0; j < h; ++j)
            for (i = 0; i < w; ++i) {
                v = peek(PAGE_B6, g++);
                x = gx + i;
                y = gy + j;
                if (v && x < 64 && y < 32) {
                    n = ((u16)y << 6) + x;
                    to[n] = larges[v];
                    used[larges[v] >> 3] |= 1 << ((u8)larges[v] & 7);
                }
            }
    }
}

/* --- people ------------------------------------------------------------------------------------------ */

static const u8 first_page[8] = { PAGE_B0, PAGE_B1, 0, PAGE_B3, PAGE_B4, 0, PAGE_B6, PAGE_B7 };
static const u8 counts_all[KINDS] = { 30, 30, 28, 28, 26, 17, 4, 19, 24, 24, 18, 7, 20 };
static const u8 *counts = counts_all;

/* The colour of a row, for someone who stands: hair, skin, shirt, trousers, boots. A colour is
 * a pair, and the second one is for the edge where the light comes from. */
enum { HAIR = 4, SKIN = 6, SHIRT = 8, LEGS = 10, BOOTS = 12 };

static u8 row_colour(u8 kind, u8 y, u8 h)
{
    if (kind > 4 || h < 26)
        return SHIRT;
    y = ((u16)y << 5) / h;
    return y < 4 ? HAIR : y < 8 ? SKIN : y < 18 ? SHIRT : y < 28 ? LEGS : BOOTS;
}

/* Every picture as 6 patterns with 16 colours: 2 across and 3 down. 3 is transparent. */
static void figures(void)
{
    static u8 e[6];
    u16 number = 0, table, p, m;
    u8 kind, n, i, w, h, page, y, c;
    u8 *to;

    for (kind = 0; kind < KINDS; ++kind) {
        kind_first[kind] = number;
        if (kind == KINDS - 1) {        /* the things */
            page = PAGE_B6;
            table = 0xF1B1;
        } else {
            p = 0xEAC8 + 5 * kind;
            page = first_page[peek(PAGE_B3, p)];
            table = peek2(PAGE_B3, p + 1);
        }
        for (n = counts[kind]; n; --n, ++number, table += 6) {
            for (i = 0; i < 6; ++i)
                e[i] = peek(page, table + i);
            w = e[0] - 1;
            h = e[1];
            p = e[2] | e[3] << 8;
            m = e[4] | e[5] << 8;
            figs[number].w = w << 3;
            figs[number].h = h;
            page2(PAGE_FIGS + (u8)(number / 10));
            to = WIN2 + (number % 10) * FIG_SIZE;
            memset(to, 0x33, FIG_SIZE);
            for (y = 0; y < h && y < 48; ++y) {
                c = row_colour(kind, y, h);
                for (i = 0; i < w; ++i) {
                    pix[i] = peek(page, p++);
                    if (w == 3)
                        mask[i] = peek(page, m++);
                }
                if (w == 2) {
                    /* A narrow picture has no mask. The original makes one from the first and the
                     * last pixel of the row, with two tables, and so does this */
                    page3(PAGE_LOW + 1);
                    mask[0] = WIN3[0x100 + pix[0]];
                    mask[1] = WIN3[0x200 + pix[1]];
                    if (!pix[0] && pix[1])
                        --mask[0];
                    if (!pix[1] && pix[0])
                        mask[1] &= 0x7F;
                }
                f_was = 0;
                f_colour = c;
                for (i = 0; i < w; ++i) {
                    x_dst = to + ((u16)((y >> 4 << 1) + (i >> 1)) << 7) + ((y & 15) << 3) + ((i & 1) << 2);
                    f_pix = pix[i];
                    f_mask = mask[i];
                    figure8();
                }
            }
        }
    }
    kind_first[KINDS] = number;
}

void load_all(void)
{
    u8 i;

    for (i = 1; i < 15; ++i)
        if (i != 12)
            map_make(i);
    scenery();
    figures();
    arg[0] = 0;
}

/* The start: the choice of the controls, as in the original, with its title and its letters. */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "panel.h"

/* Tiles, before the panel has its own. */
#define T_FONT  0                       /* 41 letters: 0xB131 */
#define T_LOGO  48                      /* 17 x 7 */
#define FONT    0xB131
#define LOGO    0xB259                  /* 5 strips: width in bytes, height, rows */
#define G_CYAN  5
#define G_YELLOW 6
#define G_RED   2

static u16 low_at(u16 a)
{
    u8 v[2];

    copy_orig(PAGE_LOW, a - 0x6000, v, 2);
    return v[0] | v[1] << 8;
}
static u8 low1(u16 a)
{
    return (u8)low_at(a);
}

static void put(u8 col, u8 row, u16 tile, u8 group)
{
    ZXN_NEXTREG(REG_MMU3, PAGE_MAP);
    ((u16 *)WIN3)[(u16)(row + 4) * 40 + col + 4] = tile | (u16)group << 12;
}

static void clear(void)
{
    u16 i;

    ZXN_NEXTREG(REG_MMU3, PAGE_MAP);
    for (i = 0; i < 40 * 32; ++i)
        ((u16 *)WIN3)[i] = T_FONT + 35;
}

/* n lines of text: a screen address, a length, letters. */
static void lines(u16 a, u8 n, u8 group)
{
    u16 p;
    u8 k, col, row;

    for (; n; --n) {
        p = low_at(a);
        col = p & 31;
        row = (u8)(p >> 8) & 0x18 | (u8)(p >> 5) & 7;
        for (k = low1(a + 2), a += 3; k; --k, ++a, ++col)
            put(col, row, T_FONT + low1(a), group);
    }
}

static void tiles(void)
{
    static u8 b[8];
    static u8 strip[7][8];
    u16 a = LOGO, t;
    u8 i, s, w, h, x, y;

    for (i = 0; i < 41; ++i) {
        copy_orig(PAGE_LOW, FONT - 0x6000 + 8 * (u16)i, b, 8);
        tile_put(T_FONT + i, b, 0);
    }
    for (s = 0, i = 0; s < 5; ++s) {
        w = low1(a);
        h = low1(a + 1);
        a += 2;
        for (x = 0; x < w; ++x, ++i) {
            memset(strip, 0, sizeof strip);
            for (y = 0; y < h && y < 56; ++y)
                strip[y >> 3][y & 7] = low1(a + (u16)y * w + x);
            for (y = 0; y < 7; ++y) {
                t = T_LOGO + (u16)y * 17 + i;
                tile_put(t, strip[y], 0);
            }
        }
        a += (u16)w * h;
    }
}

static void logo(void)
{
    u8 x, y;

    for (y = 0; y < 7; ++y)
        for (x = 0; x < 17; ++x)
            put(7 + x, y, T_LOGO + (u16)y * 17 + x, G_YELLOW);
}

static u8 keys(u8 port)
{
    return ~z80_inp((u16)port << 8 | 0xFE) & 31;
}

static void none_down(void)
{
    while (~z80_inp(0x00FE) & 31)
        ;
    wait_frames(3);
}

/* Yes or no, in the original's words. */
static u8 sure(void)
{
    u8 v = 2;

    lines(0xAEFD, 1, G_YELLOW);
    none_down();
    while (v == 2) {
        if (keys(0xDF) & 16)
            v = 1;                      /* Y */
        else if (keys(0x7F) & 8)
            v = 0;                      /* N */
    }
    lines(0xAEEB, 1, G_YELLOW);
    none_down();
    return v;
}

/* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn. So each array
 * here has a pointer, and the code uses that. The plain form is the array alone. */
static const u8 ports_all[8] = { 0xF7, 0xEF, 0xFB, 0xDF, 0xFD, 0xBF, 0xFE, 0x7F };
static const u8 *ports = ports_all;

/* The player presses five keys. */
static void choose_keys(void)
{
    u8 n, row = 0, v, bit_, i, col, line_, c;
    u16 p;

    do {
        clear();
        lines(0xAF61, 6, G_CYAN);
        for (n = 0; n < 5;) {
            none_down();
            do {
                for (row = 0; row < 8; ++row)
                    if ((v = keys(ports[row])) != 0)
                        break;
            } while (row == 8);
            for (bit_ = 0; !(v >> bit_ & 1); ++bit_)
                ;
            for (i = 0; i < n; ++i)
                if (control_keys[i][0] == ports[row] && control_keys[i][1] == 1 << bit_)
                    break;
            if (i < n)
                continue;
            control_keys[n][0] = ports[row];
            control_keys[n][1] = 1 << bit_;
            p = low_at(0xAFE2 + ((u16)n << 1));
            col = p & 31;
            line_ = (u8)(p >> 8) & 0x18 | (u8)(p >> 5) & 7;
            c = low1(0xAFBA + 5 * (u16)row + bit_);
            if (c & 0x80) {             /* a name: a length, then letters */
                p = 0xAFA2 + (c & 0x7F);
                for (i = low1(p++); i; --i)
                    put(col++, line_, T_FONT + low1(p++), G_YELLOW);
            } else {
                put(col, line_, T_FONT + c, G_YELLOW);
            }
            ++n;
        }
        wait_frames(50);
    } while (!sure());
}

static void page(void)
{
    u16 a = 0xB0E0;
    u8 i;

    clear();
    logo();
    lines(a, 1, G_RED);
    a += 3 + low1(a + 2);
    for (i = 0; i < 5; ++i) {
        lines(a, 1, i == control_kind ? G_YELLOW : G_CYAN);
        a += 3 + low1(a + 2);
    }
}

void title_run(void)
{
    u8 v, i;

    tiles();
    clear();
    panel_look();
    page();
    panel_on();
    for (;;) {
        none_down();
        do
            v = keys(0xF7) & 15 | (keys(0xEF) & 1) << 4;
        while (!v);
        if (v & 16) {
            if (sure()) {
                if (control_kind == 1)
                    choose_keys();
                break;
            }
        } else {
            for (i = 1; !(v & 1); v >>= 1)
                ++i;
            control_kind = i;
        }
        page();
    }
    clear();
}

/* What is nearer than someone hides him. The masks of this map are in PAGE_MASKS: their number,
 * then 8 bytes each: mask, low and high column, low and high row, x, y, height. */
#include <string.h>
#include <arch/zxn.h>

#include "view.h"

#define B4(a) ((const u8 *)((u16)(a) - 0x8000))         /* bank 4 at 0x4000 */
#define LARGES  0xC2C0                  /* 4 x 4 numbers of shapes */
#define SHAPES  0xF678                  /* 8 bytes. 1: nothing hides this pixel */
#define TABLE   0xFE28                  /* the address of each mask: width in cells, then large tiles */

u8 mask_x, mask_y, mask_h;
/* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn. So each array
 * here has a pointer, and the code uses that. The plain form is the array alone. */
static u8 cover_all[6][64], which_all[MASKS_MOST];
u8 (*cover)[64] = cover_all;
static u8 *which = which_all;

/* The masks that hide someone at mask_x, mask_y, mask_h in these cells. */
u8 masks_find(near_t *to, u8 x0, u8 x1, u8 y0, u8 y1)
{
    const u8 *m = WIN3 + 8;
    u16 n, a;
    u8 got = 0, i, high = mask_h ? mask_h - 1 : 0;

    ZXN_NEXTREG(REG_MMU3, PAGE_MASKS);
    for (n = *(const u16 *)WIN3; n; --n, m += 8)
        if (m[1] <= x1 && m[2] >= x0 && m[3] <= y1 && m[4] >= y0 && mask_x > m[5] && mask_y >= m[6] && high < m[7]) {
            which[got] = m[0];
            to[got].x0 = m[1];
            to[got].x1 = m[2];
            to[got].y0 = m[3];
            to[got].y1 = m[4];
            if (++got == MASKS_MOST)
                break;
        }
    ZXN_NEXTREG(REG_MMU3, PAGE_B4_2);
    for (i = 0; i < got; ++i) {
        ZXN_NEXTREG(REG_MMU2, PAGE_B4);
        a = *(const u16 *)B4(TABLE + ((u16)which[i] << 1));
        to[i].across = *B4(a) >> 2;
        to[i].larges = B4(a + 1);
    }
    return got;
}

u8 cover_make(const near_t *n, u8 count, u8 x, u8 y)
{
    const u8 *large;
    u8 c, r, c0, c1, r0, r1, some = 0, mx, my, v;

    ZXN_NEXTREG(REG_MMU2, PAGE_B4);
    ZXN_NEXTREG(REG_MMU3, PAGE_B4_2);
    for (; count; --count, ++n) {
        if (n->x0 > (u8)(x + 5) || n->x1 < x || n->y0 > (u8)(y + 7) || n->y1 < y)
            continue;
        if (!some) {
            some = 1;
            memset(cover, 0xFF, sizeof cover_all);
        }
        c0 = n->x0 > x ? n->x0 - x : 0;
        c1 = n->x1 < (u8)(x + 5) ? n->x1 - x : 5;
        r0 = n->y0 > y ? n->y0 - y : 0;
        r1 = n->y1 < (u8)(y + 7) ? n->y1 - y : 7;
        for (r = r0; r <= r1; ++r) {
            my = y + r - n->y0;
            large = n->larges + (u8)(my >> 2) * n->across;
            for (c = c0; c <= c1; ++c) {
                mx = x + c - n->x0;
                v = *B4(LARGES + ((u16)large[mx >> 2] << 4) + ((my & 3) << 2) + (mx & 3));
                if (v)
                    cover_and(cover[c] + (r << 3), B4(SHAPES + ((u16)v << 3)));
            }
        }
    }
    return some;
}

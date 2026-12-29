/* One of the 13 maps: the plan of its ground, its walls, and the masks of what can hide
 * someone. The scenery and the masks are the view's.
 *
 * map_unpack needs the original's banks 1, 3, 6 and 7. B6 and B7 are apart from the others:
 * see far_read. */
#include "rules.h"

/* n bytes of bank 6 or 7 of the original. main memory has it on the Next. */
void far_read(u8 bank, u16 from, u8 *to, u8 n);

static u16 far_word(u8 bank, u16 a)
{
    u8 v[2];

    far_read(bank, a, v, 2);
    return v[0] | v[1] << 8;
}

/* The plan: 64 x 64 bytes to 1:0xC000. Bit 7 is a count for the byte after it. */
static void plan_unpack(void)
{
    u16 p = 0xD000 + ((u16)map_now << 2), to = 0xC000;
    u8 n, v;

    plan_x = B1(p + 2);
    plan_y = B1(p + 3);
    p = W1(p);
    while (to < 0xD000) {
        n = 1;
        v = B1(p++);
        if (v & 0x80) {
            n = v & 0x7F;
            v = B1(p++);
        }
        for (; n && to < 0xD000; --n)
            B1(to++) = v;
    }
}

/* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn. So each array
 * here has a pointer, and the code uses that. The plain form is the array alone. */
static u8 b_all[12];
static u8 *b = b_all;

/* 0x87CF. mask is called with each mask: number, low and high column, low and high row,
 * x, y, height. */
void map_unpack(void (*mask)(const u8 *m))
{
    u16 p, g, w = 0xC000;
    u8 n, i, k, cx, cy, x, y, h, x4, y4;

    plan_unpack();
    walls = 0;
    p = far_word(7, 0xDB00 + (map_now << 1));
    far_read(7, p++, &n, 1);
    for (; n; --n, p += 8) {
        far_read(7, p, b, 8);
        mask(b);
    }
    far_read(7, p++, &n, 1);
    for (; n; --n, p += 4, ++walls) {
        far_read(7, p, b, 4);
        for (i = 0; i < 4; ++i)
            B3(w++) = b[i];
    }
    /* the trees and rocks have theirs, from where each one stands */
    p = far_word(6, 0xC76A + (map_now << 1));
    far_read(6, p++, &n, 1);
    for (; n; --n) {
        far_read(6, p, b, 4);
        cx = b[0];
        cy = b[1];
        x = cx << 1;
        y = cy << 2;
        h = 0;
        k = y + x;
        if (b[2] & 0x80) {
            h = b[2] & 0x7F;
            /* the height comes off both axes */
            k += h;
            y4 = y + h;
        } else {
            y4 = y;
        }
        x4 = -k;
        y4 = -y4 + x + 0x80;
        k = b[2] & 0x80 ? b[3] : b[2];
        p += b[2] & 0x80 ? 4 : 3;
        g = far_word(6, 0xD482 + ((u16)k << 1));
        far_read(6, g++, &i, 1);
        for (; i; --i) {
            far_read(6, g++, &k, 1);
            far_read(6, 0xDDD4 + ((u16)k << 3), b, 8);
            b[1] += cx << 2;
            y = b[2];
            b[2] = y + (cx << 2);
            if (b[2] < y)
                b[2] = 0xFF;
            b[3] += cy << 2;
            b[4] += cy << 2;
            b[5] += x4;
            b[6] += y4;
            b[7] += h << 1;
            mask(b);
        }
        far_read(6, g++, &i, 1);
        for (; i; --i, ++walls) {
            far_read(6, g++, &k, 1);
            far_read(6, 0xDF24 + ((u16)k << 2), b, 4);
            B3(w++) = b[0] + x4;
            B3(w++) = b[1] + x4;
            B3(w++) = b[2] + y4;
            B3(w++) = b[3] + y4;
        }
    }
}

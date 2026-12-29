/* Those who are not near the window go along their paths, one after the other. */
#include "rules.h"

#define PEOPLE  46
#define PERSON(n) (0xEB05 + ((u16)(n) << 3))    /* who, does, map, x, y, height, path, step */
#define HOMES   0xECC9                          /* map, x, y, from person 40 on */
#define turn    B3(0xEAC6)

static u8 goes(u8 v, u8 to)
{
    if (v > to)
        return v - to < 4 ? to : v - 4;
    return to - v < 4 ? to : v + 4;
}

/* The same for the maps above and below. 0xE336 */
static void crosses_rows(u16 p)
{
    s16 v = 0xC0 - ((B3(p + 3) + B3(p + 4) + B3(p + 5)) >> 1);
    u8 l = v;
    s8 by;
    u8 far_ = 0x6C;

    if (here == map_now)
        by = v < 0 ? -1 : l >= 0x80;
    else if ((u8)(here - 4) == map_now)
        by = l < 0x14 ? -1 : l >= 0x6D;
    else
        by = v < 0 ? -1 : l >= 0x6D;
    if (by) {
        if (by < 0)
            far_ = -far_;
        B3(p + 2) += by << 2;
        B3(p + 3) += far_;
        B3(p + 4) += far_;
    }
}

static void crosses(u16 p)                      /* 0xE316 */
{
    s16 v = 0x80 + B3(p + 4) - B3(p + 3);
    u8 l = v;
    s8 by = 0;
    u8 far_ = 0x72;

    if (here == map_now) {
        by = v < 0 ? -1 : v > 255;
    } else if ((u8)(here - 1) == map_now) {
        by = l < 0x1C ? -1 : l >= 0xE4;
    } else {
        by = v < 0 ? -1 : l >= 0xE5;
    }
    if (by) {
        if (by < 0)
            far_ = -far_;
        B3(p + 2) += by;
        B3(p + 3) += far_;
        B3(p + 4) -= far_;
    }
    crosses_rows(p);
}

void people_travel(void)
{
    u16 p;
    u8 does, x, y;

    if (++turn == PEOPLE)
        turn = 0;
    p = PERSON(turn);
    does = B3(p + 1);
    if (does & 0x80)
        return;
    here = B3(p + 2);
    does &= 15;
    if (does == DOES_FOLLOW && !B3(p + 6)) {
        x = B3(0xDB05);
        y = B3(0xDB06);
        if (here == map_now && (u8)(y - B3(p + 4) + 0x2F) < 0x5F && (u8)(x - B3(p + 3) + 0x2F) < 0x5F) {
            aim[1] = x;
            aim[2] = y;
            goto go;
        }
        path_nearest(p);
    } else if (does >= 8) {
        return;
    }
    if (turn == 3 && B3(p + 6) == 1 && B3(p + 7) == 4)
        B3(p + 6) = 0;
    if (!B3(p + 6))
        return;
    if (path_aim(B3(p + 6), B3(p + 7))) {
        if (turn < 40) {
            /* he turns round */
            if ((B3(p + 6) ^= 0x80) & 0x80)
                --B3(p + 7);
            else
                ++B3(p + 7);
        } else {
            u16 s = HOMES + 3 * (turn - 40);

            B3(p + 7) = 0;
            B3(p + 2) = B3(s);
            B3(p + 3) = B3(s + 1);
            B3(p + 4) = B3(s + 2);
        }
        return;
    }
go:
    x = B3(p + 3);
    y = B3(p + 4);
    B3(p + 3) = goes(x, aim[1]);
    B3(p + 4) = goes(y, aim[2]);
    does = x == aim[1] && y == aim[2];
    crosses(p);
    if (does) {
        if (B3(p + 6) & 0x80)
            --B3(p + 7);
        else
            ++B3(p + 7);
    }
}

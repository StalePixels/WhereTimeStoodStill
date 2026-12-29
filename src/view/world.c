/* The plateau on Layer 2. The picture of 256 x 192 is a window of it that wraps, and only the
 * columns and rows that are new are drawn. */
#include <string.h>
#include <arch/zxn.h>

#include "view.h"

u16 cam_x, cam_y, from_x, from_y, to_x, to_y;
static u8 have;
static u16 x0, x1, y0, y1;              /* the cells that are drawn. x1 and y1 are the last */

/* n cells to the right of x, y or down from it. What is over the edge of this map comes from the
 * next one: just after a crossing the window still shows where it was. */
static void cells(u16 x, u16 y, u8 n, u8 down)
{
    u16 v, dx = x - MAP_W * (u16)(map_now & 3), dy = y - MAP_H * (u16)(map_now >> 2);
    const u16 *map;
    u8 lx = (u8)x & 31, ly = y % 24, m, tx, ty;

    for (; n; --n) {
        m = map_now;
        tx = dx;
        ty = dy;
        if (dx >> 8) {
            if (dx & 0x8000) {
                --m;
                tx += MAP_W;
            } else {
                ++m;
                tx -= MAP_W;
            }
        }
        if (dy > 127) {
            if (dy & 0x8000) {
                m -= 4;
                ty += MAP_H;
            } else {
                m += 4;
                ty -= MAP_H;
            }
        }
        if (m < 16) {
            ZXN_NEXTREGA(REG_MMU3, PAGE_MAPS + (m >> 1));
            map = (const u16 *)(WIN3 + (m & 1 ? 0x1000 : 0));
            v = map[((u16)(ty >> 2) << 6) + (tx >> 2)];
            ZXN_NEXTREGA(REG_MMU3, PAGE_TILES + (u8)(v >> 3));
            b_src = WIN3 + ((v & 7) << 10) + ((u16)(u8)(((ty & 3) << 2) + (tx & 3)) << 6);
            ZXN_NEXTREGA(REG_MMU2, PAGE_L2 + (ly >> 2));
            b_dst = WIN2 + ((u16)(ly & 3) << 11) + (lx << 3);
            cell_copy();
        }
        if (down) {
            ++dy;
            if (++ly == 24)
                ly = 0;
        } else {
            ++dx;
            lx = lx + 1 & 31;
        }
    }
}

static void need(u16 a0, u16 a1, u16 b0, u16 b1)
{
    u16 i;

    if (!have || a0 > x1 || a1 < x0 || b0 > y1 || b1 < y0) {
        for (i = b0; i <= b1; ++i)
            cells(a0, i, a1 - a0 + 1, 0);
    } else {
        for (i = a0; i <= a1; ++i)
            if (i < x0 || i > x1)
                cells(i, b0, b1 - b0 + 1, 1);
        for (i = b0; i <= b1; ++i)
            if (i < y0 || i > y1)
                cells(a0, i, a1 - a0 + 1, 0);
    }
    have = 1;
    x0 = a0;
    x1 = a1;
    y0 = b0;
    y1 = b1;
}

/* All that the window can show between its two places. */
void world_follow(void)
{
    u16 left = from_x < to_x ? from_x : to_x, right = from_x < to_x ? to_x : from_x;
    u16 top = from_y < to_y ? from_y : to_y, low_ = from_y < to_y ? to_y : from_y;

    need(left >> 3, (right + VIEW_W - 1) >> 3, top >> 3, (low_ + VIEW_H - 1) >> 3);
}

void world_scene(void)
{
    have = 0;
    world_follow();
}

/* While the beam is outside the window. */
void world_scroll(void)
{
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_X, (u8)(cam_x - VIEW_X));
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_Y, (u8)((u16)(cam_y + 192 - VIEW_Y) % 192));
}

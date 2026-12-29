/* The view: a new place, a pass, a picture. */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "view.h"
#include "colours.h"

static u8 fresh, light_now;

/* Two tones each of hair, skin, shirt, trousers and boots: RRRGGGBB. */
static const u8 people_all[12][10] = {
    { 0x64, 0x8D, 0xD5, 0xFA, 0x88, 0xAD, 0x6D, 0x92, 0x24, 0x49 },     /* Jarret: leather and khaki */
    { 0xF4, 0xFD, 0xF1, 0xFA, 0xE6, 0xF3, 0xD5, 0xFA, 0xC0, 0xE4 },     /* Gloria: fair, in pink */
    { 0x20, 0x44, 0xD5, 0xFA, 0x13, 0x5B, 0x0A, 0x2F, 0x24, 0x49 },     /* Dirk: blue */
    { 0xB6, 0xFF, 0xF1, 0xFA, 0xDB, 0xFF, 0xB6, 0xDB, 0x64, 0x88 },     /* Clive: a white suit */
    { 0x00, 0x24, 0x84, 0xAC, 0x84, 0xAC, 0xD4, 0xF9, 0x84, 0xAC },     /* natives */
    { 0x50, 0x9D, 0x50, 0x9D, 0x50, 0x9D, 0x50, 0x9D, 0x50, 0x9D },     /* the snake, the large animals */
    { 0x91, 0xFE, 0x91, 0xFE, 0x91, 0xFE, 0x91, 0xFE, 0x91, 0xFE },      /* things */
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x8D, 0xFA, 0x8D, 0xFA, 0x8D, 0xFA, 0x8D, 0xFA, 0x8D, 0xFA },     /* the one that flies */
    { 0x64, 0xB1, 0x64, 0xB1, 0x64, 0xB1, 0x64, 0xB1, 0x64, 0xB1 },     /* boars */
    { 0x6D, 0xDB, 0x6D, 0xDB, 0x6D, 0xDB, 0x6D, 0xDB, 0x6D, 0xDB },     /* animals with armour */
    { 0x92, 0xDA, 0x92, 0xDA, 0x92, 0xDA, 0x92, 0xDA, 0x92, 0xDA }      /* rocks */
};
static const u8 (*people)[10] = people_all;      /* WORKAROUND(z88dk #3217): the array alone, which warns in a bank */

static void to_set(void)
{
    from_x = to_x;
    from_y = to_y;
    to_x = ((MAP_W * (u16)(map_now & 3) + L96(0x9633)) << 3) + (L96(0x9631) ? 4 : 0);
    to_y = ((MAP_H * (u16)(map_now >> 2) + L96(0x9634)) << 3) + L96(0x9632);
}

static void clip(u8 reg, u8 xa, u8 xb, u8 ya, u8 yb)
{
    switch (reg) {
    case 0:
        ZXN_NEXTREGA(REG_CLIP_WINDOW_LAYER_2, xa);
        ZXN_NEXTREGA(REG_CLIP_WINDOW_LAYER_2, xb);
        ZXN_NEXTREGA(REG_CLIP_WINDOW_LAYER_2, ya);
        ZXN_NEXTREGA(REG_CLIP_WINDOW_LAYER_2, yb);
        break;
    default:
        ZXN_NEXTREGA(REG_CLIP_WINDOW_SPRITES, xa);
        ZXN_NEXTREGA(REG_CLIP_WINDOW_SPRITES, xb);
        ZXN_NEXTREGA(REG_CLIP_WINDOW_SPRITES, ya);
        ZXN_NEXTREGA(REG_CLIP_WINDOW_SPRITES, yb);
    }
}

/* By day the colours are as they are. At dusk they are warmer, at night dark and blue, and
 * when the bomb goes off white. */
static u8 lit(u8 rgb)
{
    u8 r = rgb >> 5, g = rgb >> 2 & 7, b = rgb & 3;

    switch (light_now & 0x3F) {
    case 7:
        break;
    case 6:
        g = (g * 6) >> 3;
        b >>= 1;
        break;
    case 0x38:
        r = 7 - (r >> 1);
        g = 7 - (g >> 1);
        b = 3;
        break;
    default:
        r = (r * 3) >> 3;
        g = (g * 4) >> 3;
        b = (b >> 1) + 1;
    }
    return r << 5 | g << 2 | b;
}

void view_light(void)
{
    u16 i;
    u8 k;

    if (colour == light_now)
        return;
    light_now = colour;
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    for (i = 0; i < COLOURS_N; ++i) {
        k = lit(colours[i][0]);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, k);
        k = light_now == 7 ? colours[i][1] : k & 1;
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, k);
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_SPRITES_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    for (i = 0; i < 256; ++i) {
        k = i & 15;
        if ((i >> 4) == 7 || i >= 12 * 16)      /* shots and the rope */
            k = k == 1 ? 0xF4 : k == 2 ? 0xFF : k == 3 ? 0xE3 : k == 4 ? 0x8C : 0;
        else
            k = k < 4 || k > 13 ? k == 3 ? 0xE3 : 0 : lit(people[i >> 4][k - 4]);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, k);
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0);
}

void view_start(void)
{
    light_now = 0xFF;
    view_light();
    figures_start();
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 7);
    clip(0, VIEW_X, (u8)(VIEW_X + VIEW_W - 1), VIEW_Y, (u8)(VIEW_Y + VIEW_H - 1));
    clip(1, VIEW_X, (u8)(VIEW_X + VIEW_W - 1), VIEW_Y, (u8)(VIEW_Y + VIEW_H - 1));
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, 0xE3);
    ZXN_NEXTREGA(REG_SPRITE_LAYER_SYSTEM, RSLS_SPRITES_VISIBLE | (4 << 2));      /* the tilemap, then sprites, then Layer 2 */
    z80_outp(0x123B, 2);
}

void view_frame(void)
{
    u8 part = arg[0];

    cam_x = from_x + (((s16)(to_x - from_x) * part) >> 4);
    cam_y = from_y + (((s16)(to_y - from_y) * part) >> 4);
    figures_make(part);
}

void view_send(void)
{
    world_scroll();
    figures_send();
    view_light();
}

void view_pass(void)
{
    static u8 was_map;

    to_set();
    if (map_now != was_map) {           /* the scenery differs a little where two maps meet */
        was_map = map_now;
        world_scene();
    } else {
        world_follow();
    }
    figures_list(fresh);
    fresh = 0;
}

void view_scene(void)
{
    to_set();
    from_x = to_x;
    from_y = to_y;
    world_scene();
    figures_list(1);
    arg[0] = 16;
    view_frame();
    wait_frames(1);
    view_send();
}

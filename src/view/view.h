#ifndef VIEW_H_
#define VIEW_H_
#include "../game.h"

/* The window on the plateau in pixels: of this picture, before the pass and after it. The
 * plateau is all maps together, map 0 at 0, 0. */
extern u16 cam_x, cam_y, from_x, from_y, to_x, to_y;

void world_scene(void);
void world_follow(void);
void world_scroll(void);
void figures_list(u8 fresh);
void figures_make(u8 part);
void figures_send(void);
void figures_start(void);

/* What is nearer than someone hides him: trees, rocks, huts. mask.c */
#define MASKS_MOST 6
typedef struct {
    u8 x0, x1, y0, y1, across;  /* cells of the map, and the large tiles in a row of it */
    const u8 *larges;           /* in bank 4 of the original, which is in MMU2 and MMU3 */
} near_t;
extern u8 mask_x, mask_y, mask_h;
u8 masks_find(near_t *to, u8 x0, u8 x1, u8 y0, u8 y1);
u8 cover_make(const near_t *n, u8 count, u8 x, u8 y);   /* fills cover from cell x, y on. 0: nothing */
extern u8 (*cover)[64];         /* 6 columns of 8 cells. 1: nothing hides this pixel */

/* blit.asm */
extern const u8 *b_src;
extern u8 *b_dst;
extern u8 b_shift, b_flip;
extern const u8 *b_cover;
void cell_copy(void);           /* 8 x 8 from a tile of 64 bytes to Layer 2 */
void cover_and(u8 *dst, const u8 *src) __z88dk_callee;      /* 8 bytes */
void tile_cover(void);          /* a sprite of 16 x 16 without what b_cover hides */
#endif

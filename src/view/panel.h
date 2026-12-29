/* The tilemap: the frame, the panel, the menus and the messages. */
#ifndef PANEL_H
#define PANEL_H
#include "../game.h"

#define PAGE_MAP    10                  /* the map at 0x4000, then the tiles to the end of page 11 */
#define TILES_AT    0x4A00

/* Tiles of 32 bytes */
#define T_PANEL     0                   /* 157 of the original's: 0:0xED25 */
#define T_CLEAR     157
#define T_PLAIN     158                 /* the ground of a menu */
#define T_MENU      160                 /* 113 of the original's: 3:0xD218 */
#define T_THINGS    273                 /* 10 of 3 x 2 */
#define T_TEXT      333                 /* 12 x 7: the message */
#define T_POINTER   417                 /* 4 x 3: the pointer and what is under it. 432 is the end */

/* Colour groups of the tilemap palette. 0 to 7: ink of the Spectrum on black. 8 to 15: on white. */
#define G_MENU      9
#define G_TEXT      10
#define G_DARK      11                  /* who cannot be chosen */
void copy_orig(u8 page, u16 off, u8 *to, u8 n);         /* bytes of the original, from the start of a bank */
void tile_put(u16 n, const u8 *rows, u8 paper);         /* 8 rows of 8 pixels to tile n */
void panel_look(void);
#endif

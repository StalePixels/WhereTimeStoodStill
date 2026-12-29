/* The pages of RAM, and what the banks call. AGENTS.md has the whole plan. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "rules/rules.h"

/* --- pages of 8K ------------------------------------------------------------------------------ */
#define PAGE_L2     18                  /* to 23: the world */
#define PAGE_B0     48                  /* the original, bank by bank: 48 and 49 */
#define PAGE_B1     50
#define PAGE_B1_2   51
#define PAGE_LOW    52                  /* 0x6000 to 0xBFFF: 52 to 54 */
#define PAGE_B3     55
#define PAGE_B3_2   56
#define PAGE_B4     57
#define PAGE_B4_2   58
#define PAGE_B6     59
#define PAGE_B7     61
#define PAGE_TILES  96                  /* the scenery: 512 large tiles of 1024 bytes: 96 to 159 */
#define PAGE_FIGS   160                 /* the pictures of people, 768 bytes each: 160 to 187 */
#define PAGE_MASKS  188                 /* the masks of map_now, then what they are made of */
#define PAGE_MAPS   189                 /* the large tiles of each map, as words, 4K each: 189 to 196 */
#define PAGE_GROUND 200                 /* data/ground0.bin and on: 200 to 207 */

#define BANK_RULES  16
#define BANK_VIEW   17
#define BANK_LOAD   18
#define BANK_ACTS   19
#define BANK_PANEL  22
#define BANK_SOUND  23

/* Windows for the CPU: 0x4000 is MMU2, 0x6000 is MMU3. A bank of code is at 0xC000. */
#define WIN2 ((u8 *)0x4000)
#define WIN3 ((u8 *)0x6000)

/* The window on the screen of 256 x 192. */
#define VIEW_X 16
#define VIEW_Y 8
#define VIEW_W 224
#define VIEW_H 144

/* The maps lie in a grid of 4 x 4. In cells, from one to the next: */
#define MAP_W 228
#define MAP_H 108

/* A picture of someone: 6 sprite patterns, 2 across and 3 down. */
#define FIG_SIZE    768
typedef struct {
    u8 w, h;                            /* pixels */
} fig_t;
#define KINDS       13                  /* 12 is the things */
extern u16 kind_first[KINDS + 1];       /* the number of its first picture */
extern fig_t figs[300];

/* --- main memory -------------------------------------------------------------------------------- */
extern volatile u8 frames;
extern u8 arg[4];
void wait_frames(u8 n);
void orig_in(void);                     /* banks 1 and 3 to where the rules want them */

/* --- bank load: once, at the start ----------------------------------------------------------------- */
void load_all(void);                    /* arg[0] is an SPO_ result */

/* --- bank view ---------------------------------------------------------------------------------------- */
void view_start(void);
void view_scene(void);                  /* a new place */
void shots_list(void);                  /* before the rules take the bullets away */
void view_pass(void);                   /* after a pass of the rules */
void view_frame(void);                  /* the next picture. arg[0]: 0 to 16, the part of the pass */
void view_light(void);                  /* the colours for the hour */
void view_send(void);                   /* shows it. Call it while the beam is outside the window */

/* --- bank panel ------------------------------------------------------------------------------------------ */
void panel_start(void);
void panel_on(void);
void title_run(void);                   /* the choice of the controls */
extern u8 control_kind, control_keys[5][2];
void panel_pass(void);                  /* after a pass of the rules */
extern u8 month;
extern u8 menu_col, menu_row;           /* where the open menu is, in cells of the screen */

/* --- bank sound -------------------------------------------------------------------------------------------- */
void sound_start(void);
void sound_frame(void);                 /* from the interrupt */
void sound_tune(void);                  /* arg[0]: 14 the game's music, 1 the menu's, 4 only effects */

#endif

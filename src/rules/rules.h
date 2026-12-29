/* The rules of the game. They change the state and never the screen.
 *
 * The tables of the player's file are read where the original has them: B1(a) and B3(a)
 * are the byte at address a of the original's banks 1 and 3. The people, the things and
 * the shots change there too. L83, L8D, L96, LA0 and LBF are the
 * variables of the original at 0x83.., 0x8D.. and so on, by their addresses. docs/map.md has the rules, the tables and the addresses.
 */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef int8_t s8;
typedef int16_t s16;

/* While the rules run, bank 3 is in MMU0 and MMU1 and bank 1 in MMU2 and MMU3. */
#define B3(a)   (*(u8 *)((u16)(a) - 0xC000))
#define B1(a)   (*(u8 *)((u16)(a) - 0x8000))
extern u8 recs_mem[256], vars8d[96], vars96[16], varsa0[21], varsbf[8], walls, colour;
#define L83(a)  (recs_mem[(a) - 0x8300])
#define L8D(a)  (vars8d[(a) - 0x8D00])
#define L96(a)  (vars96[(a) - 0x9630])
#define LA0(a)  (varsa0[(a) - 0xA03F])
#define LBF(a)  (varsbf[(a) - 0xBF29])
#define RECS    ((rec_t *)recs_mem)
#define W3(a)   (B3(a) | B3((a) + 1) << 8)
#define W1(a)   (B1(a) | B1((a) + 1) << 8)
#define NONE 0xFF

/* Someone near the window: 0x8300 */
typedef struct {
    u8 who;                     /* 0 to 45, NONE: free */
    u8 does;                    /* DOES_*. FIXED: he does not turn */
    u8 to_x, to_y;
    u8 wait;
    u8 foe;                     /* low byte of the record that he fights */
    u8 way;
    u16 moves;                  /* the table of movements, in bank 1 */
    u16 move;
    u8 step;                    /* 0x80: backwards */
    u8 want;                    /* the way that he wants to go. NEW: from the start */
    u8 face;                    /* direction, and how he moves: LOW, WET, FALLS, DEEP */
    u16 x, y, h;
    u16 sx, sy;                 /* in the picture */
    u8 flags;
    u16 pics;
    u8 pic, wide, tall, map, bank;
} rec_t;

#define FIXED 0x40
#define NEW   0x80
enum { DOES_PATH, DOES_FOLLOW, DOES_CIRCLE, DOES_FETCH, DOES_ROPE_GO, DOES_ROPE_SWING, DOES_ROPE_HOLD, DOES_GO, DEAD, DOES_STAND };
enum { LOW = 4, WET = 8, FALLS = 12, DEEP = 16 };
enum { F_DRAW = 0x80, F_BLOCKED = 0x40, F_TURN = 0x20, F_TILT = 0x10 };

/* Variables of the original. */
#define leader      L8D(0x8D0A)
#define gone        L8D(0x8D09)      /* the leader is lost: his menu opens */
#define ended       L8D(0x8D10)
#define rope_turns  L8D(0x8D11)
#define idle        L8D(0x8D1B)
#define pass_low    L8D(0x8D1C)
#define map_now     L8D(0x8D1F)
#define stick_now   L8D(0x8D20)
#define menu_state  L8D(0x8D22)
#define DEPTH(who)  LA0((who) < 20 ? 0xA03F + (who) : 0xA053)

/* --- one pass, in its order ---------------------------------------------------------------- */
void needs(void);               /* 3:0xD603 */
void people_leave(void);        /* 3:0xDCB9 */
void people_come(void);         /* 3:0xDC0B. The things of 0xF633 are apart */
void people_travel(void);       /* 3:0xE187. Twice in a pass */
void think_all(void);           /* 3:0xDED5 */
void leader_control(void);      /* 0x8B81, with stick_now */
void places(void);              /* 3:0xFB9B */
void move_all(void);            /* 0x8ED8 */
void window_follows(void);      /* 0x98FF */
void shots_fly(void);           /* 3:0xC21B */
void menus_pass(void);          /* 3:0xC8D4 */
void windows_pass(void);        /* 0xAA94 */
void shot_flies(u16 s);         /* 3:0xC58A: for each spear and arrow */

/* --- shared between the files ----------------------------------------------------------------- */
extern u16 at_x, at_y, at_h;    /* the place that is looked at: 0x8ED1, 0x8ED3, 0x8ED5 */
extern u8 at_pic;               /* 0x8ED7 */
extern u8 way_now;              /* 0x8ECD: how the leader went. The window follows it */
extern u8 plan_x, plan_y;       /* 0x90E2, 0x90F0: of the map */
extern u8 noise_a, noise_b, noise_c;    /* 0x7006, 0x701F, 0x7038: sounds to play. 0: none */
u16 plan_at(void);              /* the address in the plan of the ground at at_x, at_y */
u8 bumps(rec_t *t);             /* someone is there. 0x9440 */
u8 wall_there(rec_t *t);        /* 0x9546 */
void place(u8 *xyh);            /* the place in the picture, from x, y, h. 0xC362 */
void person_leaves(rec_t *t);   /* 3:0xDE58 */
u8 person_comes(u16 p);         /* 3:0xDD1C. 1: he cannot */
u8 spot_ground(u16 p);          /* 3:0xDCA0 */
void nearest(u8 map, u8 x, u8 y);       /* 3:0xE253: to aim[1], aim[2] */
void menu_control(void);        /* 3:0xCA49 */
void path_nearest(u16 p);       /* 3:0xE24E */
u8 path_aim(u8 path, u8 step);  /* 3:0xE399 */
extern u8 aim[3];               /* 3:0xDAFF */
extern u8 here;                 /* 3:0xEAC7: the map from which path_aim looks */
void feels(rec_t *t);           /* 3:0xD70A */
u8 chance(void);                /* 3:0xE481 */
u16 bag_free(u8 who);           /* 3:0xCCB7 */
extern u16 leader_plan;         /* 0x8ECE */
extern u8 leader_ground;        /* 0x8ED0 */
void say(u8 text, u8 who);      /* 0x8C29 */
u8 less(u8 v, u8 by);           /* v - by, but not below 0 */
u8 more(u8 v, u8 by);           /* v + by, but not above 255 */


/* events.c */
void event(rec_t *t, u8 kind);
rec_t *rec_of(u8 low_);         /* from the low byte of its address */
u8 low_of(rec_t *t);
rec_t *rec_find(u8 who);        /* 0: he is not here */
u8 fate(u8 who, rec_t **where); /* 0 well, 1 dead; 2, 3 the same elsewhere */
void score_at(u16 digit, u8 v);
void thing_cell(u16 p);
void thing_drop(u16 p, const rec_t *t);
void rolls_again(rec_t *t);
rec_t *grabs(rec_t *t);
void hangs(rec_t *t, rec_t *o, u16 table);
void rope_breaks(rec_t *t);
void does_rope(rec_t *t);
void swims_ashore(rec_t *t);
void sends(u8 who, u8 thing);   /* 3:0xF7AF */
u8 thing_leaves(u16 p, u8 who); /* 3:0xF7DC */
void window_jumps(void);        /* 3:0xFCA5: the bomb shakes the window */
void game_won(void);
void shot_starts(rec_t *t);     /* 3:0xC75A */
void prisoner_free(void);       /* 3:0xFF50 */
/* What is nearest in one direction: think.c. wide: how far beside the line. */
void look_people(u16 along, u16 across, u16 h, u8 odd, u8 less, u8 wide);
void look_walls(u8 along, u8 across, u8 odd, u8 less);
extern u8 seen_far, seen_wall;  /* NONE: nothing. seen_wall NONE: the wall at seen_at, 0xFE the ground, else `seen` */
extern u16 seen_at;
extern rec_t *seen;
void things_mark(void);         /* 3:0xF633 */
void map_follows(void);         /* 3:0xDB0B */
void window_to_leader(void);
void menu_key(void);            /* SPACE */
extern u8 menu_changed;         /* what the menu shows is another now */
extern u8 window_new;           /* the window is somewhere else */
extern u8 restarts;             /* the game begins again */
extern u8 clicks, pauses, tune_off, hour, space_key;
extern u8 box_text, box_who;    /* the message */
extern u8 box_mem[7];           /* its window: w, h, column, x, y, full w and h */

/* What the rules ask of the rest of the program. */
void map_unpack(void (*mask)(const u8 *m));     /* map.c */
void map_load(void);            /* the plan of the ground and the walls of map_now */
void far_read(u8 bank, u16 from, u8 *to, u8 n);  /* bytes of bank 1, 6 or 7 of the original */
u8 text_rows(u8 text);          /* the height of a message: its first byte */
u8 thing_width(u8 thing);       /* 6:0xF1B1: width in bytes + 1, height */
u8 thing_height(u8 thing);

/* The two banks of the rules call each other through main memory: main.c has these. */
void far_leaves(rec_t *t);
u8 far_comes(u16 p);
u8 far_ground(u16 p);
void far_free(void);

#endif

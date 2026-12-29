/* A game: the state at its start, the passes, and the pictures between them. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "game.h"
#include "play.h"

static u8 frames_seen, paid;
u8 menu_col, menu_row;
u8 month;                               /* that the calendar shows: 0 is May */
u16 passes_made, pictures_made;         /* for the tests */

/* --- the original's memory --------------------------------------------------------------------- */

void orig_in(void)
{
    ZXN_NEXTREG(REG_MMU0, PAGE_B3);
    ZXN_NEXTREG(REG_MMU1, PAGE_B3_2);
    ZXN_NEXTREG(REG_MMU2, PAGE_B1);
    ZXN_NEXTREG(REG_MMU3, PAGE_B1_2);
}

/* Bytes of another bank, while bank 1 stays where it is. */
static void copy_from(u8 page, u16 off, u8 *to, u8 n)
{
    page += off >> 13;
    off &= 0x1FFF;
    ZXN_NEXTREGA(REG_MMU3, page);
    for (; n; --n) {
        *to++ = WIN3[off++];
        if (off == 0x2000) {
            off = 0;
            ZXN_NEXTREGA(REG_MMU3, page + 1);
        }
    }
    ZXN_NEXTREG(REG_MMU3, PAGE_B1_2);
}

/* The rules ask for bytes of banks 6 and 7. Map 8 has its tables in low memory. */
void far_read(u8 bank, u16 from, u8 *to, u8 n)
{
    if (from >= 0xC000)
        copy_from(bank == 6 ? PAGE_B6 : bank == 1 ? PAGE_B1 : PAGE_B7, from - 0xC000, to, n);
    else
        copy_from(PAGE_LOW, from - 0x6000, to, n);
}

u8 text_rows(u8 text)
{
    u8 a[2];

    copy_from(PAGE_LOW, 0x7B7D - 0x6000 + ((u16)text << 1), a, 2);
    copy_from(PAGE_LOW, (a[0] | a[1] << 8) - 0x6000, a, 1);
    return a[0];
}

u8 thing_width(u8 thing)
{
    u8 v;

    far_read(6, 0xF1B1 + 6 * (u16)thing, &v, 1);
    return v;
}
u8 thing_height(u8 thing)
{
    u8 v;

    far_read(6, 0xF1B2 + 6 * (u16)thing, &v, 1);
    return v;
}

/* --- from one bank of the rules to the other ------------------------------------------------------- */

void far_leaves(rec_t *t) { sp_far16_ptr((sp_far16_ptr_fn_t)person_leaves, t, SP_BANK16(BANK_RULES)); }
u8 far_comes(u16 p) { return (u8)(u16)sp_far16_ptr((sp_far16_ptr_fn_t)person_comes, (void *)p, SP_BANK16(BANK_RULES)); }
u8 far_ground(u16 p) { return (u8)(u16)sp_far16_ptr((sp_far16_ptr_fn_t)spot_ground, (void *)p, SP_BANK16(BANK_RULES)); }
void far_free(void) { sp_far16((sp_far16_fn_t)prisoner_free, SP_BANK16(BANK_ACTS)); }

/* --- a map -------------------------------------------------------------------------------------------- */

static u16 mask_to;

static void mask_put(const u8 *m)
{
    ZXN_NEXTREG(REG_MMU3, PAGE_MASKS);
    memcpy(WIN3 + mask_to, m, 8);
    mask_to += 8;
    ZXN_NEXTREG(REG_MMU3, PAGE_B1_2);
}

void map_load(void)
{
    mask_to = 8;
    sp_far16_ptr((sp_far16_ptr_fn_t)map_unpack, (void *)mask_put, SP_BANK16(BANK_ACTS));
    ZXN_NEXTREG(REG_MMU3, PAGE_MASKS);
    *(u16 *)WIN3 = (mask_to >> 3) - 1;
    ZXN_NEXTREG(REG_MMU3, PAGE_B1_2);
}

/* --- the start of a game ---------------------------------------------------------------------------------- */

#define START 0xFE05                    /* bank 0: how everything is when a game starts */

static void to_b3(u16 from, u16 to, u8 n)
{
    static u8 b[128];

    copy_from(PAGE_B0, from - 0xC000, b, n);
    memcpy(&B3(to), b, n);
}

static void game_starts(void)
{
    orig_in();
    copy_from(PAGE_LOW, 0x8D00 - 0x6000, vars8d, 96);
    copy_from(PAGE_LOW, 0x9630 - 0x6000, vars96, 16);
    memset(varsa0, 0, sizeof varsa0);
    memset(recs_mem, NONE, sizeof recs_mem);
    memset(&B1(0xC000), 0, 0x1000);
    walls = 0;
    plan_x = 8;
    plan_y = 0x1C;
    memset(&B3(0xC100), NONE, 192);
    memset(&B3(0xC894), 0, 4);
    memset(&B3(0xF627), 0, 4);
    B3(0xEFEE) = 0;
    B3(0xF012) = 1;
    B3(0xD0BD) = NONE;
    to_b3(START, 0xEB05, 0x40);
    to_b3(START + 0x40, 0xEC5D, 0x10);
    to_b3(START + 0x50, 0xECD8, 0x79);
    copy_from(PAGE_B0, START + 0xC9 - 0xC000, varsbf, 7);
    copy_from(PAGE_B0, START + 0xD0 - 0xC000, vars96 + 3, 6);
    memset(vars8d + 4, 0, 17);
    memset(vars8d + 0x15, NONE, 3);
    memset(&B3(0xF616), 0x47, 18);
    memset(&B3(0xF62B), NONE, 8);
    memset(&B3(0xD5C3), NONE, 32);
    colour = 7;
    month = 0;
    L8D(0x8D14) = 1;                    /* the first day */
    map_now = 13;
    sp_far16((sp_far16_fn_t)people_come, SP_BANK16(BANK_RULES));
    map_load();
    restarts = 0;
}

/* --- the player ---------------------------------------------------------------------------------------------- */

u8 control_kind = 1;                    /* 1 keys, 2 Kempston, 3 Sinclair, 4 cursor */
u8 control_keys[5][2];                  /* left, right, up, down, fire: high byte of the port, bit */

static u8 key(u8 port, u8 bit_)
{
    return !(z80_inp((u16)port << 8 | 0xFE) & bit_);
}

/* 0, or a way from 1 to 8. With fire 9 more. */
static u8 stick(void)
{
    static const u8 ways[16] = { 0, 6, 3, 0, 2, 8, 5, 2, 1, 7, 4, 1, 0, 6, 3, 0 };
    static const u8 fixed[2][5][2] = {
        { { 0xEF, 16 }, { 0xEF, 8 }, { 0xEF, 2 }, { 0xEF, 4 }, { 0xEF, 1 } },
        { { 0xF7, 16 }, { 0xEF, 4 }, { 0xEF, 8 }, { 0xEF, 16 }, { 0xEF, 1 } }
    };
    static const u8 bits[5] = { 2, 1, 8, 4, 16 };
    const u8 (*k)[2] = control_kind < 3 ? (const u8 (*)[2])control_keys : fixed[control_kind - 3];
    u8 s = 0, i;

    if (control_kind == 2)
        s = z80_inp(0x1F) & 0x1F;
    else
        for (i = 0; i < 5; ++i)
            if (key(k[i][0], k[i][1]))
                s |= bits[i];
    i = ways[s & 15];
    return s & 16 ? i + 9 : i;
}

/* --- time ------------------------------------------------------------------------------------------------------- */

/* One picture: puts it together, waits for the next frame, and shows it below the window. */
static void picture(void)
{
    u16 line;

    sp_far16((sp_far16_fn_t)view_frame, SP_BANK16(BANK_VIEW));
    while (frames == frames_seen)
        ;
    frames_seen = frames;
    do {
        line = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
        line |= (u16)(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1) << 8;
    } while (line < VIEW_Y + VIEW_H || line > 240);
    sp_far16((sp_far16_fn_t)view_send, SP_BANK16(BANK_VIEW));
    ++pictures_made;
}

/* The original has no clock: a pass takes as long as its work. These are its T-states at
 * 3.5469 MHz, in 256s, from measurements. docs/map.md has them. */
#define T_LESS      224                 /* taken off */
#define T_SHOWN     443                 /* each one in the window */
#define T_NEAR      71                  /* each other one who is near */
#define T_MOVED     583                 /* the window moves */
#define T_LEAST     277
#define T_FRAME50   277
#define T_FRAME60   231

static s16 debt;                        /* what the pass still has to last */
static u16 length;
static u8 sixty, was_col, was_row, was_half;

static void time_of_pass(void)
{
    const rec_t *t = RECS;
    u8 i, x, y;
    u16 v = 0;

    for (i = 8; i; --i, ++t) {
        if (t->does == NONE)
            continue;
        x = (u8)(t->sx >> 3) - L96(0x9633) + 3;
        y = (u8)(t->sy >> 3) - L96(0x9634) + 4;
        v += x < 31 && y < 22 ? T_SHOWN : T_NEAR;
    }
    if (L96(0x9633) != was_col || L96(0x9634) != was_row || L96(0x9631) != was_half)
        v += T_MOVED;
    was_col = L96(0x9633);
    was_row = L96(0x9634);
    was_half = L96(0x9631);
    length = v > T_LEAST + T_LESS ? v - T_LESS : T_LEAST;
    debt += length;
}

/* Pictures until the pass is over. */
static void pass_shown(void)
{
    u16 frame = sixty ? T_FRAME60 : T_FRAME50;
    u8 n;

    for (;;) {
        n = frames - paid;
        paid += n;
        while (n--)
            debt -= frame;
        if (debt <= 0)
            break;
        arg[0] = (u16)debt >= length ? 0 : 16 - (u8)(((uint32_t)(u16)debt << 4) / length);
        picture();
    }
    if (debt < -(s16)(2 * T_FRAME50))   /* it cannot catch up with more */
        debt = 0;
}

/* --- the clock --- */

/* A day has 0x3000 frames at 50 Hz. At 6 of 128 the sun is up, at 20 it is night. */
static void clock_goes(void)
{
    static u8 was;
    u8 n = frames - was;
    u16 c;
    u8 v;

    was += n;
    for (; n; --n) {
        c = (LBF(0xBF2A) | LBF(0xBF2B) << 8) + 1;
        if (c == 0x3000)
            c = 0;
        LBF(0xBF2A) = c;
        LBF(0xBF2B) = c >> 8;
        v = (u8)(c >> 8) >> 1;
        if (v == LBF(0xBF2C))
            continue;
        LBF(0xBF2C) = v;
        if (!v) {
            LBF(0xBF29) = 4;            /* a new day */
            ++LBF(0xBF2D);
            v = ++L8D(0x8D14);
            if (v == 32 || (v == 31 && L8D(0x8D15) == 1)) {
                L8D(0x8D14) = 1;
                month = L8D(0x8D15) = (L8D(0x8D15) + 1) & 3;
            }
        } else if (v == 6) {
            LBF(0xBF2E) = 0xC7;
        } else if (v == 20) {
            LBF(0xBF2E) = 0xC5;
        }
    }
    v = LBF(0xBF2E);
    if (v & 0xC0) {
        LBF(0xBF2E) = v & 0x3F;
        colour = v & 0x3F;
    }
}

/* --- a pass ------------------------------------------------------------------------------------------------------- */

/* WORKAROUND(z88dk #3217): the name of the function in the call, which warns for a bank */
static const sp_far16_ptr_fn_t flies = (sp_far16_ptr_fn_t)shot_flies;

static void shots_after(void)           /* the picture has been made */
{
    u16 s = 0xC100;
    u8 n;

    for (n = 8; n; --n, s += 24) {
        if (B3(s) == NONE)
            continue;
        if (B3(s) & 0x40)
            sp_far16_ptr(flies, (void *)s, SP_BANK16(BANK_RULES));
        else
            B3(s) = NONE;
    }
}

static void pass(void)
{
    rec_t *t;

    orig_in();
    if (!++pass_low)
        ++L8D(0x8D1D);
    sp_far16((sp_far16_fn_t)needs, SP_BANK16(BANK_RULES));
    sp_far16((sp_far16_fn_t)people_leave, SP_BANK16(BANK_RULES));
    sp_far16((sp_far16_fn_t)people_come, SP_BANK16(BANK_RULES));
    sp_far16((sp_far16_fn_t)people_travel, SP_BANK16(BANK_ACTS));
    sp_far16((sp_far16_fn_t)people_travel, SP_BANK16(BANK_ACTS));
    sp_far16((sp_far16_fn_t)think_all, SP_BANK16(BANK_RULES));
    stick_now = stick();
    space_key = key(0x7F, 1);
    sp_far16((sp_far16_fn_t)leader_control, SP_BANK16(BANK_ACTS));
    sp_far16((sp_far16_fn_t)places, SP_BANK16(BANK_ACTS));
    sp_far16((sp_far16_fn_t)move_all, SP_BANK16(BANK_RULES));
    sp_far16((sp_far16_fn_t)window_follows, SP_BANK16(BANK_ACTS));
    clock_goes();
    sp_far16((sp_far16_fn_t)shots_fly, SP_BANK16(BANK_RULES));
    sp_far16((sp_far16_fn_t)shots_list, SP_BANK16(BANK_VIEW));
    orig_in();
    shots_after();
    sp_far16((sp_far16_fn_t)menus_pass, SP_BANK16(BANK_ACTS));
    sp_far16((sp_far16_fn_t)windows_pass, SP_BANK16(BANK_ACTS));
    if ((RECS->does & 15) >= 8 && !gone) {
        gone = 0xFF;
        if (!fate(1, &t))
            say(32, 1);
    }
    ++passes_made;
}

/* The game stands still until the player presses something again. */
static void waits_for_key(void)
{
    while (stick())
        ;
    wait_frames(5);
    while (!stick())
        ;
    paid = frames_seen = frames;
}

static void tune(u8 n)
{
    intrinsic_di();
    arg[0] = n;
    sp_far16((sp_far16_fn_t)sound_tune, SP_BANK16(BANK_SOUND));
    intrinsic_ei();
}

void play(void)
{
    u8 was_off = 0;

    tune(1);
    sp_far16((sp_far16_fn_t)title_run, SP_BANK16(BANK_PANEL));
    tune(14);
    tune_off = 0;
    game_starts();
    sixty = sp_video_is_60hz();
    debt = 0;
    sp_far16((sp_far16_fn_t)panel_start, SP_BANK16(BANK_PANEL));
    sp_far16((sp_far16_fn_t)panel_pass, SP_BANK16(BANK_PANEL));
    sp_far16((sp_far16_fn_t)view_scene, SP_BANK16(BANK_VIEW));
    sp_far16((sp_far16_fn_t)panel_on, SP_BANK16(BANK_PANEL));
    paid = frames_seen = frames;
    while (!restarts) {
        pass();
        if (tune_off != was_off) {
            was_off = tune_off;
            tune(was_off ? 4 : 14);
        }
        if (pauses) {
            pauses = 0;
            waits_for_key();
        }
        sp_far16((sp_far16_fn_t)panel_pass, SP_BANK16(BANK_PANEL));
        if (window_new) {
            window_new = 0;
            sp_far16((sp_far16_fn_t)view_scene, SP_BANK16(BANK_VIEW));
            paid = frames_seen = frames;
        } else {
            sp_far16((sp_far16_fn_t)view_pass, SP_BANK16(BANK_VIEW));
            time_of_pass();
            pass_shown();
        }
    }
}

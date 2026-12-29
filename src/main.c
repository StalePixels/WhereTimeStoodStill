/* The start: the original's memory, then the art, then the game. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game.h"
#include "play.h"

u8 arg[4];
volatile u8 frames;
u16 kind_first[KINDS + 1];
fig_t figs[300];
static u8 vectors[32 + 31];

static u8 sound_on, sixth, sixty_;

/* The sound is made 50 times in a second, also when there are 60 frames. */
static void frame_interrupt(void)
{
    u8 port;

    ++frames;
    if (!sound_on)
        return;
    if (sixty_ && ++sixth == 6) {
        sixth = 0;
        return;
    }
    port = z80_inp(0x243B);             /* the program may be between a register and its value */
    sp_far16((sp_far16_fn_t)sound_frame, SP_BANK16(BANK_SOUND));
    z80_outp(0x243B, port);
}

void wait_frames(u8 n)
{
    u8 was = frames;

    while ((u8)(frames - was) < n)
        ;
}

/* The parts of the original in the data of the disk: from, length, page, offset. The disk has
 * 5120 bytes of data in each track, after 256 bytes that say what is in it. */
typedef struct {
    uint32_t from;
    u16 length;
    u8 page;
    u16 off;
} part_t;

static const part_t parts[] = {
    { 7168, 0x4000, PAGE_B0, 0 },
    { 23552, 0x4000, PAGE_B1, 0 },
    { 39936, 0x57FB, PAGE_LOW, 0x0805 },
    { 62464, 0x4000, PAGE_B3, 0 },
    { 78848, 0x4000, PAGE_B4, 0 },
    { 95232, 0x4000, PAGE_B6, 0 },
    { 111616, 0x2500, PAGE_B7, 0x1B00 }
};
static orig_read_t piece;

static u8 original_read(void)
{
    const part_t *p = parts;
    uint32_t t;
    u16 left, at, n;
    u8 i, r, track;

    for (i = sizeof parts / sizeof parts[0]; i; --i, ++p) {
        t = p->from;
        track = t / 5120;
        at = t % 5120;
        left = p->length;
        piece.page = p->page;
        piece.off = p->off;
        while (left) {
            n = 5120 - at;
            if (n > left)
                n = left;
            piece.file = 0;
            piece.pos = 0x1400UL + 0x1500UL * track + 256 + at;
            piece.len = n;
            r = (u8)(u16)sp_far8_ptr(orig_read, &piece, SPO_PAGE_DISK);
            if (r != SPO_OK)
                return r;
            piece.off += n;
            piece.page += piece.off >> 13;
            piece.off &= 0x1FFF;
            left -= n;
            at = 0;
            ++track;
        }
    }
    return SPO_OK;
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    if (original_read() != SPO_OK)
        for (;;)
            z80_outp(0xFE, 2);
    sp_far16((sp_far16_fn_t)load_all, SP_BANK16(BANK_LOAD));
    sp_far16((sp_far16_fn_t)sound_start, SP_BANK16(BANK_SOUND));
    sixty_ = sp_video_is_60hz();
    sp_irq_im2_on((void *)(((u16)vectors + 31) & 0xFFE0), frame_interrupt);
    sp_far16((sp_far16_fn_t)view_start, SP_BANK16(BANK_VIEW));
    sound_on = 1;
    for (;;)
        play();
}

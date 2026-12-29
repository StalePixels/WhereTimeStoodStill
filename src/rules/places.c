/* The nine places where something happens, and the bomb. */
#include <string.h>
#include "rules.h"

#define PLACES  0xFB1E                  /* map, low and high x, low and high y */
#define place_n B3(0xFB5D)              /* the place of now. NONE: no place */
#define gift    B3(0xFB5E)              /* the thing that was put down here */
#define waits   B3(0xFB5F)
#define chief   L8D(0x8D0D)              /* NONE: nothing more happens with him */
#define keeper  L8D(0x8D0E)              /* the one at the bridge */
#define taken   L8D(0x8D0F)
#define captive L8D(0x8D0C)              /* the prisoner. 0x80: he is free */
#define day     L8D(0x8D15)              /* how long he has been there. NONE: over */
#define bomb    L8D(0x8D0B)
#define score_tens  0x8D06

/* Number 2 says it again in words that all understand. */
static void says(u8 text, u8 who)       /* 0xFD95 */
{
    rec_t *t;

    say(text, who);
    if (!fate(2, &t))
        say(text, 2);
}

/* Someone goes to a thing and takes it. */
void sends(u8 who, u8 thing)            /* 0xF7AF */
{
    rec_t *t;

    B3(0xC891) = thing;
    t = rec_find(who);
    if (t) {
        t->does = DOES_FETCH;
        t->way = thing;
    }
}

static void chief_takes(u8 thing)
{
    rec_t *t;

    sends(7, thing);
    t = rec_find(7);
    if (t)
        t->to_x = 7;
    else
        L83(0x83FC) = 7;                 /* a fault of the original */
}

/* What someone had lies on the ground where he is. */
u8 thing_leaves(u16 p, u8 who)          /* 0xF7DC */
{
    rec_t *t = rec_find(who);
    u16 s;

    if (!t)
        return 0;
    if (B3(0xC898) & 2)
        for (s = 0xC894; s < 0xC898; ++s)
            if (B3(s) == B3(p - 1))
                B3(s) = 0;
    thing_drop(p, t);
    return 1;
}

static void at_chief(void)              /* 0xFCF0 */
{
    u8 v = chief + 1;

    if (!v)
        return;
    chief |= 0x80;
    if (!(v & 0x80))
        score_at(score_tens, 5);
    v = gift;
    if (v != NONE) {
        chief = NONE;
        score_at(score_tens, 10);
        if (v == 11) {
            score_at(score_tens, 5);
            says(4, 4);
            say(29, leader);
            thing_leaves(0xED18, 7);
        }
        chief_takes(v);
        B3(0xF012) = 0;
        B3(0xF013) = 0;
        return;
    }
    switch (--waits) {
    case 0:
        chief = NONE;
        break;
    case 0xC0:
        says(18, 4);
        says(7, 4);
        break;
    case 0xA0:
        B3(0xECE0) = 5;
        break;
    case 0x80:
        says(20, 4);
        break;
    case 0x40:
        says(20, 5);
        break;
    case 0x20:
        B3(0xEFED) = 9;
        break;
    case 0x10:
        B3(0xEFEE) = 6;
        break;
    }
}

static void keeper_opens(rec_t *k)      /* 0xFE01 */
{
    --keeper;
    k->want = 0;
    B3(0xECD9 + 7 * (u16)gift) = 0x1C;
    gift = NONE;
    score_at(score_tens, 10);
}

static void before_bridge(void)         /* 0xFDA5 */
{
    rec_t *k = rec_find(45);

    if (!k)
        return;
    k->want = pass_low & 0x1F ? 0 : 4;
    if (keeper) {
        if (keeper-- == 0x7B)
            keeper_opens(k);
        return;
    }
    if (gift != 9)
        return;
    keeper = 0x7F;
    memcpy(&B3(0xED18), &B3(0xED64), 6);
    k->want = 2;
}

static void on_bridge(void)             /* 0xFDE3 */
{
    rec_t *k = rec_find(45), *t = RECS;
    u8 v;
    u16 p;

    if (!k)
        return;
    k->want = 4;
    v = keeper;
    if (v == 0x7B) {
        keeper_opens(k);
        return;
    }
    if (v == 0x7F) {
        --keeper;
        k->want = 2;
        return;
    }
    if (!v)
        keeper = 0xFE;
    if (v == NONE)
        return;
    --keeper;
    if (!(v & 0x80)) {
        k->want = 0;
        return;
    }
    if (keeper < 0xF0)
        k->want = 1;
    /* he pushes the leader off */
    p = 0xFFCE + 2 * k->pic;
    t->x = W3(p);
    t->want = NEW;
    t->y = 0x020A;
    t->does |= FIXED;
    place((u8 *)&t->x);
}

static void ambush(void)                /* 0xFE5B */
{
    rec_t *t;
    u16 p;
    u8 i, who;

    if (taken == NONE)
        return;
    for (i = 0; i < 3; ++i) {
        who = (leader + 1 + i) & 3;
        switch (fate(who, &t)) {
        case 0:
            if (t->wait & 15)
                --t->wait;
            else
                t->want = 7;
            return;
        case 2:
            /* the one who is not here has been taken */
            p = 0xEB05 + 8 * who;
            captive = B3(p);
            taken = NONE;
            memcpy(&B3(p + 1), &B3(0xFFDE), 7);
            memcpy(&B3(0xEB2D), &B3(0xFFE5), 24);
            B3(0xF012) = 0;
            day = 0;
            B3(0xEFEE) = 0;
            B3(0xEFED) = 1;
            score_at(score_tens, 5);
            say(10, leader);
            return;
        }
    }
    taken = NONE;
    day = NONE;
}

static void sent_to(u8 who, u8 path, u8 step)   /* 0xFFC1 */
{
    rec_t *t = rec_find(who);

    if (t) {
        t->to_x = path;
        t->to_y = step;
    }
}

static void tribe_goes(void)            /* 0xFF7F */
{
    u8 i;

    day = NONE;
    for (i = 5; i < 8; ++i)
        sent_to(i, 4, 6);
}

void prisoner_free(void)                /* 0xFF50 */
{
    rec_t *t;

    captive |= 0x80;
    t = rec_find(captive & 0x7F);
    if (!t)
        return;
    *(u8 *)&t->x = 0x82;
    place((u8 *)&t->x);
    t = rec_find(5);
    if (!t)
        t = rec_find(6);
    if (t) {
        *(u8 *)&t->x = 0x7B;
        place((u8 *)&t->x);
    }
    tribe_goes();
}

static void at_cliff(void)              /* 0xFEC8 */
{
    rec_t *t;
    u8 angry;

    if (day == NONE)
        return;
    ++day;
    if (gift == 10) {
        chief_takes(10);
        score_at(score_tens, 10);
        tribe_goes();
        return;
    }
    t = rec_find(captive & 0x7F);
    if (!t)
        return;
    t->does -= 2;
    if (!t->does) {
        tribe_goes();
        return;
    }
    t->does = 0;
    t->want = 1;
    say(14, t->who);
    angry = (B3(0xED1F) & 0x3F) != 2;
    switch (day) {
    case 0x40:
        says(angry ? 12 : 11, 5);
        break;
    case 0x80:
        says(angry ? 12 : 8, 5);
        break;
    case 0xC0:
        says(angry ? 12 : 9, 5);
        sent_to(5, 0x1A, 0);
        break;
    case 0xE8:
        prisoner_free();
        break;
    }
}

static void at_rocks(void)              /* 0xFF96 */
{
    if (bomb & 0x80)
        return;
    if (gift == 16) {
        bomb |= 0x80;
        B3(0xED66) = 0x80;
        B3(0xED67) = 0x96;
        B3(0xED69) = 0x96;
        B3(0xED6A) = 0x15;
        return;
    }
    if (!(B3(0xED65) & 0x20))
        say(3, leader);
}

static void not_there(u8 y)             /* 0xFCC7 */
{
    rec_t *t = RECS;
    u8 v;

    if (t->does >= 8)
        return;
    v = t->want & 0x7F;
    if (v >= 6)
        v -= 5;
    if (v != (B3(0xDB06) < y ? 2 : 4))
        return;
    t->want = NEW;
    say(36, leader);
}

/* The last passes of the bomb. It goes off, then it shakes the window for 15 passes. */
static void bomb_burns(void)            /* 0xFBED */
{
    rec_t *t = RECS, *o;
    u8 v = (bomb & 0x7F) - 1, n, who;

    if (v == NONE)
        return;
    --bomb;
    if (v >= 16)
        return;
    if (v != 15) {
        t->want = NEW;
        LBF(0xBF2E) = B3(0xFB1D) | 0xC0;
        window_jumps();
        return;
    }
    noise_a = 9;
    B3(0xFB1D) = colour;
    LBF(0xBF2E) = 0xB8;
    who = NONE;
    v = B3(0xED49);
    if (v & 0x20) {
        who = v & 31;
        if (who == 4) {                 /* it is in the bag, and that is where the first thing is */
            v = B3(0xECD9);
            B3(0xECD9) = 0;
            who = v & 31;
            if (!(v & 0x20)) {
                who = NONE;
                B3(0xED4A) = B3(0xECDA);
                B3(0xED4B) = B3(0xECDB);
            }
        }
    }
    if (who != NONE) {
        if (!fate(who, &o))
            o->does = DEAD;
    } else {
        for (n = 8; n; --n, ++t) {
            v = t->who & 0xFC;
            if (v >= 40 || v == 16 || v == 20)
                continue;
            if ((u8)((t->x >> 2) - B3(0xED4A) + 8) < 17 && (u8)((t->y >> 2) - B3(0xED4B) + 8) < 17)
                t->does = DEAD | FIXED;
        }
    }
    B3(0xED49) = 0;
    if (!(bomb & 0x80))
        return;
    B3(0xEC63) = 0x17;                  /* the way is free: the two at the rocks go */
    o = rec_find(43);
    if (o)
        o->to_x = 0x17;
    B3(0xEC6B) = 0x17;
    o = rec_find(44);
    if (o)
        o->to_x = 0x17;
    score_at(score_tens, 10);
}

void places(void)
{
    u16 p = PLACES;
    u8 i, x = B3(0xDB05), y = B3(0xDB06);

    bomb_burns();
    for (i = 0; i < 9; ++i, p += 5)
        if (map_now == B3(p) && x >= B3(p + 1) && x < B3(p + 2) && y >= B3(p + 3) && y < B3(p + 4))
            break;
    if (i == 9) {
        place_n = NONE;
        gift = NONE;
        waits = 0;
        keeper = 0;
        return;
    }
    place_n = i;
    switch (i) {
    case 0:
        at_chief();
        break;
    case 1:
        on_bridge();
        break;
    case 2:
        before_bridge();
        break;
    case 3:
        ambush();
        break;
    case 4:
        at_cliff();
        break;
    case 5:
        at_rocks();
        break;
    case 6:
        not_there(0x9C);
        break;
    case 7:
        not_there(0x2A);
        break;
    default:
        not_there(0x96);
    }
}

/* The menu of actions, the menu of a person's things, the messages, and what the things do.
 *
 * The first menu is 8 entries at 0xD088, the second 10 at 0xD0B0. An entry has 5 bytes: the
 * picture, x in bytes, y in rows, who may press it, what it does. The view draws from them. */
#include <string.h>
#include "rules.h"

#define ENTRY1(n)   (0xD088 + 5 * (n))
#define ENTRY2(n)   (0xD0B0 + 5 * (n))
#define owner       (B3(0xD0B0) & 0x7F) /* whose things the second menu shows */
#define mode        B3(0xC890)          /* 6 or 7, 8: things are used. 0x80: the pointer has a thing */
#define held        B3(0xC891)          /* that thing */
#define pressed     B3(0xC893)
#define bag         0xC894              /* four places in the rucksack */
#define bag_state   B3(0xC898)          /* 2: the rucksack is open. 1: a thing goes into it */
#define pointer_x   L8D(0x8D23)
#define pointer_y   L8D(0x8D24)
#define box_state   L8D(0x8D25)

/* The windows. w and h grow to full_w and full_h. */
#define WIN1    0xC8A6
#define WIN2    0xC899
enum { W, H, COL, X, Y, FULL_W, FULL_H };

#define box box_mem                     /* 0xAA7E */

#define score_tens 0x8D06

/* --- windows that open and close -------------------------------------------------------------------- */

static void opens(u8 *w, u8 by)         /* 0xAB23 */
{
    u8 v = w[FULL_W] - w[W];

    if (v >= by)
        v = by;
    w[X] = w[X] < v >> 1 ? 0 : w[X] - (v >> 1);
    w[W] += v;
    v = w[FULL_H] - w[H];
    if (v >= 3)
        v = 2;
    w[H] += v;
    if (w[Y])
        --w[Y];
}

static u8 is_open(const u8 *w)
{
    return w[W] == w[FULL_W] && w[H] == w[FULL_H];
}

/* 1: it is closed. */
static u8 closes(u8 *w, u8 by, u8 col)  /* 0xAB91 */
{
    if (!w[W])
        return 1;
    w[W] = w[W] < by ? 0 : w[W] - by;
    w[X] += col;
    if (w[H] == 1)
        return 0;
    if (w[H] > 3) {
        --w[H];
        ++w[Y];
    }
    --w[H];
    return 0;
}

/* --- what the menus show ------------------------------------------------------------------------------- */

void gives_up(void);

static void names(void)                 /* 0xC91B */
{
    rec_t *t;
    u8 i, v, base = gone ? 11 : 0;
    u16 e = ENTRY1(0);

    for (i = 0; i < 4; ++i)
        B3(e + 5 * i + 4) = base + 1 + i;
    for (i = 0; i < 4; ++i, e += 5) {
        v = fate(i, &t);
        v = !v || (v == 2 && gone) ? 0xFF : 0;
        if (B3(e + 3) != v) {
            B3(e + 3) = v;
            B3(0xD1DC + 10 * i) = v ? 7 : 6;
            menu_changed = 1;
        }
    }
}

static u16 fills(u16 e, u8 n, u8 of, u8 who_may)    /* 0xC9E8 */
{
    u16 p;
    u8 i, v;

    for (p = 0xECD9, i = 17; i && n; --i, p += 7) {
        if (B3(p) != of)
            continue;
        v = (B3(p - 1) & 0x1F) + 13;
        if (v == 0x17 || v != B3(e)) {
            B3(e) = v;
            B3(e + 3) = who_may;
            menu_changed = 1;
        }
        e += 5;
        --n;
    }
    for (; n; --n, e += 5)
        if (B3(e) != 5) {
            B3(e) = 5;
            B3(e + 3) = 0;
            menu_changed = 1;
        }
    return e;
}

static void closes_all(void);

static void belongings(void)            /* 0xC983 */
{
    rec_t *t;
    u8 v;

    if (ended)
        return;
    if (fate(owner, &t)) {
        closes_all();
        return;
    }
    v = t->does == DOES_FETCH ? 12 : 0x8A;
    if (B3(0xD0BA) != v) {
        B3(0xD0BA) = v;
        menu_changed = 1;
    }
    fills(0xD0BF, 4, bag_state & 2 ? 0x24 : 0x20 | owner, 10);
    fills(0xD0D3, 3, 0x80 | map_now, 4);
}

static void first_opens(void)           /* 0xCE77 */
{
    noise_b = 7;
    pointer_x = 0x10;
    pointer_y = 0x32;
    B3(WIN1 + X) = 7;
    B3(WIN1 + Y) = 4;
    B3(WIN1 + W) = 3;
    B3(WIN1 + H) = 1;
    names();
    menu_changed = 1;
}

static void second_opens(void)          /* 0xCE57 */
{
    u8 i;

    noise_b = 7;
    if (ended) {                        /* 0xE975: the last page. Nothing on it but the way out */
        for (i = 0; i < 9; ++i)
            B3(0xD0BD + 5 * i) = 0;
        for (i = 0; i < 4; ++i)
            if (B3(0xE4BE + i))
                B3(0xE4BE + i) = 0xFF;
    }
    belongings();
    menu_changed = 1;
}

static void thing_back(void)            /* the pointer is a pointer again */
{
    memcpy(&B3(0xC8B3), &B3(0xC8BC), 9);
}

/* --- messages --------------------------------------------------------------------------------------------- */

static void next_message(void)          /* 0xD7B9 */
{
    u16 p;

    if (box_state)
        return;
    if (L8D(0x8D39) == 0x28)
        return;
    box_text = L8D(0x8D28);
    box_who = L8D(0x8D29);
    for (p = 0x8D26; p < 0x8D36; ++p)
        L8D(p) = L8D(p + 2);
    L8D(0x8D39) -= 2;
    box_state = 0x48;
    noise_c = 0x11;
    box[W] = 1;
    box[H] = 1;
    box[COL] = box_who << 2;
    box[X] = 5;
    box[Y] = 4;
    box[FULL_W] = 12;
    box[FULL_H] = text_rows(box_text);
}

void windows_pass(void)                 /* 0xAA94 */
{
    u8 v;

    next_message();
    v = box_state & 0xC0;
    if (v == 0xC0) {
        --box_state;
        if (!(box_state & 0x40))
            v = 0x80;
    }
    if (v == 0x80) {
        if (closes(box, 2, 1))
            box_state = 0;
    } else if (v == 0x40) {
        if (is_open(box))
            box_state |= 0x80;
        else
            opens(box, 2);
    }
    v = menu_state & 7;
    if (v == 2) {
        if (closes(&B3(WIN1), 4, 2)) {
            menu_state &= 0xF8;
            if (menu_state)
                second_opens();
        }
    } else if (v == 1) {
        if (is_open(&B3(WIN1)))
            menu_state |= 2;
        opens(&B3(WIN1), 4);
    } else if (!v) {
        v = menu_state & 0x38;
        if (v == 8) {
            if (is_open(&B3(WIN2)))
                menu_state |= 0x10;
            opens(&B3(WIN2), 4);
        } else if (v == 0x10) {
            if (closes(&B3(WIN2), 4, 2)) {
                menu_state = 1;
                first_opens();
            }
        }
    }
}

/* --- the four and their levels ------------------------------------------------------------------------------ */

/* A thing with `left` in it fills a level of all four. */
static void shares(u16 left, u16 level, u8 text)    /* 0xF910 */
{
    u8 i, need = 0, v;

    if (!B3(left))
        return;
    for (i = 4; i; --i, level += 8) {
        v = ~B3(level);
        B3(level) = 0xFF;
        need += v;
        if (need < v)
            need = 0xFF;
    }
    need >>= 2;
    v = B3(left) - 1;
    if (v < need) {
        B3(left) = 0;
        say(text, owner);
        v = 0x41;
    } else {
        v -= need;
        B3(left) = v + 1;
        v = (u8)(v + 1) >> 5;
        v = v ? v | 0x40 : 0x41;
    }
    B3(left - 0xF62B + 0xF617) = v;     /* its colour in the menu */
    menu_changed = 1;
}

/* What lies near is filled with water: `much` more in each bottle that is not full. */
static void bottles(u8 much)            /* 0xF8B1 */
{
    u8 i, k, v;

    for (i = 0; i < 4; ++i) {
        if (B3(0xF627 + i))
            continue;
        for (k = 0; k < 4 && B3(0xD0BF + 5 * k) != i + 14; ++k)
            ;
        if (k == 4)
            continue;
        B3(0xF627 + i) = 0xFF;
        if (much == 0x80)
            say(31, owner);
        v = B3(0xF62B + i) + much;
        if (v < much)
            v = 0xFF;
        B3(0xF62B + i) = v;
        B3(0xF617 + i) = v >> 5 | 0x40;
        menu_changed = 1;
    }
}

/* Is there deep water next to where he is, with nothing between? The way over it, or 0. */
static u8 water_beside(rec_t *t)
{
    u16 p;
    u8 i, v;

    at_x = t->x;
    at_y = t->y;
    p = plan_at();
    if (B1(p))
        return 0;
    p = 0xC000 | (p - 8 & 0x3FFF);
    for (i = 7; i != 0xFF; --i) {
        v = B1(p + i);
        if (v == 0x7E)
            return 4;
        if (v)
            break;
    }
    for (i = 8; i < 16; ++i) {
        v = B1(p + i);
        if (v)
            return v == 0x7E ? 2 : 0;
    }
    return 0;
}

static void uses(u8 thing)              /* the table at 0xF866 */
{
    rec_t *t;
    u8 v, i;

    switch (thing) {
    case 0:
        bag_state |= 2;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        shares(0xF62A + thing, 0xD5C6, 2);
        break;
    case 5:
        shares(0xF62F, 0xD5C5, 2);
        t = rec_find(owner);
        if (!t)
            return;
        v = water_beside(t);
        if (v) {
            say(35, t->who);
            t->does = DOES_GO;
            t->way = v;
        }
        break;
    case 6:
        bottles(0x80);
        break;
    case 7:
        bottles(0xFF);
        break;
    case 8:
        shares(0xF632, 0xD5C7, 2);
        break;
    case 9:
        B3(0xED18) = 0;
        for (i = 0; i < 4; ++i)
            B3(0xD5C6 + 8 * i) = 0xFF;
        say(30, owner);
        break;
    case 12:                            /* the hour, as two letters of the message */
        v = LBF(0xBF2C) & 31;
        if (!v)
            v = 12;
        if (v >= 13)
            v -= 12;
        hour = v;
        say(13, owner & 3);
        break;
    case 13:                            /* he goes to the end of the rope */
        if (B3(0xFA9C) == NONE)
            return;
        t = rec_find(3);
        if (!t)
            return;
        B3(0xFA9D) = low_of(t);
        t = rec_find(owner & 3);
        if (!t)
            return;
        B3(0xFA9F) = low_of(t);
        t->does = DOES_ROPE_GO;
        break;
    case 14:
        shares(0xF631, 0xD5C3, 2);
        break;
    case 16:
        say(19, owner);
        B3(0xF626) = 0xD6;
        L8D(0x8D0B) = 0x7F;
        menu_changed = 1;
        break;
    }
}

/* --- another leader ------------------------------------------------------------------------------------------- */

static void leads(u8 who)               /* 0xF51D */
{
    rec_t *t = RECS;
    u16 p = 0xEB05 + 8 * who, s;
    u8 v, i;

    leader = who;
    if (L8D(0x8D0C) == who)
        L8D(0x8D15) = NONE;
    if (B3(p + 1) & 0x80) {
        t = rec_find(who);
        if (!t)
            return;
        for (i = 0; i < 32; ++i) {
            v = ((u8 *)RECS)[i];
            ((u8 *)RECS)[i] = ((u8 *)t)[i];
            ((u8 *)t)[i] = v;
        }
        RECS->want = NEW;
    } else {
        if (!B3(p + 6))
            path_nearest(p);
        s = 0xED68 + (u8)(B3(p + 6) << 1);
        v = B3(p + 7);
        if (v >= B3(s + 1))
            --v;
        s = 0xEDB0 + 3 * (u16)(u8)(v + B3(s));
        v = map_now;
        for (i = 0; i < 3; ++i)
            B3(p + 2 + i) = B3(s + i);
        map_now = B3(p + 2);
        if (map_now != v)
            map_load();
        far_leaves(t);
        v = far_ground(p + 3);
        at_h = ((p + 4) & 0xFF00 | v) << 3;
        far_comes(p);
    }
    window_to_leader();
    gone = 0;
    L8D(0x8D16) = NONE;
    L8D(0x8D17) = NONE;
}

/* --- the pointer presses something ------------------------------------------------------------------------------- */

static void closes_all(void)            /* 0xCDBB */
{
    u8 v;

    thing_back();
    if (ended) {
        menu_state = 0x10;
        restarts = 1;
        return;
    }
    if (bag_state & 2) {
        bag_state &= ~2;
        return;
    }
    v = menu_state & 0x18;
    menu_state = v ? 0x10 : 2;
}

static void sure(u8 id1, u8 y1, u8 id2, u8 y2)      /* 0xCD51 */
{
    B3(0xD0A1) = id1;
    B3(0xD0A5) = y1;
    B3(0xD0A6) = id2;
    B3(0xD0AA) = y2;
    menu_changed = 1;
}

static void takes_up(u16 e)             /* 0xCE13 */
{
    u8 v;

    held = B3(e) - 13;
    B3(0xC8BA) = thing_width(held);
    B3(0xC8BB) = v = thing_height(held);
    if (pointer_y > 0x48 - v)
        pointer_y = 0x48 - v;
    mode |= 0x80;
}

static void owner_goes(void)            /* 0xF7AA */
{
    rec_t *t = rec_find(owner);

    if (t) {
        t->does = DOES_FETCH;
        t->way = held;
    }
}

static void done_with_thing(void)       /* 0xCCFE */
{
    thing_back();
    mode = 7;
}

/* The pointer has a thing, and presses somewhere. */
static void puts_down(void)             /* 0xCCD0 */
{
    u16 p = 0xECD9 + 7 * (u16)held;

    if (pointer_y >= 0x28) {
        if (B3(0xFB5D) != NONE)
            B3(0xFB5E) = held;
        if (B3(p) & 0x20)
            thing_leaves(p, owner);
    } else if (B3(0xD0CE) == 5) {
        owner_goes();
    } else if (!(B3(p) & 0x20)) {
        say(34, owner);
        return;
    }
    done_with_thing();
}

/* It is over the rucksack. 1: done. */
static u8 into_bag(void)                /* 0xCC78 */
{
    u16 p, s;

    if (!(mode & 0xC0) || !(B3(0xECD9) & 0x20) || !held)
        return 0;
    p = 0xECD9 + 7 * (u16)held;
    s = bag_free(owner);
    if (B3(p) & 0x20) {
        if (s) {
            B3(s) = B3(p - 1);
            B3(p) = 0x24;
        }
        done_with_thing();
        return 1;
    }
    if (!s)
        return 1;
    bag_state |= 1;
    owner_goes();
    done_with_thing();
    return 1;
}

static void presses(u16 e)
{
    u8 v = B3(e + 4);

    clicks = 1;
    switch (v) {
    case 0:
        break;
    case 5:
        closes_all();
        break;
    case 6:
        pauses = 1;
        break;
    case 7:
        tune_off ^= 1;
        break;
    case 8:
        sure(11, 16, 12, 17);
        break;
    case 9:
        gives_up();
        break;
    case 10:
    case 11:
        takes_up(e);
        break;
    case 16:
        sure(0x87, 6, 0x88, 7);
        restarts = 1;
        break;
    case 17:
        sure(0x87, 6, 0x88, 7);
        break;
    default:
        if (v < 5) {
            B3(0xD0B0) = (v - 1) | 0x80;
            menu_state = 0x0A;
            B3(WIN2 + X) = 9;
            B3(WIN2 + Y) = 4;
            B3(WIN2 + W) = 3;
            B3(WIN2 + H) = 1;
        } else if (v < 16) {
            leads(v - 12);
        }
    }
}

/* The switch between "take" and "use", or the way back of someone who goes to a thing. */
void gives_up(void)                     /* 0xCD83 */
{
    rec_t *t;

    if (B3(0xD0BA) == 0x8A) {
        mode = mode == 8 ? 6 : 8;
        B3(0xD142) ^= 0x76;
        menu_changed = 1;
        return;
    }
    t = rec_find(owner);
    if (t && t->does == DOES_FETCH) {
        t->does = DOES_FOLLOW;
        t->want = NEW;
    }
}

/* Fire and a direction beside the entries move the window: 16 rows, or a column. */
static void window_drags(u16 win, u8 way)
{
    static const u8 ways[9] = { 0, 1, 2, 4, 5, 6, 8, 9, 10 };
    u8 v = ways[way];
    u16 p;

    if (v & 3) {
        p = W3(win + 11);               /* where its rows are: a table of screen addresses */
        if (v & 1 ? p - 16 >= 0x8D4D : p + 16 < 0x8E3E) {
            p += v & 1 ? -16 : 16;
            B3(win + 11) = p;
            B3(win + 12) = p >> 8;
        }
    }
    if (v & 4 && B3(win + COL))
        --B3(win + COL);
    if (v & 8 && B3(win + COL) + 1 <= 0x20 - B3(win + FULL_W))
        ++B3(win + COL);
    menu_changed = 1;
}

/* The fire button. */
static void fires(void)                 /* 0xCAF4 */
{
    u8 second = menu_state & 0x18, n = second ? 10 : 8, v, m = mode;
    u16 e = second ? ENTRY2(0) : ENTRY1(0), win = second ? WIN2 : WIN1;

    if (stick_now < 9) {
        pressed = 0;
        return;
    }
    for (; n; --n, e += 5) {
        v = (B3(e + 1) << 3) - 1;
        if (v >= pointer_x || (u8)(v + 26) < pointer_x)
            continue;
        v = B3(e + 2);
        if ((u8)(v - 1) >= pointer_y || (u8)(v + ((B3(e) & 0x7F) < 5 ? 25 : 17)) < pointer_y)
            continue;
        if (pressed)
            return;
        pressed = 0xFF;
        if (B3(e) == 13 && into_bag())
            return;
        if (mode & 0xC0) {
            puts_down();
            return;
        }
        v = B3(e + 3);
        if (v != 0xFF) {
            v &= m;
            if (!v)
                return;
            if (v == 8) {
                held = B3(e) - 13;
                gives_up();
                uses(held);
                return;
            }
        }
        presses(e);
        return;
    }
    if (mode & 0xC0) {
        puts_down();
        return;
    }
    v = stick_now - 9;
    if (!v)
        return;
    B3(0xC892) = 1;                     /* the button moves for a pass */
    window_drags(win, v);
}

/* The menus, once in a pass. */
void menus_pass(void)                   /* 0xC8D4 */
{
    if (!menu_state)
        return;
    if (B3(0xC892))
        --B3(0xC892);
    if ((menu_state & 0x1B) != 3 && (menu_state & 0x1B) != 0x18)
        return;
    if (menu_state & 0x38)
        belongings();
    else
        names();
    fires();
}

void menu_key(void)
{
    if (menu_state)
        return;
    menu_state = 1;
    first_opens();
    if (!(RECS->does & FIXED))
        RECS->want = 0;
}

/* The pointer goes 6 pixels. */
void menu_control(void)                 /* 0xCA49 */
{
    static const u8 ways[9] = { 0, 1, 2, 4, 5, 6, 8, 9, 10 };   /* 1 up, 2 down, 4 left, 8 right */
    u8 w, v;

    if (stick_now >= 9)
        return;
    if (menu_state == 3)
        w = B3(WIN1 + FULL_W);
    else if (menu_state == 0x18)
        w = B3(WIN2 + FULL_W);
    else
        return;
    w = (u8)(w - B3(0xC8BA)) << 3;
    v = ways[stick_now];
    if (v & 1)
        pointer_y = pointer_y < 6 ? 0 : pointer_y - 6;
    if (v & 2) {
        pointer_y += 6;
        if (pointer_y >= 0x48 - B3(0xC8BB))
            pointer_y = 0x48 - B3(0xC8BB);
    }
    if (v & 4)
        pointer_x = pointer_x < 6 ? 0 : pointer_x - 6;
    if (v & 8) {
        pointer_x += 6;
        if (pointer_x >= w)
            pointer_x = w;
    }
}

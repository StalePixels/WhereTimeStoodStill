/* What the player does with the leader. */
#include "rules.h"

/* Hunger and thirst of the first of the four take the leader's strength away, whoever leads. */
static void starves(void)               /* 0xD6DD */
{
    u8 dead;

    if (pass_low & 0x1F)
        return;
    if (!B3(0xD5C5)) {
        dead = B3(0xD5C4) < 3;
        B3(0xD5C4) = dead ? 0 : B3(0xD5C4) - 2;
        if (dead)
            goto dies;
    }
    if (B3(0xD5C6))
        return;
    if (B3(0xD5C4) && --B3(0xD5C4))
        return;
dies:
    RECS->want = NEW | 11;
    RECS->does = DEAD | FIXED;
}

void leader_control(void)
{
    rec_t *t = RECS;
    u8 v = stick_now, way;

    if (space_key)
        menu_key();
    if (menu_state & 0x19) {
        menu_control();
        return;
    }
    if (t->does & FIXED || (t->does & 15) >= 3)
        return;
    way = t->face & 0xFC;
    if (v) {
        idle = 0;
    } else {
        if (idle == NONE || ++idle >= 0x41) {
            if (idle != NONE) {
                idle = NONE;
                B3(0xF00B) = B3(0xDB05);
                B3(0xF00C) = B3(0xDB06);
            }
            if ((t->does & 15) >= 2)
                return;
            v = way == WET ? 0 : 10;
            goto set;
        }
    }
    v = L8D(0x8D3B + v);
    if (v >= 6 && L96(0x9631))
        v -= 5;
set:
    if (way == LOW && v >= 6)
        v -= 5;
    if (v != t->want)
        t->want = v | NEW;
    starves();
}

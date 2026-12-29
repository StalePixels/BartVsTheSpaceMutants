/* The list of a level and its floors: what is near the picture. It moves on
 * only when the picture turns, as in the original. */
#include "rules.h"
#include "touch.h"
#include "levels.h"

#define ENTRY 10
#define FLOOR 6
#define AGAIN 0x80              /* flags of an entry: it can come */
#define OUT   0x20              /* it is out now */

/* Distances from the left edge of the picture. */
#define FLOORS_LEFT  0x28
#define FLOORS_RIGHT 0xD8
#define COME_RIGHT   0x100
#define GO_LEFT      0x20
#define GO_RIGHT     0x120


static uint16_t big(uint16_t a)
{
    return (uint16_t)orig_byte(a) << 8 | orig_byte(a + 1);
}

static uint16_t entry_edge(uint16_t a, uint16_t x)
{
    while (x >= orig_word(a))
        a += ENTRY;
    while (x < orig_word(a - ENTRY))
        a -= ENTRY;
    return a;
}

static uint16_t floor_edge(uint16_t a, uint16_t x, uint8_t part)
{
    while (x >= big(a + part))
        a += FLOOR;
    while (x < big(a + part - FLOOR))
        a -= FLOOR;
    return a;
}

static void windows(void)
{
    x_from = camera < GO_LEFT ? 0 : camera - GO_LEFT;
    x_to = camera + GO_RIGHT;
    if (at.floors) {
        floor_from = floor_edge(floor_from, camera + FLOORS_LEFT, 2);
        floor_to = floor_edge(floor_to, camera + FLOORS_RIGHT, 0);
    }
    come_from = entry_edge(come_from, camera);
    come_to = entry_edge(come_to, camera + COME_RIGHT);
    list_from = entry_edge(list_from, camera < GO_LEFT ? 0 : camera - GO_LEFT);
    list_to = entry_edge(list_to, camera + GO_RIGHT);
}

static void come(void)
{
    thing_t *t = things;
    uint8_t left = THINGS;
    uint16_t e;
    uint8_t flags;

    for (e = come_from; e < come_to; e += ENTRY) {
        flags = orig_byte(e + 8);
        if (flags & OUT)
            continue;
        orig_put(e + 8, flags | OUT);
        if (!(flags & AGAIN))
            continue;
        while (t->flags & LIVE) {
            ++t;
            if (!--left) {
                orig_put(e + 8, flags);
                return;
            }
        }
        t->flags = flags | OUT;
        t->shift = orig_byte(e + 9);
        t->kind = orig_byte(e + 6);
        t->entry = e;
        t->x = orig_word(e + 2);
        t->y = (t->y & 0xFF00) | (uint8_t)(orig_byte(e + 4) + at.list_y);
        t->script = orig_word(at.kinds + t->kind);
        t->wait = 1;
        t->ax = t->ay = 0;
        t->vx = t->vy = 0;
        t->x_part = t->y_part = 0;
        t->table = at.frames;
        if (at.new_touch != TOUCH_STAYS)
            t->touch = 0x80;
        ++t;
        if (!--left)
            return;
    }
}

void *list_turn(void)
{
    uint8_t i;

    if (!turn)
        return 0;
    screen += turn;
    paint_count = 0;                    /* it was for the picture before */
    windows();
    come();
    for (i = 0; at.turn_hits && i < THINGS; ++i)
        things[i].touch = (things[i].touch & 0x80) | 2;
    turn = 0;
    return 0;
}

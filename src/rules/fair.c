/* The games of the fair, level 3: throws at smileys and balloons, and the nine doors.
 * The addresses are in the scripts of the original (docs/map.md). Its scripts hold the
 * state of the doors themselves: the colour that a door paints is a byte of its script. */
#include "rules.h"
#include "touch.h"
#include "levels.h"

#define THROWS     3
#define THROW_KIND 0x60
#define THROW_AT   0xC4A1       /* the script of what he throws */
#define HAND_X     6
#define HAND_Y     0x0C

#define SMILEYS    0x108        /* the first cell: row 8, column 8 */
#define BALLOONS   0x10F
#define A_ROW      32
#define IS_RED     0x48         /* a cell that is hit */
#define IS_HIT     0x40
#define RESULT_1   0xC540       /* where the script goes on: a word in it */
#define RESULT_2   0xC852
#define COINS_WON  5

#define ROW_START  0x44
#define ROW_STEP   0x28

#define DOOR_RED   0x18
#define DOOR_FLIP  0x10
#define DOOR_AGAIN 11           /* the colour is in the script twice */
#define DOORS_OPEN 0x17C0

static uint8_t throws, fire_was, doors_done, at_doors;

/* The colour in the script of each door, row by row. */
static const uint16_t doors[9] = {
    0xC91E, 0xCA25, 0xCA45, 0xCA65, 0xCA85, 0xCAA5, 0xCAC5, 0xCAE5, 0xCB05
};

/* The touch actions of the doors. Each is a row of calls in the original, one for each
 * door that it flips, after one for Bart. The last is a jump. */
#define DOOR_FIRST  0xD712
#define DOOR_LAST   0xD778
#define A_CALL      0xCD
#define CALL_SIZE   3

/* Three in a row of nine, as bits. */
static const uint16_t rows_3[8] = { 0x007, 0x038, 0x1C0, 0x049, 0x092, 0x124, 0x111, 0x054 };
static const uint16_t blue_3[4] = { 0x02A, 0x0A2, 0x0A8, 0x08A };

static uint16_t cells_hit(uint16_t first, uint8_t is)
{
    const uint8_t *c = cell_colours + first;
    uint16_t bits = 0, bit = 1;
    uint8_t y, x;

    for (y = 3; y; --y) {
        for (x = 3; x; --x) {
            if (*c == is)
                bits |= bit;
            bit <<= 1;
            c += 2;
        }
        c += 2 * A_ROW - 6;
    }
    return bits;
}

static void result(uint16_t at_word, uint16_t bits, const uint16_t *wins, uint8_t n)
{
    uint16_t to = orig_word(at_word) == 0 ? 0 : (at_word == RESULT_1 ? 0xC54A : 0xC85C);

    for (; n; --n)
        if (bits == *wins++) {
            to = at_word == RESULT_1 ? 0xC542 : 0xC854;
            for (n = COINS_WON; n; --n)
                coin_give();
            points(0x00, 0x05);
            break;
        }
    orig_put(at_word, (uint8_t)to);
    orig_put(at_word + 1, to >> 8);
}

void fair_start(void)
{
    throws = fire_was = doors_done = at_doors = 0;
}

static void all_go(void)
{
    uint8_t i;

    for (i = 0; i != THINGS; ++i)
        things[i].flags &= ~LIVE;
}

/* The catapult rests during a game. */
uint8_t fair_busy(void)
{
    return throws || at_doors;
}

static void word_put(uint16_t a, uint16_t v)
{
    orig_put(a, (uint8_t)v);
    orig_put(a + 1, v >> 8);
}

/* Returns how many bytes of the script it skips. */
uint8_t fair_own(thing_t *t, uint16_t a)
{
    thing_t *s = &things[SHOT];
    uint8_t i, fire;

    switch (a) {
    case 0xC6CB:
        throws = THROWS;
        break;
    case 0xC6F9:                        /* a throw for each press of fire */
        if (!throws)
            return 4;
        fire = keys & KEY_FIRE;
        if (fire && !fire_was && !(s->flags & LIVE)) {
            --throws;
            *s = things[0];
            s->flags = LIVE | HIDDEN;
            s->kind = THROW_KIND;
            s->entry = 0;
            s->wait = 1;
            s->script = THROW_AT;
            s->x = bart.x + HAND_X;
            s->y = bart.y + HAND_Y;
            s->touch = 0;
        }
        fire_was = fire;
        break;
    case 0xC5EF:
        result(RESULT_1, cells_hit(SMILEYS, IS_RED), rows_3, 8);
        break;
    case 0xC55C:
        result(RESULT_2, cells_hit(BALLOONS, IS_HIT), blue_3, 4);
        break;
    case 0xC95A:
        if (doors_done) {
            all_go();
            return 4;
        }
        break;
    case 0xC98F:                        /* all doors are red: the way is free */
        for (i = 0; i != 9; ++i)
            if (orig_byte(doors[i]) != DOOR_RED)
                return 0;
        bart.most = DOORS_OPEN;
        doors_done = 1;
        at_doors = 0;
        break;
    case 0xC9F4:
        all_go();
        t->flags |= LIVE;
        break;
    case 0xC8CA:
        at_doors = 1;
        break;
    case 0xC7D1:                        /* where the next one of a row starts */
        word_put(0xD031, ROW_START);
        t->y = ROW_START + ROW_STEP;
        break;
    case 0xC4B6:
        word_put(0xD013, ROW_START);
        break;
    }
    return 0;
}

/* 1: it was one of the fair's actions. */
uint8_t fair_touch(thing_t *t, uint16_t action)
{
    uint8_t call, flipped;
    uint16_t door;

    if (action == 0xD6A0) {             /* a game costs a coin, which he chooses in the menu */
        if (game.using == COIN && game.using_for == USED_FOR && touch_bart(t) && coin_take())
            touch_changes(t);
        return 1;
    }
    if (action == 0xD842) {             /* a shot takes it, and what hangs on it falls */
        if (!touch_shot(t))
            return 1;
        t->flags = 0;
        if (t->link) {
            t = &things[(uint8_t)(t->link - 1) / sizeof(thing_t)];
            t->wait = 1;
            t->script = 0xCE19;
        }
        return 1;
    }
    if (action < DOOR_FIRST || action > DOOR_LAST)
        return 0;
    if (pass_count & 0x0F || !(keys & KEY_FIRE) || !touch_bart(t))
        return 1;
    do {
        action += CALL_SIZE;
        call = orig_byte(action);
        door = orig_word(orig_word(action + 1) + 1);    /* it starts with LD A,(door) */
        flipped = orig_byte(door) ^ DOOR_FLIP;
        orig_put(door, flipped);
        orig_put(door + DOOR_AGAIN, flipped);
    } while (call == A_CALL);
    return 1;
}

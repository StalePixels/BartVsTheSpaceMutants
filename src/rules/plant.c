/* Level 5, the power plant: the doors with a code, and the lift that Bart calls. A sign tells the code of the
 * floor. At a door fire starts, left and right turn the number, fire tries it and down
 * leaves. The codes and the texts are the original's (docs/map.md). */
#include "rules.h"
#include "touch.h"
#include "levels.h"

#define CODES       0xD890      /* a byte for each floor, BCD */
#define CODE_TEXTS  0xCA15      /* the same as two characters each */
#define SIGN_TEXT   0x91AA      /* where the sign has them */
#define ASK_TEXT    0x9176
#define ASK_PLACE   0x10C7
#define NUMBER_TEXT 0x9188
#define NUMBER_PLACE 0x10EF
#define SHORT       0x0201
#define LAST_CODE   0x49
#define NO_CHAR     0x3D        /* the empty character of the font */

#define DOOR_SHUT   0x06
#define DOOR_OPEN   0x44
#define SOUND_DOOR  11
#define SHORT_QUAKE 16
#define PEST_ACTION 0x08        /* the touch action of what crawls about */

/* --- the lift that Bart calls ---
 *
 * There are two on each floor, and one in the basement, which is floor 0. The thing is
 * the mark that shows where the lift is, 8 pixels for a floor. */
#define LIFT_WAITS  0x38        /* kinds of the mark */
#define LIFT_COMES  0x3A
#define LIFT_INSIDE 0x3E
#define LIFT_LEAVES 0x42
#define FLOORS_LEFT 0xD4B8      /* where the lifts are, a word for each floor */
#define FLOORS_RIGHT 0xD4C6
#define RIGHT_ONE   0x10        /* in the flags of the mark: the other lift of the floor */
#define MARK_BOX    0xD41E      /* the box of the mark moves with it */
#define MARK_BOXES  0xC577
#define MARK_STEP   8
#define TOP_FLOOR   5

static uint8_t asks, number;
static int8_t mark_moves;

void plant_lift(thing_t *t, uint16_t action)
{
    switch (action) {
    case 0xD564:                        /* fire calls it */
        if (keys & KEY_FIRE && touch_bart(t))
            touch_become(t, LIFT_COMES);
        break;
    case 0xD535:                        /* it is there: up goes in, a step leaves it */
        if (!(t->touch & 0x80))
            break;
        if (keys & (KEY_LEFT | KEY_RIGHT)) {
            touch_become(t, LIFT_LEAVES);
        } else if (game.lift == game.floor && keys & KEY_UP) {
            bart.held = 1;
            touch_become(t, LIFT_INSIDE);
        }
        break;
    case 0xD4D2:                        /* the floor is chosen: fire goes there */
        if (!(keys & KEY_FIRE))
            break;
        if (game.floor)                 /* he does not leave it in the basement */
            bart.held = 0;
        if (game.floor && game.lift == game.floor) {
            touch_become(t, LIFT_LEAVES);
            break;
        }
        game.lift = game.floor;
        game.walk = 3;
        game.walk_to = orig_word((t->flags & RIGHT_ONE ? FLOORS_RIGHT : FLOORS_LEFT) + 2 * game.floor);
        touch_become(t, LIFT_WAITS);
    }
}

/* The code of the mark's scripts. Returns how many bytes of the script it skips. */
static uint8_t lift_own(thing_t *t, uint16_t a)
{
    switch (a) {
    case 0xC594:
        t->x += game.lift * MARK_STEP;
        break;
    case 0xC57D:
        orig_put(MARK_BOX, orig_byte(MARK_BOXES + game.lift));
        break;
    case 0xC58E:
        t->x += mark_moves;
        break;
    case 0xC470:                        /* inside: left and right choose */
        mark_moves = 0;
        if (pass_count & 7)
            break;
        if (keys & KEY_LEFT) {
            if (game.floor) {
                --game.floor;
                mark_moves = -MARK_STEP;
            }
        } else if (keys & KEY_RIGHT && game.floor < TOP_FLOOR) {
            ++game.floor;
            mark_moves = MARK_STEP;
        }
        break;
    case 0xC5B9:                        /* it comes, a floor in 64 passes */
        if (game.lift == game.floor)
            return 4;
        if (pass_count & 0x3F)
            break;
        if (game.lift > game.floor) {
            --game.lift;
            t->x -= MARK_STEP;
        } else {
            ++game.lift;
            t->x += MARK_STEP;
        }
    }
    return 0;
}

void plant_start(void)
{
    asks = number = 0;
    mark_moves = 0;
}

/* While he turns the number he does not walk. */
uint8_t plant_busy(void)
{
    return asks;
}

static void leave(thing_t *t, uint8_t kind)
{
    asks = number = 0;
    touch_become(t, kind);
}

static void number_show(void)
{
    orig_put(NUMBER_TEXT, number >> 4 ? '0' + (number >> 4) : NO_CHAR);
    orig_put(NUMBER_TEXT + 1, '0' + (number & 15));
    text_show(NUMBER_TEXT, NUMBER_PLACE, SHORT);
    hint.on = HINT_ADDS;
}

void plant_door(thing_t *t)
{
    if (!asks) {
        if (keys & KEY_FIRE && touch_bart(t)) {
            asks = 1;
            text_show(ASK_TEXT, ASK_PLACE, SHORT);
        }
        return;
    }
    if (hint.on)
        return;
    if (keys & KEY_DOWN) {
        leave(t, DOOR_SHUT);
        return;
    }
    if (keys & KEY_FIRE) {
        if (number == orig_byte(CODES + game.floor)) {
            sound = SOUND_DOOR;
            leave(t, DOOR_OPEN);
            return;
        }
        number = 0;
    } else if (keys & KEY_LEFT) {
        if (!number--)
            number = LAST_CODE;
        else if ((number & 15) == 15)
            number -= 6;
    } else if (keys & KEY_RIGHT) {
        if (number == LAST_CODE)
            number = 0;
        else if ((++number & 15) == 10)
            number += 6;
    }
    number_show();
}

uint8_t plant_own(thing_t *mark, uint16_t a)
{
    thing_t *t = things;
    uint16_t from;
    uint8_t i;

    if (a == 0xC9FE) {                  /* the sign of this floor */
        from = CODE_TEXTS + 2 * game.floor;
        orig_put(SIGN_TEXT, orig_byte(from));
        orig_put(SIGN_TEXT + 1, orig_byte(from + 1));
    } else if (a == 0xCA4B) {           /* what crawls about goes */
        for (i = THINGS; i; --i, ++t)
            if (orig_byte(at.touch_boxes + 3 * t->kind) == PEST_ACTION)
                t->flags = 0;
    }
    if (a == 0xCA7C)
        quake = SHORT_QUAKE;
    return lift_own(mark, a);
}

/* The objects: down opens the menu, fire goes to the next object, and letting
 * down go uses it. Also the time. */
#include "rules.h"
#include "touch.h"
#include "levels.h"

#define NEXT_EVERY  0x1F        /* fire counts once in 32 passes */
#define SOUND_NEXT  6
#define SPECS_TIME  250
#define TICKS       50          /* passes to a unit of time */

/* The original's templates of the two shots: 25 bytes of a thing, from its kind. */
#define ROCKET      0x7A97
#define CHERRY      0x79DC
#define SHOT_BYTES  25

static uint8_t open, tick;

/* The menus of the levels, in the original's order. OBJECTS is the end. */
static const uint8_t menus[5][12] = {
    { SPECS_ON, COIN, CAN, ROCKET_GUN, BOMB, WHISTLE, MAGNET, WRENCH, KEY, PAUSE, EXIT, OBJECTS },
    { SPECS_ON, COIN, MAGNET, PAUSE, EXIT, OBJECTS },
    { SPECS_ON, COIN, MAGNET, CATAPULT, PAUSE, EXIT, OBJECTS },
    { SPECS_ON, COIN, DART_GUN, PAUSE, EXIT, OBJECTS },
    { COIN, DONUTS, PAUSE, EXIT, OBJECTS }
};

static uint8_t menu_at(uint8_t place)
{
    const uint8_t *m = menus[level - 1];

    return m[place];
}

void menu_first(void)
{
    object_place = 0;
    object = menu_at(0);
}

static uint8_t is_there(uint8_t n)
{
    if (n == SPECS_ON || n == PAUSE || n == EXIT)
        return 1;
    if (n == COIN)
        return 1;
    return n == CAN || n == CATAPULT || n == DART_GUN ? spray.cans : have[n];
}

static void shoot(uint16_t from, uint8_t shift, int8_t right, int8_t left)
{
    uint8_t *to = &things[SHOT].kind;
    uint8_t i;

    for (i = 0; i != SHOT_BYTES; ++i)
        *to++ = orig_byte(from + i);
    things[SHOT].flags = bart.right ? LIVE | LEFT : LIVE;
    if (shift)
        things[SHOT].shift = shift;
    things[SHOT].x = bart.x + (bart.right ? right : left);
}

/* The catapult of level 3 and the dart gun of level 4: with fire. */
#define CATAPULT_SHOT 0x9B8D
#define DART_SHOT     0x9B4C
#define GUN_DOWN      0x0E      /* they start this far below Bart's y */
#define GUN_LOAD      5         /* shots from one pick-up */

void gun_pass(void)
{
    if (level < 3 || level == 5 || !spray.cans || !(keys & KEY_FIRE) || things[SHOT].flags & LIVE)
        return;
    if (level == 3 && (keys & KEY_DOWN || fair_busy()))
        return;
    if (!spray.left--) {
        spray.left = GUN_LOAD - 1;
        if (!--spray.cans)
            return;
    }
    if (level == 3)
        shoot(CATAPULT_SHOT, 0, 8, -8);
    else
        shoot(DART_SHOT, 0, 8, -1);
    things[SHOT].y = bart.y + GUN_DOWN;
    things[SHOT].touch |= 0x80;
}

/* Level 5: a donut falls where Bart is. Its script shakes the ground, and what crawls
 * about goes. */
#define DONUT_KIND   0x46
#define DONUT_SCRIPT 0xCA21
#define DONUT_Y      0x14

static void donut_falls(void)
{
    thing_t *t = things;
    uint8_t i;

    if (!have[DONUTS])
        return;
    --have[DONUTS];
    for (i = THINGS; i; --i, ++t)
        if (!(t->flags & LIVE)) {
            t->flags = LIVE;
            t->shift = 0;
            t->entry = 0;
            t->x = bart.x;
            t->y = DONUT_Y;
            t->touch = 0;
            touch_become(t, DONUT_KIND);
            t->script = DONUT_SCRIPT;
            return;
        }
}

static void use(void)
{
    game.using = object;
    game.using_for = USED_FOR;
    switch (object) {
    case SPECS_ON:
        game.specs = game.specs ? 3 : SPECS_TIME;
        break;
    case ROCKET_GUN:
        if (bart.y != at.ground || !have[object])
            break;
        --have[object];
        shoot(ROCKET, 0, 0x18, -0x10);
        things[SHOT].touch |= 0x80;
        break;
    case BOMB:
        if (!have[object])
            break;
        --have[object];
        shoot(CHERRY, 3, 0x0C, -8);
        things[SHOT].y = bart.y;
        break;
    case DONUTS:
        donut_falls();
        break;
    case PAUSE:
        game.paused = 1;
        break;
    }
    menu_first();
}

/* --- the shops ---
 *
 * 12 bytes for each: for two objects a picture, a name and the counter. */
#define SHOPS       0x7BF8
#define SHOP_SIZE   12
#define COUNTERS    0x5B0F      /* the counter of the key. The others follow */
#define CHOICE_SIZE 6

/* The objects of the counters, in their order. */
static const uint8_t counter_of[] = { KEY, WRENCH, ROCKET_GUN, BOMB, WHISTLE, MAGNET };

static void shop_pass(void)
{
    static uint8_t second;
    const uint8_t *of = counter_of;

    if (pass_count & 7)
        return;
    if (keys & KEY_RIGHT)
        second = CHOICE_SIZE;
    else if (keys & KEY_LEFT)
        second = 0;
    object = of[(uint8_t)(orig_word(SHOPS - SHOP_SIZE + bart.held + second + 4) - COUNTERS)];
    if (!(keys & KEY_FIRE) || !coin_take())
        return;
    ++have[object];
}

void menu_pass(void)
{
    if (game.specs)
        --game.specs;
    if (!tick || !--tick) {
        tick = TICKS;
        if (game.time)
            --game.time;
        else {
            time_again();
            game.safe = 0;
            bart_hurt();
        }
    }
    if (game.using_for && !--game.using_for)
        game.using = 0;
    if (bart.held) {
        if (level == 1)
            shop_pass();
        return;
    }
    if (!open) {
        open = keys & KEY_DOWN;
        return;
    }
    if (!(keys & KEY_DOWN)) {
        open = 0;
        use();
        return;
    }
    if (pass_count & NEXT_EVERY || !(keys & KEY_FIRE))
        return;
    sound = SOUND_NEXT;
    do {
        object = menu_at(++object_place);
        if (object == OBJECTS)
            menu_first();
    } while (!is_there(object));
}

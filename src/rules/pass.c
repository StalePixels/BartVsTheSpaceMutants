/* The rules of level 1 in the order of the original's pass, and what only that
 * level has. The addresses are those of its code, from docs/map.md. */
#include "rules.h"
#include "touch.h"
#include "tables.h"
#include "bank.h"
#include "far.h"


#define PICTURE_TOP   0x2C
#define BART_X        0x15
#define DOOR_RIGHT    0x2B4A
#define DOOR_LEFT     0x0438
#define SOUND_WHISTLE 12
#define BOSS_HITS     20
#define BOSS_LOW      0x98
#define BOSS_EDGE     0xE0
#define RODS          16
#define RODS_AT_ONCE  4
#define SOUND_ROD     3
#define SOUND_DOOR    11
#define WAKES_KIND    0x8A
#define WAKES_AT      0xF0
#define FALLS_KIND    0x98
#define FALLS_SCRIPT  0xC651
#define BALL_KIND     0xB6
#define BALL_PLACE    7
#define EXIT_KIND     0x6A
#define EXIT_LOW      0x5A
#define EXIT_HITS     4
#define FLOORS        5
#define LIFT_1        0xD607   /* where each floor is: a word for each, the first at 1 */
#define LIFT_2        0xD66A
#define HINT_PLACE    0x10A0
#define HINT_HOW      0x9101
#define COINS_FOR_LIFE 0x15
#define SOUND_LIFE    4
#define START_COINS   0x10
#define START_LIVES   3

static uint16_t seed = 0x1234;
#ifdef HOST
extern uint8_t test_random(void);
#endif

#define QUAKE_TIME     64
#define SKIP_AT        0x0F     /* how many bytes it skips is this far after its code */

static thing_t *guard;          /* the last one before the way out, or who helps him */

uint8_t action_of(uint16_t a)
{
    const action_t *t = actions_now;

    for (; t->at; ++t)
        if (t->at == a) {
            action_places = t->places;
            return t->action;
        }
    return ACT_NONE;
}

uint16_t script_of(uint8_t kind)
{
    return orig_word(at.kinds + kind);
}

/* The original takes the R register. A test gives the numbers itself. */
uint8_t rules_random(void)
{
#ifdef HOST
    return test_random();
#endif
    seed ^= seed << 7;
    seed ^= seed >> 9;
    seed ^= seed << 8;
    return seed & 0x7F;
}

uint8_t touch_of(uint16_t a)
{
    const touch_at_t *t = touches_now;

    for (; t->at; ++t)
        if (t->at == a)
            return t->is;
    return TOUCH_OWN;
}

uint16_t checkpoint_before(uint16_t x)
{
    uint16_t a = at.checkpoints;

    while (x >= orig_word(a)) {
        if (!orig_word(a))              /* past the last one he stays where he is */
            return x;
        a += 2;
    }
    return orig_word(a - 2);
}

static uint8_t digits_add(uint8_t a, uint8_t b, uint8_t *carry)
{
    uint8_t low = (a & 15) + (b & 15) + *carry, high = (a >> 4) + (b >> 4);

    if (low > 9) {
        low -= 10;
        ++high;
    }
    *carry = high > 9;
    if (high > 9)
        high -= 10;
    return high << 4 | low;
}

/* Adds to the last four digits of the score, as the original: two digits each. */
void points(uint8_t low, uint8_t high)
{
    uint8_t carry = 0;

    game.score[2] = digits_add(game.score[2], low, &carry);
    game.score[1] = digits_add(game.score[1], high, &carry);
    game.score[0] = digits_add(game.score[0], 0, &carry);
}

/* Where the original has the time of each level: three digits, a byte each. Level 1
 * starts with the time that it gives again. That one is hundreds only. */
static const uint16_t time_at_room[5] = { 0, 0xBC3D, 0xBA2E, 0xB9D5, 0xB873 };
static const uint16_t again_at_room[5] = { 0xC295, 0xC2B5, 0xC2B8, 0xD489, 0xD2F2 };

void time_again(void)
{
    game.time = orig_byte(again_at_room[level - 1]) * 100;
}

void time_first(void)
{
    uint16_t a = time_at_room[level - 1];

    if (a)
        game.time = orig_byte(a) * 100 + orig_byte(a + 1) * 10 + orig_byte(a + 2);
    else
        time_again();
}

static void life(void)
{
    ++game.lives;
    sound = SOUND_LIFE;
}

void coin_give(void)
{
    if ((++game.coins & 0x0F) > 9)
        game.coins += 6;
    if (level < 3 && game.coins >= COINS_FOR_LIFE) {    /* 15 are a life, and 10 of them go */
        game.coins -= 0x10;
        life();
    }
    points(0x50, 0x00);
}

uint8_t coin_take(void)
{
    if (!game.coins)
        return 0;
    if (!(game.coins-- & 0x0F))
        game.coins -= 6;
    return 1;
}

/* The bully at the end of level 1: a shot hits him, and so does one that helps, when
 * it is over the right edge while he is on the ground. */
static void boss_hit(thing_t *t)
{
    if ((uint8_t)t->y == BOSS_LOW && guard && guard->flags & LIVE &&
        (uint8_t)(guard->x - camera) >= BOSS_EDGE)
        guard->flags = 0;
    else if (!touch_shot(t))
        return;
    if (!--game.boss)
        touch_changes(t);
}

/* Level 5: the rods. Bart carries 4 at most, and puts one down in 32 passes. */
static void rod_take(thing_t *t)
{
    if (game.carried == RODS_AT_ONCE)
        return;
    t->flags = 0;
    ++game.carried;
    points(0x00, 0x01);
    sound = SOUND_ROD;
}

/* The places of the rods in the basement: two rows of eight cells. Those with a rod
 * flash, one looked at in each pass. */
#define PLACES_X     8
#define PLACES_Y     17
#define FLASHES      0x80       /* in the colours of a cell: the view turns ink and paper */

static void rods_flash(void)
{
    uint8_t i = pass_count & 15;
    paint_t *p = paints + paint_count;

    if (i >= game.placed || paint_count == PAINTS)
        return;
    p->column = PLACES_X + ((i & 7) << 1);
    p->row = PLACES_Y + (i & 8 ? 2 : 0);
    p->columns = p->rows = 1;
    p->keep = (uint8_t)~FLASHES;
    p->add = pass_count & 16 ? FLASHES : 0;
    ++paint_count;
}

static void rod_put(void)
{
    rods_flash();
    if (pass_count & 0x1F || !game.carried)
        return;
    --game.carried;
    points(0x00, 0x01);
    goal_done();
    if (++game.placed == RODS)
        game.won = 1;
}

/* Level 2: what carries Bart. It takes so many jumps, then it falls. */
static void falls_later(thing_t *t)
{
    if (t->kind == WAKES_KIND && t->count == WAKES_AT)
        t->count = 1;
    if (bart.v < 0 || !touch_bart(t))
        return;
    if (bart.in_air && touch_hit(t)) {
        t->kind = FALLS_KIND;
        t->script = FALLS_SCRIPT;
        t->wait = 1;
        t->shift = 0;
    }
    if (t->kind == WAKES_KIND) {        /* it carries him in its middle frames only */
        if (!t->frame || t->frame == 4)
            return;
        t->count = 0xFF;
    }
    bart_stands(t);
}

/* A door that takes him to another place, once. */
static void door_once(thing_t *t, uint16_t to)
{
    if (!touch_bart(t))
        return;
    game.walk = 3;
    game.walk_to = to;
    orig_put(at.touch_boxes + 3 * t->kind, 0);
}

/* Level 5: the lifts. Fire and up go in, then up or down goes a floor. */
static void lift_in(thing_t *t)
{
    if (keys & KEY_FIRE && keys & KEY_UP && touch_bart(t)) {
        bart.held = 1;
        touch_changes(t);
    }
}

static void lift_go(thing_t *t, uint16_t floors)
{
    if (keys & KEY_FIRE || !(keys & (KEY_UP | KEY_DOWN)))
        return;
    if (keys & KEY_DOWN) {
        if (game.floor > 1)
            --game.floor;
        else
            floors = 0;
    } else {
        if (game.floor < FLOORS)
            ++game.floor;
        else
            floors = 0;
    }
    if (floors) {
        game.walk = 3;
        game.walk_to = orig_word(floors + 2 * game.floor);
    }
    bart.held = 0;
    touch_changes(t);
}

/* Level 2: Bart comes down on something that pops up or breaks. 1: he did. */
static uint8_t lands_on(const thing_t *t)
{
    if (!touch_bart(t) || bart.broke || bart.v < 0 || bart.hold != 0xFF)
        return 0;
    bart.broke = 1;
    return 1;
}

/* Level 2: the ball for the guard. It goes up from Bart's head, and hits the guard on
 * its way when it is beside him. */
static uint16_t swapped(uint16_t v)
{
    return v << 8 | v >> 8;
}

static void ball(thing_t *t)
{
    uint8_t hits;
    uint16_t a, b;

    if (!(uint8_t)(t->vy >> 8)) {
        if (touch_bart(t) && bart.in_air && bart.v >= 0)
            t->vy = 0xFD00 | (uint8_t)t->vy;
        return;
    }
    if ((uint8_t)t->y < 0x28 || (uint8_t)t->y >= 0x3C || !guard)
        return;
    a = swapped(t->x) + 0x18;           /* the original compares them like this */
    b = swapped(guard->x);
    if (a < b || (uint8_t)(a - b) >= 0x30)
        return;
    t->flags = 0;
    hits = guard->shift >> 3;
    if (!hits)
        return;
    if (--hits) {
        guard->shift = (guard->shift & 7) | hits << 3;
        return;
    }
    guard->flags = 0;
    game.won = 1;
}

static void ball_comes(const thing_t *t)
{
    thing_t *n = &things[BALL_PLACE];

    if (n->flags & LIVE || !touch_bart(t))
        return;
    n->kind = BALL_KIND;
    n->script = script_of(BALL_KIND);
    n->wait = 1;
    n->vx = n->vy = 0;
    n->ax = n->ay = 0;
    n->x = t->x;
    n->y = t->y + 0x0C;
    n->shift = 0;
    n->entry = 0;
    n->flags = LIVE;
}

/* Level 3: the way out. Bart falls on it four times, and it rests after each. */
static uint8_t exit_rests, exit_hits;

static void exit_hit(thing_t *t)
{
    if (exit_rests) {
        if (--exit_rests)
            return;
        t->frame = 0;
        if (!--exit_hits)
            touch_become(t, EXIT_KIND);
        return;
    }
    if (!touch_bart(t))
        return;
    if ((uint8_t)t->y < EXIT_LOW) {
        bart_hurt();
        return;
    }
    if (!bart.in_air || bart.v < 0)
        return;
    t->frame = 1;
    exit_rests = 0xFF;
}

/* What only one of the levels 2 to 5 has. */
static void touch_other(thing_t *t, uint16_t action, const uint8_t *box)
{
    uint8_t gives = box[BOX_BECOMES];

    if (level == 3 && fair_touch(t, action))
        return;
    if (level == 5 && action == 0xD454) {
        rod_put();
        return;
    }
    switch (action) {
    case 0xDFA5:                        /* level 2: it falls, and carries him on */
        falls_later(t);
        if (t->vx >> 8 && touch_bart(t))
            ++bart.x;
        return;
    case 0xDFBE: falls_later(t); return;
    case 0xDBDB: door_once(t, 0x0F5B); return;
    case 0xDBF4: door_once(t, 0x1E70); return;
    case 0xDBFD: door_once(t, 0x3780); return;
    case 0xD70D:                        /* level 4 */
        if (bart.v >= 0 && touch_bart(t)) {
            bart_stands(t);
        }
        return;
    case 0xD704:
        if (touch_bart(t))
            on_carrier = 1;
        return;
    case 0xD802: exit_hit(t); return;
    case 0xD693:                        /* level 3: it lifts him */
        if (touch_bart(t))
            bart.v = -0x100;
        return;
    case 0xDC06: ball(t); return;
    case 0xDC75: ball_comes(t); return;
    case 0xDEA8:                        /* level 2: it pops up */
        if (lands_on(t)) {
            t->flags &= ~HIDDEN;
            touch_changes(t);
            touch_ends = 0;
            t->vx = 0x100;
            t->vy = -0x400;
        }
        return;
    case 0xE042:                        /* level 2: it breaks after some landings */
        if (!(t->shift >> 3) || !lands_on(t))
            return;
        if (t->shift >> 3 == 1) {
            t->flags &= ~HIDDEN;
            touch_changes(t);
        } else {
            t->shift = (t->shift & 0xF8) - 8;
        }
        return;
    case 0xD57A: lift_in(t); return;
    case 0xD58E: lift_go(t, LIFT_1); return;
    case 0xD615: lift_go(t, LIFT_2); return;
    case 0xD790: plant_door(t); return;
    case 0xD564:
    case 0xD535:
    case 0xD4D2: plant_lift(t, action); return;
    case 0xD87A:                        /* an open door shuts behind him */
        if (!touch_bart(t)) {
            sound = SOUND_DOOR;
            touch_changes(t);
        }
        return;
    }
    if (!touch_bart(t))
        return;
    switch (level) {
    case 2:
        if (action == 0xDDDE) {
            orig_put(t->entry + 8, 0);
            t->flags = 0;
            life();
        } else if (action == 0xDF2F) {
            t->flags = 0;
            coin_give();
        }
        break;
    case 3:
        if (action != 0xD931)
            break;
        t->flags = 0;
        if (gives == 2) {
            points(0x00, 0x01);
            letter_give();
        } else if (gives == 3)
            ++spray.cans;
        break;
    case 4:
        if (action != 0xD866)
            break;
        t->flags = 0;
        if (gives == 0) {
            life();
            points(0x00, 0x01);
        } else if (gives == 1) {
            coin_give();
        } else if (gives == 3) {
            points(0x00, 0x01);
            letter_give();
        } else if (gives == 4) {
            ++spray.cans;
        }
        break;
    default:
        if (action == 0xD896) {         /* the last one of all */
            if (game.placed == RODS - 1)
                rod_take(t);
        } else if (action == 0xD676) {
            if (gives == 4) {
                rod_take(t);
                break;
            }
            t->flags = 0;
            if (gives == 0)
                life();
            else {
                ++have[DONUTS];
                coin_give();
            }
        }
    }
}

/* What the thing gives that Bart takes: the box says it. */
enum { GIVES_LIFE, GIVES_COIN, GIVES_NOTHING, GIVES_POINTS, GIVES_SAFETY, GIVES_CAN };

/* Bart goes in with up, when he stands still. */
static void shop_enter(thing_t *t, uint8_t shop)
{
    if (!touch_bart(t) || bart.y != at.ground || keys & (KEY_LEFT | KEY_RIGHT) || !(keys & KEY_UP))
        return;
    bart.held = shop;
    spray.on = 0;
    touch_changes(t);
}

/* Something that an object of the menu does at one place only. */
static void used_here(thing_t *t, uint8_t which, uint8_t noise)
{
    if (!game.using_for || game.using != which || !have[which] || !touch_bart(t))
        return;
    if (noise)
        sound = noise;
    touch_changes(t);
}

/* The key: he walks to the other door. */
static void door(const thing_t *t, uint16_t to)
{
    if (!game.using_for || game.using != KEY || !have[KEY] || !touch_bart(t))
        return;
    game.walk = 3;
    game.walk_to = to;
}

void touch_own(thing_t *t, uint16_t action, const uint8_t *box)
{
    if (level != 1) {
        touch_other(t, action, box);
        return;
    }
    switch (action) {
    case 0xD8F5: shop_enter(t, 12); return;
    case 0xD8FF: shop_enter(t, 24); return;
    case 0xD909: shop_enter(t, 36); return;
    case 0xD933:                        /* the way out of a shop */
        if (!(keys & KEY_DOWN))
            return;
        bart.held = 0;
        bart.in_air = 0;
        menu_first();
        if (t->link)
            things[(uint8_t)(t->link - 1) / sizeof(thing_t)].flags = 0;
        touch_changes(t);
        return;
    case 0xD878: used_here(t, WRENCH, 0); return;
    case 0xD889: used_here(t, WHISTLE, SOUND_WHISTLE); return;
    case 0xD89F: door(t, DOOR_RIGHT); return;
    case 0xD8BF: door(t, DOOR_LEFT); return;
    case 0xD863: boss_hit(t); return;
    case 0xDBEB:
        if (touch_shot(t))
            game.mercy = 1;
        return;
    case 0xDC33: break;
    default: return;
    }
    switch (box[BOX_BECOMES]) {
    case GIVES_LIFE:
        life();
        points(0x00, 0x01);
        break;
    case GIVES_COIN:
        coin_give();
        break;
    case GIVES_POINTS:
        points(0x00, 0x01);
        letter_give();
        break;
    case GIVES_SAFETY:
        game.safe = 100;
        game.stop = 1;
        break;
    case GIVES_CAN:
        ++spray.cans;
        points(0x50, 0x00);
        break;
    }
}

/* The code of a script action that is not one of the shared ones. 0: go on with the
 * script. */
uint8_t own_code(thing_t *t, uint16_t a, uint16_t *s)
{
    const own_at_t *o = owns_now;
    int16_t d;

    while (o->at != a) {
        if (!o->at)
            return 0;
        ++o;
    }
    switch (o->is) {
    case OWN_SOUND:
        sound = orig_byte(*s);
        break;
    case OWN_LIMITS:                    /* how far Bart can go */
        bart.least = orig_word(*s);
        bart.most = orig_word(*s + 2);
        break;
    case OWN_QUAKE:
        quake = QUAKE_TIME;
        break;
    case OWN_MAYBE_4:                   /* one of four times, not the next action */
        if (rules_random() & 3)
            *s += orig_word(a + SKIP_AT);
        break;
    case OWN_MAYBE_2:
        if (rules_random() & 1)
            *s += orig_word(a + SKIP_AT);
        break;
    case OWN_TOWARDS:                   /* faster from far away: the speed goes in the script */
        d = bart.x - t->x;
        if (d >= 0)
            t->flags &= ~LIVE;
        a = orig_word(at.towards + ((uint8_t)d >> 4 & 14));
        orig_put(*s + 2, (uint8_t)a);
        orig_put(*s + 3, a >> 8);
        break;
    case OWN_SPECS_4:                   /* some of them are aliens */
        if (!(rules_random() & 3))
            t->flags |= SPECS;
        break;
    case OWN_SPECS_2:
        if (rules_random() & 1)
            t->flags |= SPECS;
        break;
    case OWN_STAYS:
        t->flags |= STAYS;
        break;
    case OWN_LEAVES:                    /* its place in the list can come again */
        orig_put(t->entry + 8, orig_byte(t->entry + 8) & 0xDF);
        break;
    case OWN_END:
        game.won = 1;
        break;
    case OWN_GUARD:
        guard = t;
        break;
    default:
        if (level == 3) {
            *s += o->bytes + fair_own(t, a);
            return own_other(t, a, s);
        }
        if (level == 5)
            *s += plant_own(t, a);
        if (level != 1) {
            if (level != 5)
                own_other(t, a, s);
            break;
        }
        if (a == 0xD2ED)
            t->vx = orig_word(0xD2FA + (rules_random() & 14));
        else if (a == 0xC6A7)
            game.boss = BOSS_HITS;
    }
    *s += o->bytes;
    return 0;
}

void text_show(uint16_t text, uint16_t place, uint16_t how)
{
    if (!text)
        return;
    hint.text = text;
    hint.place = place;
    hint.time = how >> 8;
    hint.on = HINT_NEW;
}

uint8_t text_shows(void)
{
    return hint.on;
}
/* size: rows, then columns. how: what to add, then what to keep. off: from the cell of
 * the thing, 32 cells to a row. */
void paint_at(const thing_t *t, uint16_t size, uint16_t how, uint16_t off)
{
    uint16_t x = t->x - camera, at;
    paint_t *p = paints + paint_count;

    if (x > 255 || paint_count == PAINTS)
        return;
    at = ((uint16_t)((uint8_t)(t->y - PICTURE_TOP) & 0xF8) << 2) + (x >> 3) + off;
    p->column = at & 31;
    p->row = at >> 5;
    p->rows = size;
    p->columns = size >> 8;
    p->add = how;
    p->keep = how >> 8;
    ++paint_count;
}

void *rules_start(void)
{
    uint8_t i;

    menu_first();
    fair_start();
    own_start();
    plant_start();
    bart.y_part = bart.hold = bart.in_air = bart.held = bart.run = bart.used = 0;
    bart.v = 0;
    bart.least = 0;
    bart.right = 1;
    guard = 0;
    exit_rests = 0;
    exit_hits = EXIT_HITS;
    game.floor = 1;
    game.lift = FLOORS;
    game.boss = game.carried = game.placed = game.mercy = 0;
    quake = 0;
    game.won = game.specs = game.walk = game.stop = game.safe = 0;

    for (i = 0; i < PLACES; ++i)
        things[i].flags = 0;
    bart.x = BART_X;
    bart.y = at.ground;
    bart.gravity = BART_GRAVITY;
    bart.most = at.most;
    if (level == 1) {
        game.lives = START_LIVES;
        game.over = 0;
        for (i = 0; i != 3; ++i)
            game.score[i] = 0;
    }
    game.goals = at.goals;
    /* the rest goes along to the next level */
    if (level == 1 || level == 3)
        spray.cans = spray.left = 0;
    if (level == 1)
        game.coins = START_COINS;
    else if (level == 5)
        game.coins = 0;
    time_first();
    camera = 0;
    screen = 0xFF;                      /* the first turn makes it 0 */
    turn = 1;
    come_from = come_to = list_from = list_to = at.list;
    floor_from = floor_to = at.floors;
    new_touch = 0x80;
    FAR(list_turn);
    text_show(at.hint, HINT_PLACE, HINT_HOW);
    return 0;
}

void *rules_pass(void)
{
    if (game.paused) {                  /* fire goes on */
        if (keys & KEY_FIRE)
            game.paused = 0;
        return 0;
    }
    if (game.stop) {
        --game.stop;
        return 0;
    }
    if (game.walk && !--game.walk)
        bart_walk();
    if (turn)
        FAR(list_turn);
    if (game.safe)
        --game.safe;
    if (quake)
        --quake;
    touch_pass(at.touch_actions, at.touch_boxes);
    if (plant_busy())
        keys = 0;
    FAR(bart_pass);
    if (level != 1)
        gun_pass();
    menu_pass();
    things_pass();
    ++pass_count;
    return 0;
}

/* At the end of a level the time that is left is points, a unit in each call. 0: none
 * is left. */
void *rules_count(void)
{
    if (!game.time)
        return 0;
    --game.time;
    points(0x10, 0x00);
    return (void *)1;
}

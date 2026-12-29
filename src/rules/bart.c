/* Bart: jump, floors, walk and fall. One call of each in a pass. */
#include "rules.h"
#include "touch.h"
#include "levels.h"
#include "bank.h"

#define JUMP_SPEED   (-0x3A0)
#define JUMP_HIGHER  (-0x400)   /* in level 3 */
#define SPRING_SPEED (-0x680)
#define JUMP_HOLD    10
#define SPRING_HOLD  9
#define SOUND_JUMP   2
#define SOUND_SPRAY  8
#define SPRAY_TICKS  20         /* 16 passes each, from one can */

/* The part of level 1 with the skateboard. */
#define SLIDE_FROM 0x0D78
#define SLIDE_TO   0x217F
#define SLIDE_MOST 3


void bart_jump(void)
{
    if (!(keys & KEY_UP) && !bart.in_air)
        bart.used = 0;
    if (bart.held)
        return;
    if (!(keys & KEY_UP)) {
        bart.hold = 0;
        return;
    }
    if (bart.hold && bart.hold < 0x80) {
        --bart.hold;
        return;
    }
    if (bart.in_air)
        return;
    if (bart.used) {
        bart.hold = 0;
        return;
    }
    bart.hold = JUMP_HOLD;
    bart.used = bart.in_air = 0xFC;
    bart.broke = 0;
    bart.v = level == 3 ? JUMP_HIGHER : JUMP_SPEED;
    sound = SOUND_JUMP;
}

/* Ground of levels 2 to 4 that hurts when he has stood on it for so many passes. */
#define BURNS_AFTER 4
static uint8_t burn_in = BURNS_AFTER;

/* The floors from first up to end are those near the picture. */
void bart_floors(const floor_t *first, const floor_t *end)
{
    uint16_t x = bart.x + 8;
    int8_t v = bart.v >> 8;
    uint8_t top;

    if (bart.hold)
        return;
    for (; first < end; ++first) {
        if (x < (uint16_t)(first->from[0] << 8 | first->from[1]) ||
            x >= (uint16_t)(first->to[0] << 8 | first->to[1]))
            continue;
        if (level != 1 && first->y == at.ground) {      /* ground that hurts */
            if (bart.y != at.ground || on_carrier || !(first->spring & 0x80))
                continue;
            if (!--burn_in) {
                burn_in = BURNS_AFTER;
                burnt = 1;
            }
            return;
        }
        top = first->y + 6;
        if (top < bart.y)
            continue;
        top -= v;
        if ((uint8_t)(top - v) >= bart.y)
            continue;
        bart.y = top;
        if (level == 1 && first->spring) {
            bart.hold = bart.in_air = SPRING_HOLD;
            bart.v = SPRING_SPEED;
            sound = SOUND_JUMP;
            return;
        }
        bart.y_part = 0;
        bart.hold = 0xFF;
        bart.in_air = 0;
        return;
    }
    if (bart.y == at.ground || bart.in_air)
        return;
    bart.v = (bart.v & 0xFF) | 0xFF00;  /* he steps off a floor */
    bart.in_air = 0xFF;
}

static void slide(void)
{
    int8_t whole = bart.slide >> 8;
    int8_t add = 0;
    uint32_t at;

    if (whole == SLIDE_MOST)
        add = -8;
    else if (whole == -SLIDE_MOST - 1)
        add = 8;
    else if (keys & KEY_LEFT)
        add = -8;
    else if (keys & KEY_RIGHT)
        add = 8;
    bart.slide += add;
    at = ((uint32_t)bart.x << 8 | bart.x_part) + bart.slide;
    bart.x = at >> 8;
    bart.x_part = at;
}

/* --- the walls of levels 4 and 5 ---
 *
 * A cell of the picture with the colours of a wall stops Bart, and he stands on it. */
#define WALL_4    0x38
#define WALL_5    0x78
#define EDGE_5    0x7F          /* it stops him with its upper cell only */
#define TOP_4     0x20
#define TOP_5     0x28
#define A_ROW     32

/* The cell at Bart's upper left corner, or 0 when there are none to look at. */
static const uint8_t *cell_of_bart(void)
{
    uint8_t top = level == 4 ? TOP_4 : TOP_5;

    if (level < 4 || coloured != screen || bart.y < top)
        return 0;
    return cell_colours + ((uint16_t)((bart.y - top) & 0xF8) << 2) + ((uint8_t)(bart.x - camera) >> 3);
}

static uint8_t wall_at(uint8_t column)
{
    const uint8_t *c = cell_of_bart();
    uint8_t wall = level == 4 ? WALL_4 : WALL_5;

    if (!c)
        return 0;
    c += column;
    return c[0] == wall || c[A_ROW] == wall || c[2 * A_ROW] == wall || (level == 5 && c[0] == EDGE_5);
}

/* 1: he stands on a wall. */
uint8_t bart_on_wall(void)
{
    const uint8_t *c = cell_of_bart();

    if (!c || bart.hold || c[3 * A_ROW + 1] != (level == 4 ? WALL_4 : WALL_5))
        return 0;
    bart.y &= 0xF8;
    if (level == 4)
        bart.y += 4;
    bart.v = 0;
    bart.hold = 0xFF;
    bart.in_air = 0;
    return 1;
}

static void walk(void)
{
    uint8_t step = 0;

    if (keys & KEY_RIGHT) {
        if (!bart.slides)
            step = bart.run ? 2 : 1;
        if (bart.x + step < bart.most && !wall_at(2)) {
            bart.x += step;
            bart.right = 1;
        }
    }
    if (keys & KEY_LEFT) {
        step = bart.slides ? 0 : bart.run ? 2 : 1;
        if ((int16_t)(bart.x - step - bart.least) >= 0 && !wall_at(0)) {
            bart.x -= step;
            bart.right = 0;
        }
    }
}

void *bart_look(void)
{
    uint8_t at = bart.x + 8 - camera;

    if (at >= 0xD9 && at < 0xDD) {
        turn = 1;
        camera += SCREEN_STEP;
    } else if (at >= 0x23 && at < 0x27 && screen) {
        turn = -1;
        camera -= SCREEN_STEP;
    }
    return 0;
}

static void fall(void)
{
    uint16_t y = bart.y << 8 | bart.y_part;
    uint16_t to;

    if (!bart.hold)
        bart.v += bart.gravity;
    to = y + bart.v;
    if (bart.y < 0x80 && (int8_t)(bart.v >> 8) < 0 && (uint8_t)(to >> 8) >= 0x80)
        to = 0;                         /* the top of the picture */
    if ((uint8_t)(to >> 8) >= at.ground) {
        to = (uint16_t)at.ground << 8 | (uint8_t)to;
        bart.hold = 0;
        if (!(keys & KEY_UP))
            bart.in_air = 0;
        bart.v = 0;
    }
    bart.y = to >> 8;
    bart.y_part = to;
}

void bart_move(void)
{
    if (bart.held)
        return;
    bart.slides = level == 1 && bart.x >= SLIDE_FROM && bart.x < SLIDE_TO;
    if (bart.slides)
        slide();
    if (!bart.run || !(keys & KEY_FIRE))
        bart.run = keys & KEY_UP ? 0xFF : 0;
    walk();
    bart_look();
    fall();
}

/* The spray can, while fire is held and down is not. */
void bart_spray(void)
{
    if (bart.held)
        return;
    spray.on = keys & KEY_FIRE && !(keys & KEY_DOWN) && spray.cans;
    if (!spray.on)
        return;
    spray.tick = (spray.tick - 1) & 15;
    if (!spray.tick) {
        if (spray.left)
            --spray.left;
        else {
            --spray.cans;
            spray.left = SPRAY_TICKS;
        }
    }
    sound = SOUND_SPRAY;
    spray.y = bart.y + 0x0F;
    spray.x = bart.right ? bart.x + 0x12 : bart.x - 0x18;
}

/* The floors that are near, copied: the list is in a window. */
#define FLOORS_NEAR 16
BANK_ARRAY(floor_t, near, FLOORS_NEAR);

/* Level 2: on these stairs Bart's y follows his x. */
#define STAIRS_LONG 0xA0
/* where the original has the x of each */
static const uint16_t stairs_room[] = { 0xB379, 0xB38E, 0xB3A1 };
BANK_TABLE(uint16_t, stairs);

static void bart_climb(void)
{
    uint8_t i;
    uint16_t in;

    for (i = 0; i != 3; ++i) {
        in = bart.x - orig_word(stairs[i]);
        if (in < STAIRS_LONG) {
            bart.y = at.ground - in;
            bart.gravity = 0;
        }
    }
}

void *bart_pass(void)
{
    uint8_t *to = (uint8_t *)near;
    uint16_t a;

    bart_jump();
    for (a = at.floors ? floor_from : floor_to; a < floor_to && to < (uint8_t *)(near + FLOORS_NEAR); ++a)
        *to++ = orig_byte(a);
    if (!bart_on_wall() && !(level == 2 && on_carrier))
        bart_floors(near, (floor_t *)to);
    if (level == 2)
        bart_climb();
    bart_move();
    if (level == 1)
        bart_spray();
    return 0;
}

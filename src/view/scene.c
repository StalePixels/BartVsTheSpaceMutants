/* What shows between the levels: the credits on the TV, the plan of the aliens in their
 * machine room, and their laughter at the end. Pictures and texts are the original's
 * (docs/map.md). Fire goes on. */
#include <stdint.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "game/game.h"
#include "rules/levels.h"
#include "view/view.h"

/* In bank 1: the columns of a picture, and its cells. */
#define TV_MAP      0xD17C
#define TV_CELLS    0xD384
#define ROOM_MAP    0xD6DB
#define ROOM_CELLS  0xDBDB

#define TV_X        7           /* where the text starts, in cells */
#define TV_Y        40
#define TV_BLUE     9
#define ROOM_X      12
#define ROOM_Y      0

#define LETTER_TIME 2           /* frames */
#define READ_TIME   120

#define TEXTS 7
typedef struct { uint16_t text[TEXTS]; } talk_t;
static const talk_t credits = { { 0x9E52, 0x9EA1, 0x9EFD, 0x9F5B, 0x9FA2, 0x9FD8, 0 } };
static const talk_t plans[5] = {
    { { 0xA01D, 0xA066, 0xA0A8, 0, 0, 0, 0 } }, { { 0x9DDC, 0, 0, 0, 0, 0, 0 } }, { { 0x8693, 0, 0, 0, 0, 0, 0 } },
    { { 0, 0, 0, 0, 0, 0, 0 } }, { { 0x8789, 0, 0, 0, 0, 0, 0 } }
};
static const talk_t laughs[5] = {
    { { 0xA0EE, 0xA11E, 0, 0, 0, 0, 0 } }, { { 0x9E31, 0, 0, 0, 0, 0, 0 } }, { { 0x86F0, 0, 0, 0, 0, 0, 0 } },
    { { 0x8E9B, 0, 0, 0, 0, 0, 0 } }, { { 0x87EC, 0, 0, 0, 0, 0, 0 } }
};

#define END_MAP    0xBB6C       /* where the map of the last picture is */
#define END_CELLS  0x655B

static uint8_t fire_was;

/* Waits. 1: fire was pressed. */
static uint8_t pressed(uint8_t n)
{
    uint8_t last = frames, fire;

    for (; n; --n) {
        while (frames == last)
            ;
        last = frames;
        keys_read();
        fire = keys & KEY_FIRE;
        if (fire && !fire_was)
            return 1;
        fire_was = fire;
    }
    return 0;
}

static uint8_t talk(const talk_t *t, uint8_t tv)
{
    const uint16_t *text = t->text;
    uint16_t a;
    uint8_t x, y, c, left = tv ? TV_X : ROOM_X;

    fire_was = KEY_FIRE;
    scene_ink(tv ? 0 : LETTER_WHITE, tv ? TV_BLUE : 0);
    for (; *text; ++text) {
        scene_picture(tv ? TV_MAP : ROOM_MAP, tv ? TV_CELLS : ROOM_CELLS);
        x = left;
        y = tv ? TV_Y : ROOM_Y;
        for (a = *text; (c = orig_byte(a)) != 0; ++a) {
            if (c & 0x80) {
                x = left;
                y += 8;
                continue;
            }
            if (c != '=') {
                letter(x, y, c - '0');
                if (pressed(LETTER_TIME))
                    return 1;
            }
            ++x;
        }
        if (pressed(READ_TIME))
            return 1;
    }
    return 0;
}

/* A SCENE_ number. Returns not 0 when fire ended it. */
void *scene_run(void *scene)
{
    uint8_t s = (uint8_t)(uint16_t)scene, r;

    scene_open();
    if (s == SCENE_END) {               /* it stays until fire */
        scene_last(orig_word(END_MAP), END_CELLS);
        while (!pressed(READ_TIME))
            ;
        return 0;
    }
    if (s == SCENE_CREDITS)
        r = talk(&credits, 1);
    else
        r = talk((s == SCENE_PLAN ? plans : laughs) + (level - 1), 0);
    scene_ink(LETTER_WHITE, 0);
    return (void *)(uint16_t)r;
}

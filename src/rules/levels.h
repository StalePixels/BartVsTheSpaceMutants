/* Written by tools/map/levels.py. Addresses in the memory of each level. */
#ifndef LEVELS_H
#define LEVELS_H

#include <stdint.h>

typedef struct {
    uint16_t kinds, touch_actions, touch_boxes;
    uint16_t list, floors, checkpoints;     /* the first entry. floors can be 0 */
    uint16_t frames, bart, font, cells, names, hint, done;
    uint16_t most, open;                    /* how far Bart can go: at first, and with all goals done */
    uint8_t goals;                          /* BCD */
    uint8_t screens;                        /* in bank 4. The others are in bank 6 */
    uint8_t ground;                         /* Bart's y on it */
    uint8_t new_flags;                      /* of a thing that another one makes */
    uint8_t list_y;                         /* the list has y less this */
    uint8_t turn_hits;                      /* a turn of the picture gives all things two hits */
    uint8_t new_touch;                      /* touch of a new thing. 1: as the last one, 2: it keeps what was there */
    uint16_t towards;                       /* speeds of what comes at Bart, by how far it is */
    uint16_t letters;                       /* the name of who helps him. 0: nobody */
} level_at_t;

extern level_at_t at;                   /* of the level that plays */

/* Own code that several levels have. */
enum { OWN_ONLY, OWN_SOUND, OWN_LIMITS, OWN_QUAKE, OWN_MAYBE_4, OWN_MAYBE_2, OWN_TOWARDS, OWN_SPECS_4, OWN_SPECS_2, OWN_STAYS, OWN_LEAVES, OWN_END, OWN_GUARD };

/* The actions of touch that all levels share. */
typedef struct { uint16_t at; uint8_t is; } touch_at_t;
/* The code that only one level has, and the bytes of its arguments. */
typedef struct { uint16_t at; uint8_t bytes, is; } own_at_t;

#ifdef LEVELS_TABLE
#include "bank.h"

static const level_at_t levels_room[5] = {
    { 0xCCB9, 0xD62C, 0xD65E, 0xCDAF, 0xBA61, 0xDA2E, 0xB000, 0xB7CE, 0xBB69, 0x5B42, 0xA7A0, 0xABE0, 0xABBC, 0x2F47, 0x3000, 0x20, 38, 0xA0, 0x80, 0x20, 1, 0x01, 0xD340, 0xA80C },
    { 0xCF7E, 0xD97C, 0xD9A0, 0xD058, 0xB757, 0xDD68, 0xAC00, 0xB562, 0xBC40, 0x5B42, 0xA37C, 0xA839, 0xA877, 0x3940, 0x3940, 0x20, 46, 0x9C, 0x80, 0x20, 0, 0x00, 0x0000, 0xA4DB },
    { 0xC431, 0xD51D, 0xD543, 0xCFD3, 0x9FDB, 0xDA01, 0x9420, 0x9DE6, 0x7AB2, 0x5B5D, 0x8A21, 0x7B89, 0x7BC5, 0x17C0, 0x3000, 0x20, 64, 0xA4, 0x88, 0x28, 0, 0x40, 0xCF3C, 0x8A79 },
    { 0xC3F5, 0xD515, 0xD52D, 0xCDE1, 0x9FE0, 0xD9AA, 0x9320, 0x9D11, 0xB9D8, 0x5B42, 0x9ABF, 0x9129, 0x9163, 0x2C1C, 0x2CC0, 0x04, 34, 0xA4, 0x80, 0x28, 0, 0x01, 0xC4EF, 0x8D19 },
    { 0xC410, 0xD359, 0xD375, 0xCA8E, 0x0000, 0xD609, 0x9520, 0x9C80, 0xB87F, 0x5B42, 0x8F0E, 0x91AD, 0x0000, 0x7FFF, 0x7FFF, 0x16, 38, 0xA4, 0x80, 0x20, 1, 0x02, 0x0000, 0x0000 },
};
BANK_TABLE(level_at_t, levels);
static const touch_at_t touch_1[] = {
    { 0xD862, TOUCH_NOTHING },
    { 0xD9A4, TOUCH_HURTS_MOVING },
    { 0xD9B0, TOUCH_HURTS },
    { 0xDB05, TOUCH_SHOT },
    { 0xDB93, TOUCH_SPRAY },
    { 0xDBB1, TOUCH_JUMP_ON },
    { 0xDBF7, TOUCH_SHOT },
    { 0xDC01, TOUCH_CHANGES },
    { 0xDC07, TOUCH_WALL },
    { 0xDC33, TOUCH_TAKE },
    { 0xDD2D, TOUCH_POPS_OUT },
    { 0xDD57, TOUCH_SHOWS },
    { 0xDD60, TOUCH_POINTS },
    { 0, 0 }
};
static const touch_at_t touch_2[] = {
    { 0xDBDA, TOUCH_NOTHING },
    { 0xDCED, TOUCH_HURTS },
    { 0xDDFE, TOUCH_JUMP_HITS },
    { 0xDE49, TOUCH_JUMP_ON },
    { 0xDED3, TOUCH_GOAL_TAKE },
    { 0xDF1F, TOUCH_SHOWS_UP },
    { 0xDF90, TOUCH_POINTS },
    { 0, 0 }
};
static const touch_at_t touch_3[] = {
    { 0xD6BC, TOUCH_SHOT },
    { 0xD863, TOUCH_NOTHING },
    { 0xD889, TOUCH_JUMP_ON },
    { 0xD8C4, TOUCH_GOAL_SHOT },
    { 0xD931, TOUCH_TAKE },
    { 0xD986, TOUCH_HURTS },
    { 0, 0 }
};
static const touch_at_t touch_4[] = {
    { 0xD6B3, TOUCH_JUMP_HITS },
    { 0xD703, TOUCH_NOTHING },
    { 0xD73C, TOUCH_STOMPS },
    { 0xD761, TOUCH_SHOT_GOES },
    { 0xD769, TOUCH_JUMP_ON },
    { 0xD7A3, TOUCH_PUSHES },
    { 0xD7C9, TOUCH_PUSHES },
    { 0xD7EF, TOUCH_GOAL_SHOT },
    { 0xD866, TOUCH_TAKE },
    { 0xD92F, TOUCH_HURTS },
    { 0, 0 }
};
static const touch_at_t touch_5[] = {
    { 0xD453, TOUCH_NOTHING },
    { 0xD715, TOUCH_HURTS },
    { 0xD8A2, TOUCH_CHANGES },
    { 0, 0 }
};

static const own_at_t own_1[] = {
    { 0xC5F1, 1, OWN_SOUND },
    { 0xC6A7, 0, OWN_ONLY },
    { 0xC72C, 0, OWN_END },
    { 0xCD9E, 0, OWN_GUARD },
    { 0xD2ED, 0, OWN_ONLY },
    { 0xD30A, 0, OWN_TOWARDS },
    { 0xD350, 0, OWN_QUAKE },
    { 0xD358, 4, OWN_LIMITS },
    { 0xD363, 0, OWN_MAYBE_4 },
    { 0xD972, 0, OWN_ONLY },
    { 0, 0, 0 }
};
static const own_at_t own_2[] = {
    { 0xC686, 0, OWN_ONLY },
    { 0xCD89, 0, OWN_GUARD },
    { 0xCDC2, 0, OWN_ONLY },
    { 0xCDD7, 0, OWN_ONLY },
    { 0xD580, 0, OWN_STAYS },
    { 0xD587, 0, OWN_QUAKE },
    { 0xD58F, 0, OWN_ONLY },
    { 0xD59B, 0, OWN_ONLY },
    { 0xD5B7, 0, OWN_SPECS_2 },
    { 0xD5C5, 0, OWN_LEAVES },
    { 0xD5D4, 0, OWN_ONLY },
    { 0xD5DB, 0, OWN_ONLY },
    { 0xE13A, 4, OWN_LIMITS },
    { 0, 0, 0 }
};
static const own_at_t own_3[] = {
    { 0xC4B6, 0, OWN_ONLY },
    { 0xC55C, 0, OWN_ONLY },
    { 0xC5EF, 0, OWN_ONLY },
    { 0xC6CB, 0, OWN_ONLY },
    { 0xC6F9, 0, OWN_ONLY },
    { 0xC7D1, 0, OWN_ONLY },
    { 0xC8CA, 0, OWN_ONLY },
    { 0xC95A, 0, OWN_ONLY },
    { 0xC98F, 0, OWN_ONLY },
    { 0xC9F4, 0, OWN_ONLY },
    { 0xCB4C, 0, OWN_END },
    { 0xCB5B, 0, OWN_ONLY },
    { 0xCC0B, 0, OWN_ONLY },
    { 0xCC0E, 0, OWN_ONLY },
    { 0xCCC8, 0, OWN_SPECS_4 },
    { 0xCF05, 0, OWN_TOWARDS },
    { 0xCF4C, 0, OWN_ONLY },
    { 0xCF9D, 0, OWN_MAYBE_2 },
    { 0xCFB3, 0, OWN_MAYBE_4 },
    { 0xD6E9, 0, OWN_ONLY },
    { 0xDB4B, 4, OWN_LIMITS },
    { 0, 0, 0 }
};
static const own_at_t own_4[] = {
    { 0xC4B8, 0, OWN_TOWARDS },
    { 0xC518, 0, OWN_ONLY },
    { 0xC5CF, 0, OWN_ONLY },
    { 0xC5D7, 0, OWN_ONLY },
    { 0xC603, 0, OWN_END },
    { 0xC7DC, 0, OWN_ONLY },
    { 0xCCFF, 0, OWN_ONLY },
    { 0xCD2E, 0, OWN_ONLY },
    { 0xCD64, 0, OWN_ONLY },
    { 0xCDAE, 0, OWN_ONLY },
    { 0xDAF7, 0, OWN_ONLY },
    { 0xDB02, 0, OWN_ONLY },
    { 0, 0, 0 }
};
static const own_at_t own_5[] = {
    { 0xC470, 0, OWN_ONLY },
    { 0xC57D, 0, OWN_ONLY },
    { 0xC58E, 0, OWN_ONLY },
    { 0xC594, 0, OWN_ONLY },
    { 0xC5B9, 0, OWN_ONLY },
    { 0xC9FE, 0, OWN_ONLY },
    { 0xCA4B, 0, OWN_ONLY },
    { 0xCA7C, 0, OWN_ONLY },
    { 0, 0, 0 }
};
#endif

#endif

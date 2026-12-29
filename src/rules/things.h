/* The things of a level: people, animals, objects and shots. */
#ifndef THINGS_H
#define THINGS_H

#include <stdint.h>

#define THINGS 9
#define PLACES 10               /* the last one is for the shot of level 3 */
#define SHOT   (level == 3 ? THINGS : THINGS - 1)       /* Bart's shot */
#define LIVE   0x80
#define STAYS  0x40             /* it does not go with its place in the list */
#define SPECS  0x10
#define HIDDEN 0x08
#define LEFT   0x04

/* at.new_touch */
#define TOUCH_AS_LAST 1
#define TOUCH_STAYS   2

/* As in the original, so that a test can compare the bytes. */
#ifdef HOST
#pragma pack(push, 1)
#endif
typedef struct {
    uint8_t flags;
    uint8_t shift;              /* how the frames follow x */
    uint8_t kind;
    uint16_t entry;             /* its place in the list, or 0 */
    uint8_t wait;               /* passes to the next action */
    uint8_t link;
    uint16_t script;
    int8_t ax;
    int16_t vx;
    uint8_t x_part;
    uint16_t x;
    int8_t ay;
    int16_t vy;
    uint8_t y_part;
    uint16_t y;
    uint8_t count, reload;      /* passes for a frame */
    uint8_t frame, frames;
    uint16_t table;
    uint8_t touch;              /* bit 7: Bart can touch it. Bits 0 and 1: hits */
} thing_t;
#ifdef HOST
#pragma pack(pop)
#endif

extern thing_t things[PLACES];
extern uint16_t list_from, list_to;     /* the part of the list near the picture */
extern uint16_t x_from, x_to;           /* what stays by its own place is between these */
extern uint16_t come_from, come_to;     /* the part that comes when the picture turns */
extern uint16_t floor_from, floor_to;   /* the floors near the picture */
extern uint8_t new_touch;       /* what the last new thing got in touch */

void things_pass(void);
void *list_turn(void);          /* after bart_move of the pass before */

/* What the script runner needs from outside the rules. */
extern uint8_t orig_byte(uint16_t a);
extern uint16_t orig_word(uint16_t a);
extern void orig_put(uint16_t a, uint8_t b);
extern uint8_t action_of(uint16_t a);           /* ACT_ number of an address. Sets action_places */
extern uint8_t action_places;
extern uint16_t script_of(uint8_t kind);
extern uint8_t rules_random(void);
extern void text_show(uint16_t text, uint16_t then, uint16_t how);
extern uint8_t text_shows(void);
extern void paint_at(const thing_t *t, uint16_t from, uint16_t size, uint16_t what);
extern uint8_t own_code(thing_t *t, uint16_t a, uint16_t *script);

#endif

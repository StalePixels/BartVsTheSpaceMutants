/* What happens when Bart, his spray or his shot touches a thing. */
#ifndef TOUCH_H
#define TOUCH_H

#include "things.h"

/* The boxes of the kinds, 3 bytes for each kind number, 6 for each kind:
 * the action, x from, x size, y from, y size, and what the thing becomes. In
 * the last one bit 0 says that it is a goal of the level. */
enum { BOX_ACTION, BOX_X, BOX_WIDE, BOX_Y, BOX_HIGH, BOX_BECOMES, BOX_SIZE };

/* The spray, and the count of goals that are left (two digits, BCD). */
typedef struct {
    uint8_t on;
    uint8_t cans, left, tick;
    uint16_t x;
    uint8_t y;
} spray_t;

typedef struct {
    uint8_t lives, coins, goals;        /* coins and goals are BCD */
    uint8_t score[3];                   /* BCD, the high digits first */
    uint8_t safe;                       /* passes for which nothing hurts Bart */
    uint8_t stop;                       /* passes for which the game stands still */
    uint8_t won, over;
    uint8_t boss;                       /* hits that the last one still takes */
    uint8_t floor;                      /* of level 5, from 1. 0 is the basement */
    uint8_t lift;                       /* the floor of the lift that he calls */
    uint8_t carried, placed;            /* rods, in level 5 */
    uint8_t mercy;                      /* a hit does not cost a life any more */
    uint8_t specs;                      /* passes that he looks through the X-ray specs */
    uint8_t paused;
    uint16_t time;
    uint8_t using, using_for;           /* the object in use, and for how many passes */
    uint8_t walk;                       /* passes until he walks to walk_to by himself, or 0 */
    uint16_t walk_to;
    uint8_t letters;                    /* of the name of who helps him */
    uint8_t helper;                     /* levels 2 and 3: she is in the window */
} game_t;

/* The checkpoints of the level, the first is the lowest. */
extern uint16_t checkpoint_before(uint16_t x);

/* A text of the original in the panel. The rules ask for it, the view shows it. */
typedef struct {
    uint8_t on;                 /* HINT_NEW, HINT_ADDS: just asked for. HINT_SHOWS */
    uint8_t time;               /* passes that it stays when it is complete */
    uint16_t text;
    uint16_t place;             /* as an address of the Spectrum's screen */
} hint_t;
enum { HINT_NONE, HINT_NEW, HINT_SHOWS, HINT_ADDS };    /* HINT_ADDS leaves the text before */
extern hint_t hint;

/* The objects of the menus. */
#define USED_FOR    2
enum { SPECS_ON, COIN, CAN, ROCKET_GUN, BOMB, WHISTLE, MAGNET, WRENCH, KEY, PAUSE, EXIT, CATAPULT, DART_GUN, DONUTS,
       OBJECTS };

void time_first(void);          /* at the start of a level */
void time_again(void);          /* when it ran out */

extern uint8_t object;                  /* the one that the menu shows */
extern uint8_t object_place;            /* and its number in the menu of the level */
extern uint8_t have[OBJECTS];
void menu_pass(void);
void menu_first(void);
void gun_pass(void);

/* Colours that change on the picture, in cells: colours & keep | add. */
#define PAINTS 8
typedef struct {
    uint8_t column, row, columns, rows, keep, add;
} paint_t;
extern paint_t paints[PAINTS];
extern uint8_t paint_count;

extern spray_t spray;
extern game_t game;
extern uint8_t pass_count;

#define BART_GRAVITY 0x60

void touch_pass(uint16_t actions, uint16_t boxes);
void touch_become(thing_t *t, uint8_t kind);
void bart_hurt(void);
void bart_stands(const thing_t *t);     /* on a thing that carries him */
uint8_t touch_hit(thing_t *t);          /* one of its hits less. 1: that was the last */
void bart_walk(void);          /* to game.walk_to, all in one pass */
void touch_changes(thing_t *t); /* the thing becomes what its box says */
uint8_t touch_bart(const thing_t *t);
void bart_spray(void);         /* after bart_move */

/* The actions that only one level has. */
extern void touch_own(thing_t *t, uint16_t action, const uint8_t *box);

/* The address of an action in the original, as a TOUCH_ number. */
enum {
    TOUCH_NOTHING, TOUCH_HURTS, TOUCH_HURTS_MOVING, TOUCH_SPRAY, TOUCH_JUMP_ON, TOUCH_CHANGES, TOUCH_SHOWS, TOUCH_POPS_OUT,
    TOUCH_WALL, TOUCH_TAKE, TOUCH_SHOT, TOUCH_GOAL_TAKE, TOUCH_POINTS, TOUCH_GOAL_SHOT, TOUCH_STOMPS, TOUCH_SHOT_GOES,
    TOUCH_PUSHES, TOUCH_JUMP_HITS, TOUCH_SHOWS_UP, TOUCH_OWN
};
extern uint8_t touch_of(uint16_t action);

/* The original looks at no more things in the pass when one has changed. An action that
 * goes on clears this. */
extern uint8_t touch_ends;
extern uint8_t burnt;           /* the ground hurt him, also when nothing else can */
extern uint8_t on_carrier;      /* a thing carries him in this pass */

/* own.c */
void own_start(void);
void own_pass(void);            /* before touch */
void letter_give(void);
uint8_t own_other(thing_t *t, uint16_t a, uint16_t *s);

void goal_done(void);           /* one less. The last one opens the way to the end */
uint8_t touch_shot(const thing_t *t);   /* Bart's shot meets it. The shot is gone then */
/* The doors with a code, level 5. */
void plant_start(void);
uint8_t plant_busy(void);
void plant_door(thing_t *t);
uint8_t plant_own(thing_t *mark, uint16_t a);
void plant_lift(thing_t *t, uint16_t action);

/* The fair, level 3. */
void fair_start(void);
uint8_t fair_own(thing_t *t, uint16_t a);
uint8_t fair_busy(void);
uint8_t fair_touch(thing_t *t, uint16_t action);
void coin_give(void);
uint8_t coin_take(void);        /* 0: he has none */

void points(uint8_t low, uint8_t high); /* to the last four digits of the score, BCD */

#endif

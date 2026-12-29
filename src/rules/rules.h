/* The rules of the game. They change the state and never draw.
 * With HOST they compile on a PC, for test/rules. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define KEY_RIGHT 0x01
#define KEY_LEFT  0x02
#define KEY_DOWN  0x04
#define KEY_UP    0x08
#define KEY_FIRE  0x10

#define SCREEN_STEP 0xA8        /* the picture turns by this many pixels */

/* A floor of the original's list. The words have their high byte first. */
typedef struct {
    uint8_t from[2], to[2];
    uint8_t spring;             /* level 1, not 0: it throws Bart up. Others, bit 7: it hurts */
    uint8_t y;
} floor_t;

typedef struct {
    uint16_t x;
    uint8_t y, y_part;
    int16_t v;                  /* y speed, 8.8 */
    uint8_t gravity;            /* added to v in each pass */
    uint8_t hold;               /* passes with no gravity. 0xFF: on a floor */
    uint8_t in_air;
    uint8_t used;               /* this press of up has made its jump */
    uint8_t run;
    uint8_t right;              /* he looks to the right */
    uint8_t held;               /* something else moves him */
    uint8_t slides;             /* he is on the skateboard part */
    int16_t slide;              /* x speed there, 8.8 */
    uint8_t x_part;
    uint8_t broke;              /* this jump has broken something of level 2 */
    uint16_t least, most;       /* he does not go past these */
} bart_t;

extern bart_t bart;
extern uint8_t level;           /* 1 to 5 */
extern uint16_t camera;
extern uint8_t keys;
extern int8_t turn;             /* the picture turns: 1 right, -1 left */
extern uint8_t screen;          /* the number of the screen */
/* The colours of the 32 x 20 cells of the picture, as the Spectrum has them, and the
 * number of the screen that they are of. The view writes them. */
extern uint8_t cell_colours[640];
extern uint8_t coloured;

extern uint8_t quake;           /* passes for which the ground shakes */
extern uint8_t sound;           /* a sound to start, or 0 */

void *bart_pass(void);          /* all of these in their order */
void bart_jump(void);
void bart_floors(const floor_t *first, const floor_t *end);
void bart_move(void);
uint8_t bart_on_wall(void);     /* level 4, before bart_floors */
void *bart_look(void);          /* turns the picture when he is near its edge */

#endif

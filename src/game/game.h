/* The pages of the game, and what its banks share. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#include "rules/rules.h"
#include "rules/touch.h"

/* --- pages ----------------------------------------------------------------
 *
 * 18 to 23    Layer 2, one picture
 * 24, 25      code: bank rules (12)
 * 26, 27      code: bank view (13)
 * 32 to 37    Layer 2, the other picture
 * 44, 45      code: bank load (22)
 * 48 to 51    the original's memory from 0x4000 to 0xBFFF
 * 52 to 61    its banks 1, 3, 4, 6 and 7
 * 62 to 83    data: the colours of the figures of each level (view/figures.h)
 *
 * While a level runs, MMU0 and MMU1 have the original's bank 3 (things) and
 * MMU3 is a window. So there is no ROM, and no file call is possible. */
#define BANK_RULES 12
#define BANK_VIEW  13
#define BANK_LOAD  22
#define L2_A       9
#define L2_B       16
#define PAGE_LOW   48
#define PAGE_1     52
#define PAGE_3     54
#define PAGE_4     56
#define PAGE_6     58
#define PAGE_7     60

#define WINDOW     0x6000       /* MMU3 */
#define THINGS_AT  0xC000       /* bank 3 of the original is at 0 */

/* A page of the original's memory below 0xC000. */
#define LOW_PAGE(a) (PAGE_LOW - 2 + (uint8_t)((a) >> 13))

extern uint8_t level;
extern volatile uint8_t frames;
extern uint8_t sixty;
extern uint8_t window_page;             /* in MMU3 */

void window(uint8_t page);
void rom_out(void);
void rom_in(void);

/* Bank rules. */
void *rules_tables(void);       /* what differs by level: first */
void *rules_start(void);
void *rules_pass(void);
void *rules_count(void);

void keys_read(void);

/* Bank view. */
enum { SCENE_CREDITS, SCENE_PLAN, SCENE_LAUGH, SCENE_END };
void *scene_run(void *scene);
void *view_start(void);
void *view_pass(void);

/* Bank load: the files of a level, from the player's disks. */
void *level_load(void);
extern uint8_t load_result;

#endif

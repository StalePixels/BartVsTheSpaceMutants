/* The music and the effects. All of it is in main memory. */
#ifndef SOUND_H
#define SOUND_H

#include <stdint.h>

extern volatile uint8_t music_on;

void music_start(uint8_t tune);         /* with interrupts off */
void music_stop(void);                  /* with interrupts off */

/* In the interrupt, 50 times a second: a tick of the music, and of the effect. A new
 * effect is what the rules put in `sound`. */
void sound_tick(void);

#endif

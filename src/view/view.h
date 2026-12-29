#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

/* The 8 lines of a cell to 8 x 8 pixels, 256 bytes from line to line. inks: the ink, and
 * the paper in the high byte. */
void cell_draw(const uint8_t *cell, uint8_t *to, uint16_t inks) __preserves_regs(iyl,iyh) __z88dk_callee;

/* A pattern of 16 x 16 pixels in 4 bits from the original's picture. `step` is the
 * bytes of a row, `cut` says that only one of the two bytes of width is there. */
void tile_make(uint8_t *tile, const uint8_t *from, uint8_t step, uint8_t cut, uint8_t rows, const uint8_t *pairs);

/* For the scenes. A letter goes on both pictures: x in cells, y in lines, c is its code
 * less '0'. The ink and the paper stay until they change. */
#define LETTER_WHITE 36
void letter(uint8_t x, uint8_t y, uint8_t c);
void scene_ink(uint8_t ink, uint8_t paper);
void scene_open(void);          /* no sprites, the colours of the scenes */
void scene_picture(uint16_t map, uint16_t cells);       /* of bank 1. Shows it */
void scene_last(uint16_t map, uint16_t cells);          /* both are below 0x8000 */

#endif

/* Written by tools/art/figures.py. */
#ifndef FIGURES_H
#define FIGURES_H

/* The first page of the figures of each level. There: the address of each picture of
 * the original and the place of its colours / 4, then the colours. */
static const uint8_t figure_pages_room[5] = { 62, 66, 72, 76, 80 };
BANK_TABLE(uint8_t, figure_pages);

/* The colours of the sprites. */
static const uint8_t figure_colours_room[16] = { 0xE3, 0x00, 0xFF, 0xFC, 0xF4, 0xEC, 0xC4, 0x37, 0x0A, 0xFA, 0xD1, 0x84, 0x58, 0x2C, 0xB6, 0x8B };
BANK_TABLE(uint8_t, figure_colours);

#endif

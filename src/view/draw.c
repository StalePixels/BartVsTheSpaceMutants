/* The inner loops of the picture. */
#include <stdint.h>

#include "view/view.h"

/* In C:
 * void cell_draw(const uint8_t *cell, uint8_t *to, uint16_t inks)
 * {
 *     uint8_t paper = inks >> 8, ink = inks, line, k, b;
 *
 *     for (line = 8; line; --line, to += 256 - 8)
 *         for (b = *cell++, k = 8; k; --k, b <<= 1)
 *             *to++ = b & 0x80 ? ink : paper;
 * }
 * `to` is at a multiple of 8. Keeps IX and IY. */
#define PIXEL(n) \
    __asm__("sla l"); __asm__("ld a,c"); __asm__("jr nc,cell_paper" #n); __asm__("ld a,b"); \
    __asm__("cell_paper" #n ":"); __asm__("ld (de),a"); __asm__("inc e")

void cell_draw(const uint8_t *cell, uint8_t *to, uint16_t inks) __preserves_regs(iyl,iyh) __z88dk_callee __naked
{
    (void)cell; (void)to; (void)inks;
    __asm
    pop hl              ; the return address
    pop bc              ; the cell
    pop de              ; the picture
    ex (sp),hl          ; L is the ink, H the paper. The stack has the return address
    push hl
    ld h,b
    ld l,c              ; the cell
    pop bc
    ld a,b              ; and B the ink, C the paper
    ld b,c
    ld c,a
    ld a,8
cell_line:
    ex af,af
    ld a,(hl)
    inc hl
    push hl
    ld l,a
    __endasm;
    PIXEL(0); PIXEL(1); PIXEL(2); PIXEL(3); PIXEL(4); PIXEL(5); PIXEL(6); PIXEL(7);
    __asm
    pop hl
    ld a,e
    sub 8
    ld e,a
    inc d
    ex af,af
    dec a
    jr nz,cell_line
    ret
    __endasm;
}

static uint8_t *eight(uint8_t *to, uint8_t m, uint8_t p, const uint8_t *pairs)
{
    *to++ = pairs[(m >> 4 & 0x0C) | p >> 6];
    *to++ = pairs[(m >> 2 & 0x0C) | (p >> 4 & 3)];
    *to++ = pairs[(m & 0x0C) | (p >> 2 & 3)];
    *to++ = pairs[(uint8_t)(m << 2 & 0x0C) | (p & 3)];
    return to;
}

void tile_make(uint8_t *tile, const uint8_t *from, uint8_t step, uint8_t cut, uint8_t rows, const uint8_t *pairs)
{
    uint8_t i = 16, k;

    for (; rows; --rows, --i) {
        tile = eight(tile, from[0], from[1], pairs);
        if (cut)
            for (k = 4; k; --k)
                *tile++ = 0;
        else
            tile = eight(tile, from[2], from[3], pairs);
        from += step;
    }
    for (; i; --i)
        for (k = 8; k; --k)
            *tile++ = 0;
}

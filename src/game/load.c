/* Reads the files of a level from the player's disk images. */
#include <stdint.h>

#include "mem/mem.h"
#include "spooge.h"
#include "game/game.h"
#include "bank.h"
#include "blocks.h"

#define SECTOR 512
#define FIRST_LEVEL_2 7         /* the files of level 1, then file 7 */

extern orig_read_t request;



/* A file to a place that starts `off` bytes into a page, `most` bytes of it. */
static void file_read(uint8_t f, uint8_t page, uint16_t off, uint16_t most)
{
    const uint16_t *at = files[f].side ? sectors_2 : sectors_1;
    uint8_t i, n;
    uint16_t s;

    for (i = files[f].first; i != files[f].first + files[f].runs; ++i) {
        s = runs[i].first;
        for (n = runs[i].count; n && most; --n, ++s) {
            request.file = files[f].side;
            request.pos = (uint32_t)at[s] << 8;
            request.len = most < SECTOR ? most : SECTOR;
            request.page = page + (uint8_t)(off >> 13);
            request.off = off & 0x1FFF;
            if (sp_far8_ptr(orig_read, &request, SPO_PAGE_DISK) != (void *)SPO_OK)
                load_result = SPO_READ;
            off += request.len;
            most -= request.len;
        }
    }
}

void *level_load(void)
{
    static uint8_t common;
    uint8_t f = level == 1 ? 0 : FIRST_LEVEL_2 + (level - 2) * 6;

    load_result = SPO_OK;
    file_read(f, PAGE_LOW, 0x1B15, 0x2400);             /* 0x5B15 */
    file_read(f + 1, PAGE_LOW, 0x4520, 0x3AE0);         /* 0x8520, up to 0xBFFF */
    file_read(f + 2, PAGE_7, 0x1B00, 0x2500);
    file_read(f + 3, PAGE_3, 0, 0x4000);
    file_read(f + 4, PAGE_4, 0, 0x4000);
    file_read(f + 5, PAGE_6, 0, 0x4000);
    if (!common) {                      /* the same for all levels, and nothing changes it */
        file_read(FILE_7, PAGE_1, 0, 0x4000);
        common = 1;
    }
    return 0;
}

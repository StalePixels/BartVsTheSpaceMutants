/* The start, the time, and the way between the banks. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game/game.h"
#include "game/sound.h"

#define VECTORS 32
#define TUNE_TITLE 0
#define LAST_LEVEL 5
#define TITLE_SECONDS 8
#define END_WAIT      50

orig_read_t request;            /* disk.h wants it in main memory */
uint8_t level = 1;
volatile uint8_t frames;
static volatile uint8_t loading;
uint8_t load_result;            /* SPO_OK, or what stopped the load */
uint8_t sixty;
uint8_t window_page;
uint16_t passes_made, late;     /* for the tests: passes, and frames that were lost */

static uint8_t vectors[VECTORS + VECTORS - 1];

static void frame_interrupt(void)
{
    static uint8_t sixth;

    ++frames;
    if (sixty && ++sixth == 6) {        /* 50 ticks a second */
        sixth = 0;
        return;
    }
    if (!loading)                       /* a load has the slots that the music uses */
        sound_tick();
}

void window(uint8_t page)
{
    window_page = page;
    ZXN_WRITE_MMU3(page);
}

void rom_out(void)
{
    ZXN_WRITE_MMU0(PAGE_3);
    ZXN_WRITE_MMU1(PAGE_3 + 1);
}

void rom_in(void)
{
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
}

/* --- the original's memory for the rules ---------------------------------- */

uint8_t orig_byte(uint16_t a)
{
    if (a >= THINGS_AT)
        return *(uint8_t *)(a - THINGS_AT);
    window(LOW_PAGE(a));
    return *(uint8_t *)(WINDOW | (a & 0x1FFF));
}

uint16_t orig_word(uint16_t a)
{
    return orig_byte(a) | (uint16_t)orig_byte(a + 1) << 8;
}

void orig_put(uint16_t a, uint8_t b)
{
    if (a >= THINGS_AT) {
        *(uint8_t *)(a - THINGS_AT) = b;
        return;
    }
    window(LOW_PAGE(a));
    *(uint8_t *)(WINDOW | (a & 0x1FFF)) = b;
}

/* --- the keys -------------------------------------------------------------- */

__sfr __banked __at 0x7FFE row_space;
__sfr __banked __at 0xFBFE row_q;
__sfr __banked __at 0xFDFE row_a;
__sfr __banked __at 0xDFFE row_p;
__sfr __banked __at 0xEFFE row_0;
__sfr __banked __at 0xF7FE row_1;

/* All three sets of the original at once. */
void keys_read(void)
{
    uint8_t k = 0, a;

    if (!(row_space & 1)) k |= KEY_FIRE;
    if (!(row_q & 1)) k |= KEY_UP;
    if (!(row_a & 1)) k |= KEY_DOWN;
    a = row_p;
    if (!(a & 1)) k |= KEY_RIGHT;
    if (!(a & 2)) k |= KEY_LEFT;
    a = row_0;
    if (!(a & 0x01)) k |= KEY_FIRE;
    if (!(a & 0x02)) k |= KEY_UP;
    if (!(a & 0x04)) k |= KEY_DOWN;
    if (!(a & 0x08)) k |= KEY_RIGHT;
    if (!(a & 0x10)) k |= KEY_LEFT;
    a = row_1;
    if (!(a & 0x10)) k |= KEY_FIRE;
    if (!(a & 0x08)) k |= KEY_UP;
    if (!(a & 0x04)) k |= KEY_DOWN;
    if (!(a & 0x02)) k |= KEY_RIGHT;
    if (!(a & 0x01)) k |= KEY_LEFT;
    keys = k;
}

/* --- a level ---------------------------------------------------------------- */

static uint8_t scene(uint8_t which)
{
    return (uint8_t)(uint16_t)sp_far16_ptr(scene_run, (void *)(uint16_t)which, SP_BANK16(BANK_VIEW));
}

static void music(uint8_t on)
{
    intrinsic_di();
    if (on)
        music_start(TUNE_TITLE);
    else
        music_stop();
    intrinsic_ei();
}

/* The picture of the game and the credits in turn, with the music, until fire. */
static void title_wait(void)
{
    static uint8_t shown;               /* the start-up shows it the first time */
    uint8_t last, seconds, n;

    music(1);
    for (;;) {
        if (shown) {
            rom_in();
            ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0);
            loading = 1;
            sp_far8(loading_load, SPO_PAGE_DISK);
            loading = 0;
            ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, L2_A);
        }
        shown = 1;
        for (seconds = TITLE_SECONDS; seconds; --seconds)
            for (n = 50, last = frames; n; --n, last = frames) {
                while (frames == last)
                    ;
                keys_read();
                if (keys & KEY_FIRE)
                    return;
            }
        rom_out();
        if (scene(SCENE_CREDITS))
            return;
    }
}

static void level_play(void)
{
    uint8_t last, part = 0;

    loading = 1;
    sp_far16(level_load, SP_BANK16(BANK_LOAD));
    loading = 0;
    if (load_result != SPO_OK) {
        ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
        return;
    }
    rom_out();
    sp_far16(rules_tables, SP_BANK16(BANK_LOAD));
    if (level == 1)
        title_wait();
    rom_out();
    scene(SCENE_PLAN);
    music(0);
    sp_far16(rules_start, SP_BANK16(BANK_RULES));
    sp_far16(view_start, SP_BANK16(BANK_VIEW));
    last = frames;
    for (;;) {
        while (frames == last)
            ;
        if ((uint8_t)(frames - last) > 1)
            late += (uint8_t)(frames - last) - 1;
        last = frames;
        if (sixty && ++part == 6) {     /* 50 passes a second */
            part = 0;
            continue;
        }
        sp_far16(view_pass, SP_BANK16(BANK_VIEW));
        keys_read();
        sp_far16(rules_pass, SP_BANK16(BANK_RULES));
        ++passes_made;
        if (game.over || game.won)
            return;
    }
}

/* The time that is left becomes points. Fire gives all of it at once. */
static void time_count(void)
{
    uint8_t last, n;

    do {
        last = frames;
        while (frames == last)
            ;
        keys_read();
        for (n = keys & KEY_FIRE ? 255 : 1; n && game.time; --n)
            sp_far16(rules_count, SP_BANK16(BANK_RULES));
        sp_far16(view_pass, SP_BANK16(BANK_VIEW));
    } while (game.time);
    for (n = END_WAIT; n; --n) {
        last = frames;
        while (frames == last)
            ;
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    sixty = sp_video_is_60hz();
    sp_irq_im2_on((void *)(((uint16_t)vectors + VECTORS - 1) & ~(VECTORS - 1)), frame_interrupt);
    for (;;) {
        level_play();
        if (game.over) {
            music(1);
            scene(SCENE_LAUGH);
        } else if (game.won) {
            music(0);
            time_count();
            if (level == LAST_LEVEL)
                scene(SCENE_END);
        }
        rom_in();
        if (load_result != SPO_OK)
            for (;;)
                ;
        level = game.won && level < LAST_LEVEL ? level + 1 : 1;
    }
}

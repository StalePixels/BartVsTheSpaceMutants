/* The code of script actions that only one of the levels 2 to 4 has. The addresses are
 * those of its code. */
#include "rules.h"
#include "touch.h"
#include "levels.h"

/* --- the name ---
 *
 * What the aliens leave gives the letters of a name of the family. With all of them she
 * or he helps Bart against the last one of the level. In levels 1 and 4 the helper has
 * a place in the list, past the end until now. In 2 and 3 a script looks. */
#define HELPER_1    0xD219      /* where the list has the helper's x */
#define HELPER_1_X  0x3010
#define HELPER_4    0xD1D3
#define HELPER_4_X  0x2CC8

static void word_put(uint16_t a, uint16_t v)
{
    orig_put(a, (uint8_t)v);
    orig_put(a + 1, v >> 8);
}

static uint8_t name_done(void)
{
    return !at.letters || orig_byte(at.letters + game.letters) < 'A';
}

void letter_give(void)
{
    if (name_done())
        return;
    ++game.letters;
    if (!name_done())
        return;
    if (level == 1)
        word_put(HELPER_1, HELPER_1_X);
    else if (level == 4)
        word_put(HELPER_4, HELPER_4_X);
}

/* --- walks by chance: for each state four entries of x speed and next state --- */
#define WALKS_2 0xD600
#define WALKS_3 0xCB8C

static uint8_t walk(thing_t *t, uint16_t walks, uint8_t state)
{
    uint16_t a = walks + (uint8_t)(state << 4) + (rules_random() & 0x0C);

    t->vx = orig_word(a);
    return orig_byte(a + 2);
}

static uint16_t swapped(uint16_t v)
{
    return v << 8 | v >> 8;
}

/* --- level 4 --- */
#define WAY_BACK  0xCD9A        /* where those who walk to and fro turn */
#define WAY_ON    0xCDA4
#define LEAPS     0xDB34        /* the scripts of the leaps, 4 for each kind of leaper */
#define SHOWS_OFF 0xC510

static uint8_t shows_off;

static void own_4(thing_t *t, uint16_t a, uint16_t *s)
{
    int16_t d = t->x - bart.x;
    uint8_t n;

    switch (a) {
    case 0xCCFF:                        /* near Bart it goes on */
        if (d < 0)
            d = -d;
        if (d < 0x40)
            *s += 4;
        break;
    case 0xDAF7:
        t->link = 1;
        t->shift = rules_random() & 7;
        /* falls through */
    case 0xDB02:                        /* the next leap */
        if (--t->link & 0x1F)
            break;
        n = t->link + 0x40;
        t->link += 0x68;
        n = n << 2 | n >> 6;
        *s = orig_word(LEAPS + (uint8_t)(n << 1) + ((t->shift & 7) << 3));
        break;
    case 0xCD2E:
        t->vx = 0;
        if (orig_word(WAY_BACK + (t->shift & 15)) >= swapped(t->x))
            t->vx = -0x100;
        else
            t->count = 0;
        break;
    case 0xCD64:
        t->vx = 0;
        if (orig_word(WAY_ON + (t->shift & 15)) < swapped(t->x))
            t->vx = 0x100;
        else
            t->count = 0;
        break;
    case 0xCDAE:                        /* towards him, faster from far away */
        if (d >= 0)
            t->vx = (uint16_t)(-((d & 0xF0) >> 5)) << 8 | 0xFF;
        break;
    case 0xC518:
        d = t->x - camera;
        if (shows_off && d >= 0xC0 && d < 0xD0)
            *s = SHOWS_OFF;
        break;
    case 0xC5CF:
        shows_off = 1;
        break;
    case 0xC5D7:
        shows_off = 0;
        break;
    case 0xC7DC:
        if (pass_count & 0x3F)
            t->flags = 0;
        break;
    }
}

/* --- level 2 --- */
#define CHANCES      0xD5AF     /* four scripts, one by chance */
#define HELPED_2     0xCDB7
#define HELPED_3     0xCC00

static thing_t *to_last;        /* it changes places with the last one before the next pass */

void own_start(void)
{
    shows_off = 0;
    to_last = 0;
    game.letters = game.helper = 0;
}

void own_pass(void)
{
    thing_t *last = things + THINGS - 1, other;

    if (!to_last)
        return;
    other = *last;
    *last = *to_last;
    *to_last = other;
    to_last = 0;
}

static void own_2(thing_t *t, uint16_t a, uint16_t *s)
{
    switch (a) {
    case 0xC686:
        to_last = t;
        break;
    case 0xCDC2:                        /* the guard is slower from now on */
        word_put(0xCD96, 0x0300);
        word_put(0xCD73, 0x0100);
        word_put(0xCD80, 0xFF00);
        break;
    case 0xCDD7:
        if (name_done()) {
            game.helper = 1;
            *s = HELPED_2;
        }
        break;
    case 0xD59B:
        *s = orig_word(CHANCES + ((rules_random() & 3) << 1));
        break;
    case 0xD5D4:
        t->reload = 0;
        break;
    case 0xD5DB:
        t->reload = walk(t, WALKS_2, t->reload);
        break;
    }
}

/* 1: the thing has gone. */
uint8_t own_other(thing_t *t, uint16_t a, uint16_t *s)
{
    if (level == 2) {
        own_2(t, a, s);
    } else if (level == 4) {
        own_4(t, a, s);
    } else if (a == 0xCF4C) {           /* level 3: nobody comes in the picture's middle */
        if ((uint16_t)(t->x - camera) < 0x100) {
            t->flags &= ~LIVE;
            return 1;
        }
    } else if (a == 0xCB5B) {
        t->frames = walk(t, WALKS_3, t->frames);
        t->flags = t->vx < 0 ? t->flags & ~LEFT : t->flags | LEFT;
    } else if (a == 0xCC0E && name_done()) {
        game.helper = 1;
        *s = HELPED_3;
    }
    return 0;
}

/* The picture of a level: the background on Layer 2, all that moves as sprites. */
#include <stdint.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "layer2/layer2.h"
#include "game/game.h"
#include "view/view.h"
#include "bank.h"
#include "rules/levels.h"
#include "view/figures.h"

#define DISPLAY_CONTROL 0x69    /* NextReg: bit 7 is Layer 2 */

#define COLUMNS   32
#define ROWS      20
#define STEP      21            /* columns from one screen to the next */
#define SCREENS   96
#define HIGH      160
#define TOP       0x2C          /* y of the first line of the picture */

#define SPRITE_X  32            /* the sprites start this far outside the picture */
#define SPRITE_Y  32
#define PATTERNS  128           /* of 16 x 16 pixels in 4 bits */
#define TILE      16
#define TILE_SIZE 128
#define PROBES    8

/* Lists of Bart's pictures from at.bart on: an address for each pixel that he moves. */
#define TOP_KEY    0x00
#define TOP_STAND  0x10
#define TOP_LOOK   0x20
#define LEGS_WALK  0x30
#define LEGS_STAND 0x70
#define LEGS_AIR   0x80
#define SPECS_FRAMES 0xF3
#define LEGS_DOWN 0x10          /* the legs are this far below the top */
#define TOP_SIZE  (16 << 2 | 2) /* as in a frame table: height, width less 1 */
#define LEGS_SIZE (15 << 2 | 2)

/* Where each screen starts, as an address in its bank at 0xC000. */
BANK_ARRAY(uint8_t *, column_at, SCREENS);

static uint8_t shown = 0xFF;            /* the number of the screen on Layer 2 */
static uint8_t hidden_bank = L2_B;

BANK_ARRAY(uint8_t, column, 2 * ROWS);
BANK_ARRAY(uint8_t, tile, TILE_SIZE);
BANK_ARRAY(uint16_t, owner, PATTERNS);  /* the picture in each pattern */
BANK_ARRAY(uint8_t, used, PATTERNS);    /* the pass that used it last */
static uint8_t now;
static uint8_t slot, slots_before;

/* Eight pixels of a mask byte and a pixel byte, two to a byte. */
BANK_ARRAY(uint8_t, pairs, 16);         /* mask and pixel of two pixels -> 2 x 4 bits */

/* --- the background --------------------------------------------------------- */

/* The bank of the level is at `p` in MMU3 and MMU2 cannot move, so one column is
 * read through the window, a byte at a time. */
static uint8_t map_page;
static uint8_t map_get(uint8_t *p)
{
    uint8_t page = map_page + ((uint16_t)p >> 13 & 1);

    if (page != window_page)
        window(page);
    return *(uint8_t *)(WINDOW | ((uint16_t)p & 0x1FFF));
}

/* Reads a column to `column`, high byte first. Returns the next one's place. */
static uint8_t *column_read(uint8_t *p)
{
    uint8_t n = ROWS, run, a, b, *to = column;

    while (n) {
        a = map_get(p);
        b = map_get(p + 1);
        p += 2;
        run = 1;
        if (a & 0x80) {
            run = (a >> 2 & 31) + 1;
            a &= 3;
        }
        do {
            *to++ = a;
            *to++ = b;
            --n;
        } while (--run && n);
    }
    return p;
}

static void screens_find(void)
{
    uint8_t *p = (uint8_t *)0xC000;
    uint8_t n, c;

    map_page = PAGE_4;
    for (n = 0; n != SCREENS; ++n) {
        if (n == at.screens) {
            map_page = PAGE_6;
            p = (uint8_t *)0xC000;
        }
        column_at[n] = p;
        for (c = STEP; c; --c)
            p = column_read(p);
    }
}

/* In levels with a sky, bright cyan has a colour of its own in each row of cells. */
#define SKY        13
#define SKY_FIRST  16
static uint8_t sky;

/* The cells of the picture, for the paint. */
BANK_ARRAY(uint16_t, cells, COLUMNS * ROWS);

static void cell_put(uint8_t bank, uint8_t x, uint8_t y, uint8_t keep, uint8_t add)
{
    const uint8_t *cell = (const uint8_t *)cells[(uint16_t)y << 5 | x];
    uint8_t page = bank * 2 + (y >> 2), c, ink, paper;

    if (page != window_page)
        window(page);
    c = (cell[8] & keep) | add;
    paper = c >> 3 & 15;
    ink = (c & 7) | (paper & 8);
    if (add & 0x80) {
        c = ink;
        ink = paper;
        paper = c;
    }
    if (paper == SKY && sky)
        paper = SKY_FIRST + y;
    if (ink == SKY && sky)
        ink = SKY_FIRST + y;
    cell_draw(cell, (uint8_t *)(WINDOW + ((uint16_t)(y & 3) << 11) + (uint16_t)(x << 3)), (uint16_t)paper << 8 | ink);
}

/* Draws a picture on the hidden one: its columns from `p` in the page `from`, and its
 * cells from `cell` in the page `page`. */
static void picture_draw(uint8_t *p, uint8_t from, uint8_t page, uint16_t cell)
{
    uint8_t x, y, i;

    ZXN_WRITE_MMU0(page);
    ZXN_WRITE_MMU1(page + 1);
    for (x = 0; x != COLUMNS; ++x) {
        map_page = from;
        p = column_read(p);
        for (y = 0; y != ROWS; ++y) {
            i = y << 1;
            cells[(uint16_t)y << 5 | x] = ((uint16_t)column[i] << 8 | column[i + 1]) * 9 + cell;
            cell_put(hidden_bank, x, y, 0xFF, 0);
            cell_colours[(uint16_t)y << 5 | x] = ((const uint8_t *)cells[(uint16_t)y << 5 | x])[8];
        }
    }
    rom_out();                          /* the things again */
}

/* The other picture shows. */
static void picture_flip(void)
{
    ZXN_WRITE_REG(REG_LAYER_2_RAM_BANK, hidden_bank);
    ZXN_WRITE_REG(DISPLAY_CONTROL, 0x80);           /* Layer 2 shows */
    hidden_bank = hidden_bank == L2_A ? L2_B : L2_A;
}

static void screen_draw(uint8_t n)
{
    /* The cells are in the two pages below 0x8000. */
    picture_draw(column_at[n], n < at.screens ? PAGE_4 : PAGE_6, PAGE_LOW, at.cells - 0x4000);
}

/* What the rules painted in the last pass. */
static void paint_draw(void)
{
    const paint_t *p = paints;
    uint8_t bank = hidden_bank == L2_A ? L2_B : L2_A, x, y, i, right, low;
    uint8_t *colours;

    if (!paint_count)
        return;
    ZXN_WRITE_MMU0(PAGE_LOW);
    ZXN_WRITE_MMU1(PAGE_LOW + 1);
    for (i = paint_count; i; --i, ++p) {
        right = p->column + p->columns;
        if (right > COLUMNS)
            right = COLUMNS;
        low = p->row + p->rows;
        if (low > ROWS)
            low = ROWS;
        for (y = p->row; y < low; ++y)
            for (x = p->column; x < right; ++x) {
                colours = cell_colours + ((uint16_t)y << 5 | x);
                if (((*colours & p->keep) | p->add) == *colours)
                    continue;           /* many things paint again and again */
                *colours = (*colours & p->keep) | p->add;
                cell_put(bank, x, y, p->keep, p->add);
            }
    }
    rom_out();
    paint_count = 0;
}

/* --- the sprites -------------------------------------------------------------- */

/* The colours of the picture at `a` in the pages of the level, or 0. */
static uint16_t figure_at;              /* its place / 4 */
static uint8_t figure_find(uint16_t a)
{
    const uint16_t *p = (const uint16_t *)0;

    ZXN_WRITE_MMU0(figure_pages[level - 1]);
    while (*p < a)
        p += 2;
    if (*p != a)
        return 0;
    figure_at = p[1];
    return 1;
}

/* Puts the colours over a pattern. `line` is the first line of it in the picture. */
static void figure_add(uint8_t wide, uint8_t cut, uint8_t line, uint8_t col, uint8_t rows)
{
    uint32_t place = ((uint32_t)figure_at << 2) + (uint16_t)line * wide * 4 + (col << 3);
    uint8_t page = figure_pages[level - 1] + (uint8_t)(place >> 13), k, n = cut ? 4 : 8;
    const uint8_t *from = (const uint8_t *)((uint16_t)place & 0x1FFF);
    uint8_t *to = tile;

    ZXN_WRITE_MMU0(page);
    ZXN_WRITE_MMU1(page + 1);
    for (; rows; --rows) {
        for (k = 0; k != n; ++k)
            to[k] ^= from[k];
        to += 8;
        from += wide << 2;
    }
}

/* The pattern that has the 16 x 16 pixels at `a`, `wide` bytes to a row of the
 * picture, `rows` rows. It is at `line` and column `col` of the picture at `whole`. */
static uint8_t pattern_get(uint16_t a, uint8_t wide, uint8_t cut, uint8_t rows, uint16_t whole, uint8_t line, uint8_t col)
{
    uint8_t h = (uint8_t)(a >> 2) ^ (uint8_t)(a >> 8), i, best = 0xFF;

    h &= PATTERNS - 1;
    for (i = PROBES; i; --i) {
        if (owner[h] == a) {
            used[h] = now;
            return h;
        }
        if (best == 0xFF && used[h] != now)
            best = h;
        h = (h + 1) & (PATTERNS - 1);
    }
    if (best == 0xFF)
        return best;
    owner[best] = a;
    used[best] = now;
    if (a >= 0xC000) {
        ZXN_WRITE_MMU0(PAGE_7);
        ZXN_WRITE_MMU1(PAGE_7 + 1);
        tile_make(tile, (const uint8_t *)(a - 0xC000), wide * 2, cut, rows, pairs);
    } else {
        ZXN_WRITE_MMU0(PAGE_LOW + 2);
        ZXN_WRITE_MMU1(PAGE_LOW + 3);
        tile_make(tile, (const uint8_t *)(a - 0x8000), wide * 2, cut, rows, pairs);
    }
    if (figure_find(whole))
        figure_add(wide, cut, line, col, rows);
    rom_out();
    sp_spr_4bpp_pattern_upload(best, 1, tile);
    return best;
}

static void picture(uint16_t a, uint8_t size, uint16_t x, uint8_t y, uint8_t turned)
{
    uint8_t high = size >> 2, wide = (size & 3) + 1;
    uint8_t row, col, n, cols = (wide + 1) >> 1;
    uint16_t from, sx, whole = a;

    if (!high)
        return;
    for (row = 0; row < high; row += TILE) {
        from = a;
        for (col = 0; col != cols; ++col, from += 4) {
            n = pattern_get(from, wide, (col << 1) + 1 == wide, high - row > TILE ? TILE : high - row, whole, row, col);
            if (n == 0xFF || slot == SP_SPR_SLOTS)
                continue;
            /* turned: the last byte of a row comes first */
            sx = turned ? x + (wide << 3) - TILE - (col << 4) : x + (col << 4);
            sp_spr_attr5_set(slot++, (sx + SPRITE_X) & 511, (uint16_t)y + row + SPRITE_Y - TOP, n,
                             turned ? SP_SPR_VISIBLE | SP_SPR_XMIRROR : SP_SPR_VISIBLE, SP_SPR_4BPP);
        }
        a += (uint16_t)wide << 5;
    }
}

static void thing_draw(const thing_t *t)
{
    uint8_t n = t->shift & 7, x = t->x;
    uint16_t left = t->x - camera, entry;

    if (!(t->flags & LIVE) || t->flags & HIDDEN || left > 255)
        return;
    if (n) {                    /* a picture for each place in a column */
        if (t->flags & LEFT)
            x = ~x;
        n = n == 7 ? x & 7 : n == 3 ? x >> 1 & 3 : n == 1 ? x >> 2 & 1 : 0;
    }
    entry = t->table + 3 * (uint8_t)(n + t->frame);
    if (game.specs && t->flags & SPECS)
        entry += SPECS_FRAMES;          /* what they are in truth */
    picture(orig_word(entry), orig_byte(entry + 2), left & ~7, (uint8_t)t->y + (quake & 3), t->flags & LEFT);
}

static void bart_draw(void)
{
    uint8_t x = bart.x, still = !(keys & (KEY_LEFT | KEY_RIGHT | KEY_DOWN));
    uint8_t ground = bart.y == at.ground || !bart.in_air, i;
    uint16_t left = (bart.x - camera) & ~7;
    uint8_t list;

    if (game.safe & 3)                  /* he flashes when he was hurt */
        return;
    i = bart.right ? x : ~x;
    list = LEGS_WALK;
    if (!ground)
        list = LEGS_AIR;
    else if (still)
        list = LEGS_STAND;
    i &= list == LEGS_WALK ? 0x1F : 7;
    picture(orig_word(at.bart + list + 2 * i), LEGS_SIZE, left, bart.y + LEGS_DOWN, !bart.right);

    i = (bart.right ? x : ~x) & 7;
    list = TOP_KEY;
    if (still && ground)
        list = pass_count >> 3 & 0x1F ? TOP_STAND : TOP_LOOK;
    picture(orig_word(at.bart + list + 2 * i), TOP_SIZE, left, bart.y, bart.right);
}

/* --- the panel ------------------------------------------------------------------ */

#define FONT_ROWS 5
#define NAME_LEN  16
#define BLANK     ('=' - '0')  /* the empty character of the font */
#define NAME_Y    169
#define VALUES_Y  178
#define NAME_X    7             /* in columns */

/* The values on the panel, in the original's columns: score, lives, time, goals. */
enum { SHOWS = 12, SCORE_X = 7, LIVES_X = 14, TIME_X = 16, GOALS_X = 20 };
BANK_ARRAY(uint8_t, panel_was, SHOWS + 2);
BANK_ARRAY(uint8_t, panel_now, SHOWS + 2);
static uint8_t panel_new;

/* A character on both pictures. c is its code less '0'. */
static uint8_t letter_ink = LETTER_WHITE, letter_paper;

void scene_ink(uint8_t ink, uint8_t paper)
{
    letter_ink = ink;
    letter_paper = paper;
}

void letter(uint8_t x, uint8_t y, uint8_t c)
{
    uint16_t from = at.font + 5 * c;
    uint8_t rows[FONT_ROWS], i, b, k, bank;
    uint8_t *to;

    for (i = 0; i != FONT_ROWS; ++i)
        rows[i] = orig_byte(from + i);
    for (bank = L2_A;; bank = L2_B) {
        for (i = 0; i != FONT_ROWS; ++i) {
            window(bank * 2 + ((uint8_t)(y + i) >> 5));
            to = (uint8_t *)(WINDOW | (uint16_t)((y + i) & 31) << 8 | (uint8_t)(x << 3));
            for (b = rows[i], k = 8; k; --k, b <<= 1)
                *to++ = b & 0x80 ? letter_ink : letter_paper;
        }
        if (bank == L2_B)
            break;
    }
}

static void panel_clear(void)
{
    uint8_t bank;
    uint16_t n;
    uint8_t *to;

    for (bank = L2_A;; bank = L2_B) {
        window(bank * 2 + (HIGH >> 5));
        to = (uint8_t *)WINDOW;
        for (n = 0; n != 0x2000; ++n)
            *to++ = 0;
        if (bank == L2_B)
            break;
    }
}

/* The hint: a letter in each pass, over the values. */
static uint8_t hint_x, hint_y;
static uint16_t hint_at;

static void hint_draw(void)
{
    uint8_t c;

    if (hint.on != HINT_SHOWS) {
        if (hint.on == HINT_NEW)
            panel_clear();
        hint.on = HINT_SHOWS;
        hint_at = hint.text;
        hint_x = hint.place & 31;
        hint_y = 128 + (((uint8_t)hint.place >> 5) << 3) + (hint.place >> 8 & 7);
    }
    c = orig_byte(hint_at);
    if (c & 0x80) {                     /* the next line */
        hint_x = 0;
        hint_y += 8;
        ++hint_at;
    } else if (c) {
        letter(hint_x++, hint_y, c - '0');
        ++hint_at;
    } else if (!hint.time--) {
        hint.on = HINT_NONE;
        panel_clear();
        panel_new = 1;
    }
}

/* The letters of the helper's name that Bart has. */
#define NAME_ROW  186
#define NO_LETTER (';' - '0')
static uint8_t letters_was;

static void name_draw(void)
{
    uint8_t i, c;

    if (!at.letters || (panel_new != 1 && letters_was == game.letters))
        return;
    letters_was = game.letters;
    for (i = 0; (c = orig_byte(at.letters + i)) >= 'A'; ++i)
        letter(i, NAME_ROW, i < letters_was ? c - '0' : NO_LETTER);
}

/* The helper of levels 2 and 3, at the right edge of the picture. */
#define HELPER_X   240
#define HELPER_Y   1
#define HELPER_2   0x79DE       /* 30 lines */
#define HELPER_3   0x1678       /* 32 lines, in the second page of bank 7 */

static void helper_draw(void)
{
    uint8_t lines[64], i, k, b, y, c, bank;
    uint8_t *to;

    if (level == 3)
        window(PAGE_7 + 1);
    for (i = 0; i != 64; ++i)
        lines[i] = level == 3 ? ((const uint8_t *)WINDOW)[HELPER_3 + i] : orig_byte(HELPER_2 + i);
    for (bank = L2_A;; bank = L2_B) {
        for (i = 0; i != (level == 3 ? 64 : 60); ++i) {
            y = HELPER_Y + (i >> 1);
            c = cell_colours[((uint16_t)(y & 0xF8) << 2) + 30 + (i & 1)];
            window(bank * 2 + (y >> 5));
            to = (uint8_t *)(WINDOW | (uint16_t)(y & 31) << 8 | (HELPER_X + ((i & 1) << 3)));
            for (b = lines[i], k = 8; k; --k, b <<= 1)
                *to++ = (b & 0x80 ? c & 7 : c >> 3 & 7) | (c >> 3 & 8);
        }
        if (bank == L2_B)
            break;
    }
}

static void panel_draw(void)
{
    static const uint8_t at_room[SHOWS] = { 7, 8, 9, 10, 11, 12, LIVES_X, TIME_X, TIME_X + 1, TIME_X + 2, GOALS_X, GOALS_X + 1 };
    const uint8_t *place = at_room;
    uint8_t i, n, c;
    uint16_t t = game.time, name;

    if (hint.on) {
        hint_draw();
        return;
    }

    for (i = 0; i != 3; ++i) {
        panel_now[2 * i] = game.score[i] >> 4;
        panel_now[2 * i + 1] = game.score[i] & 15;
    }
    panel_now[6] = game.lives;
    for (i = 0; t >= 100; t -= 100) ++i;
    panel_now[7] = i;
    for (i = 0; t >= 10; t -= 10) ++i;
    panel_now[8] = i;
    panel_now[9] = t;
    panel_now[10] = game.goals >> 4;
    panel_now[11] = game.goals & 15;
    panel_now[12] = object;
    panel_now[13] = object == COIN ? game.coins : object == CAN || object == CATAPULT || object == DART_GUN ? spray.cans : have[object];
    for (i = 0; i != SHOWS; ++i)
        if (panel_new == 1 || panel_now[i] != panel_was[i])
            letter(place[i], VALUES_Y, panel_now[i]);
    if (panel_new == 1 || panel_now[12] != panel_was[12] || panel_now[13] != panel_was[13]) {
        name = orig_word(at.names + 2 * object_place);
        n = panel_now[13];
        for (i = 0; i != NAME_LEN && (c = orig_byte(name + i)) >= '0'; ++i) {
            if (c < ':')                /* the count of the object, in the last place or two */
                c = (orig_byte(name + i + 1) < '0' ? n & 15 : n >> 4) + '0';
            letter(NAME_X + i, NAME_Y, c - '0');
        }
        for (; i != NAME_LEN; ++i)
            letter(NAME_X + i, NAME_Y, BLANK);
    }
    for (i = 0; i != SHOWS + 2; ++i)
        panel_was[i] = panel_now[i];
    name_draw();
    panel_new = 2;
}

/* --- the calls ----------------------------------------------------------------- */

/* The colours of each level, in the order of the Spectrum: black, blue, red, magenta,
 * green, cyan, yellow, white, and the bright ones. None is 0xE3, the transparent one. */
static const uint8_t colours_room[6][16] = {
    { 0x00, 0x2A, 0x84, 0x86, 0x30, 0x52, 0xB1, 0x92, 0x00, 0x2B, 0xA4, 0xC7, 0x55, 0x9F, 0xF9, 0xDB },
    { 0x00, 0x06, 0x84, 0x86, 0x30, 0x2E, 0xB1, 0x92, 0x00, 0x0B, 0xA4, 0xC7, 0x55, 0x73, 0xF9, 0xDB },
    { 0x00, 0x06, 0x84, 0x86, 0x34, 0x2E, 0xB1, 0xB6, 0x00, 0x2B, 0xC4, 0xA7, 0x59, 0x9F, 0xF9, 0xFF },
    { 0x00, 0x26, 0x64, 0x86, 0x2C, 0x2E, 0xB1, 0x92, 0x00, 0x4A, 0x84, 0xA7, 0x55, 0x52, 0xFA, 0xDB },
    { 0x00, 0x26, 0x84, 0x86, 0x2D, 0x32, 0xB1, 0xB6, 0x00, 0x2B, 0xC4, 0xC7, 0x55, 0x9F, 0xF9, 0xDB },
    { 0x00, 0x26, 0x84, 0x86, 0x30, 0x2E, 0xB1, 0x92, 0x00, 0x27, 0xC4, 0xA6, 0x58, 0x5B, 0xF9, 0xDB }   /* the scenes */
};
/* The sky, from the top row down. */
static const uint8_t sky_room[20] = {
    0x2F, 0x2F, 0x33, 0x33, 0x53, 0x53, 0x57, 0x57, 0x77, 0x77, 0x7B, 0x7B, 0x9B, 0x9B, 0x9F, 0x9F, 0xBF, 0xBF, 0xBF, 0xBF
};
static const uint8_t white = 0xFF;
static const uint8_t with_sky[5] = { 1, 0, 1, 0, 1 };

static void palette(uint8_t select, const uint8_t *from, uint8_t n)
{
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, select);
    ZXN_WRITE_REG(REG_PALETTE_INDEX, 0);
    for (; n; --n)
        ZXN_WRITE_REG(REG_PALETTE_VALUE_8, *from++);
}

/* The next entries. */
static void palette_more(const uint8_t *from, uint8_t n)
{
    for (; n; --n)
        ZXN_WRITE_REG(REG_PALETTE_VALUE_8, *from++);
}

static void colours_set(uint8_t n)
{
    const uint8_t *c = colours_room[n], *s = sky_room;

    palette(RPC_SELECT_LAYER_2_PALETTE_0, c, 16);
    palette_more(s, 20);
    palette_more(&white, 1);
}

/* The hidden picture, all of it black. */
static void scene_black(void)
{
    uint8_t p;
    uint16_t n;
    uint8_t *to;

    for (p = 0; p != 6; ++p) {
        window(hidden_bank * 2 + p);
        to = (uint8_t *)WINDOW;
        for (n = 0; n != 0x2000; ++n)
            *to++ = 0;
    }
}

void scene_open(void)
{
    uint8_t bank;

    sp_spr_hide_all(0, 0);
    slots_before = 0;
    sky = 0;
    /* on a bank of its own the picture is black until it is drawn */
    for (bank = 0; bank != 2; ++bank) {
        scene_black();
        picture_flip();
    }
    colours_set(5);
    sp_l2_256_clip_set(0, 255, 0, 191);
}

void scene_picture(uint16_t map, uint16_t cell)
{
    picture_draw((uint8_t *)map, PAGE_1, PAGE_1, cell - 0xC000);
    picture_flip();
}

void scene_last(uint16_t map, uint16_t cells)
{
    picture_draw((uint8_t *)map, PAGE_LOW, PAGE_LOW, cells - 0x4000);
    picture_flip();
}

void *view_start(void)
{
    uint8_t i;

    for (i = 0; i != 16; ++i) {         /* bits: mask 1, mask 2, pixel 1, pixel 2 */
        uint8_t v = 0;
        if (!(i & 8)) v = i & 2 ? 0x20 : 0x10;
        if (!(i & 4)) v |= i & 1 ? 0x02 : 0x01;
        pairs[i] = v;
    }
    for (i = 0; i != PATTERNS; ++i)
        owner[i] = 0;
    palette(RPC_SELECT_SPRITES_PALETTE_0, figure_colours, 16);
    sp_spr_hide_all(0, 0);
    sp_spr_transparency_set(0);
    sp_spr_clip_set(0, 255, 0, (uint8_t)(HIGH - 1));
    sp_spr_layers_set((uint8_t)(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU));
    coloured = 0xFF;
    sky = with_sky[level - 1];
    screens_find();
    slots_before = 0;
    shown = 0xFF;
    panel_clear();
    panel_new = 1;
    return 0;
}

void *view_pass(void)
{
    uint8_t i;

    ++now;
    slot = 0;
    /* A later sprite is in front, as a later drawing in the original. */
    if (screen == shown) {
        paint_draw();
        if (!bart.held)
            bart_draw();
        for (i = 0; i != PLACES; ++i)
            thing_draw(&things[i]);
    }
    for (i = slot; i < slots_before; ++i)
        sp_spr_attr5_set(i, 0, 0, 0, 0, SP_SPR_4BPP);
    slots_before = slot;
    if (screen != shown) {
        screen_draw(screen);
        if (shown == 0xFF)
            colours_set(level - 1);
        sp_l2_256_clip_set(0, 255, 0, 191);
        picture_flip();
        shown = screen;
        coloured = screen;
    }
    if (game.helper == 1 && screen == shown) {
        helper_draw();
        game.helper = 2;
    }
    panel_draw();
    return 0;
}

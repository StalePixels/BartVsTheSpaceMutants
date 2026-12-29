/* Steps the whole rules of a level beside a trace of the original, pass by pass.
 * usage: levels LEVEL TRACE MEMORY [COLOURS]     (README.md has their layout) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/rules.h"
#include "../../src/rules/touch.h"
#include "../../src/rules/levels.h"

#define ROW 362
enum { THING = 2, BART = 254, CAM = 338, KEYS = 340, AIR, HOLD, PASS, SAFE, RUN, LIST, FLOORS = 354, LEAST = 358 };
extern void *rules_tables(void), *rules_start(void), *rules_pass(void);
static unsigned char row[2][ROW], mem[65536], undo[65536];
static int chance, asked, seen_from, read_for;
uint8_t level;
static unsigned w(const unsigned char *p) { return p[0] | p[1] << 8; }
uint8_t orig_byte(uint16_t a) { return mem[a]; }
uint16_t orig_word(uint16_t a) { return w(mem + a); }
void orig_put(uint16_t a, uint8_t b) { mem[a] = b; }
uint8_t test_random(void) { asked = 1; return chance; }

static void state_from(const unsigned char *p, const unsigned char *n)
{
    memcpy(things, p + THING, 252);
    bart.x = w(p + BART + 13); bart.x_part = p[BART + 12]; bart.y = p[BART + 19]; bart.y_part = p[BART + 18];
    bart.v = w(p + BART + 16); bart.gravity = 0x60;    /* the original sets it again in each pass */ bart.hold = p[HOLD]; bart.in_air = p[AIR];
    bart.right = p[BART] >> 2 & 1; bart.held = 0;
    bart.least = w(p + LEAST); bart.most = w(p + LEAST + 2);
    if (level == 5) bart.most = 0x7FFF;
    camera = w(p + CAM); screen = camera / SCREEN_STEP; keys = n[KEYS]; pass_count = n[PASS];
    game.safe = p[SAFE]; game.stop = game.walk = game.won = game.paused = 0; game.time = 400;
    come_from = w(p + LIST); come_to = w(p + LIST + 2); list_from = w(p + LIST + 4); list_to = w(p + LIST + 6);
    floor_from = w(p + FLOORS); floor_to = w(p + FLOORS + 2);
    x_from = seen_from < 0x20 ? 0 : seen_from - 0x20; x_to = seen_from + 0x120;
    if (level == 5) {           /* the trace has not whether the door still asks */
        int i, doors = 0;
        for (i = 0; i < THINGS; ++i)
            doors += things[i].flags & LIVE && orig_word(at.touch_actions + orig_byte(at.touch_boxes + 3 * things[i].kind)) == 0xD790;
        if (!doors) plant_start();
    }
    turn = 0;
    if (memcmp(p + LIST, n + LIST, 8)) turn = w(n + LIST + 2) > w(p + LIST + 2) || w(n + LIST) > w(p + LIST) ? 1 : -1;
    if (turn) screen -= turn;
    coloured = 0xFF; new_touch = 0x80;
    spray.on = 0;
}

int main(int c, char **v)
{
    FILE *t, *m, *g = 0;
    static unsigned char cells[2][668];
    int pass = 0, same = 0, bart_bad = 0, thing_bad = 0, shown = 0, i, k, r, ok;
    if (c < 4 || !(t = fopen(v[2], "rb")) || !(m = fopen(v[3], "rb")) || fread(mem, 1, 65536, m) != 65536) return puts("no trace"), 2;
    level = atoi(v[1]);
    rules_tables(); rules_start();
    fseek(m, 0, SEEK_SET); if (fread(mem, 1, 65536, m) != 65536) return 2;
    if (c > 4) g = fopen(v[4], "rb");
    while (fread(row[pass & 1], 1, ROW, t) == ROW) {
        if (!pass) {
            seen_from = w(row[0] + CAM);
            for (i = 0; i < THINGS; ++i)        /* they came before the first row */
                if (row[0][THING + 28 * i] & 128 && (k = w(row[0] + THING + 28 * i + 3))) mem[k + 8] |= 0x20;
        }
        if (g && fread(cells[pass & 1], 1, 668, g) != 668) g = 0;
        unsigned char *n = row[pass & 1], *p = row[~pass & 1];
        if (pass++ && n[BART] & 128 && p[BART] & 128) {
            bart_t bart_was = bart;
            memcpy(undo, mem, 65536);
            for (r = 0, ok = 0; r < 128 && !ok; ++r) {
                memcpy(mem, undo, 65536); chance = r; asked = 0;
                bart = bart_was;
                state_from(p, n);
                if (g) memcpy(cell_colours, cells[pass & 1], 640), coloured = screen;
                if (g && level == 3) memcpy(&things[SHOT], cells[pass & 1] + 640, 28), keys &= ~(things[SHOT].flags & LIVE ? 0 : KEY_FIRE);
                if (hint.on && ++read_for > 60) hint.on = read_for = 0;     /* the view does this */
                rules_pass();
                for (i = 0; i < THINGS; ++i) things[i].flags = (things[i].flags & 0xFC) | (n[THING + 28 * i] & 3);
                ok = !memcmp(things, n + THING, 252);
                if (getenv("NOBURN")) burnt = 0;
                if (game.walk) printf("pass %d: he is hurt and walks to %d\n", pass - 1, game.walk_to);
                if (!asked) break;
            }
            k = bart.x == w(n + BART + 13) && bart.y == n[BART + 19] && bart.y_part == n[BART + 18] && (bart.v & 65535) == (int)w(n + BART + 16)
                && bart.hold == n[HOLD] && bart.in_air == n[AIR];
            if (!k && ++bart_bad && shown++ < 3000)
                printf("pass %d bart: x %d/%d y %02x.%02x/%02x.%02x v %04x/%04x hold %02x/%02x air %02x/%02x keys %02x was x %d y %02x\n", pass - 1, bart.x, w(n + BART + 13),
                    bart.y, bart.y_part, n[BART + 19], n[BART + 18], bart.v & 65535, w(n + BART + 16), bart.hold, n[HOLD], bart.in_air, n[AIR], n[KEYS], w(p + BART + 13), p[BART + 19]);
            if (!ok && ++thing_bad)
                for (i = 0; i < THINGS; ++i)
                    if (memcmp(&things[i], n + THING + 28 * i, 28) && shown++ < 3000) {
                        unsigned char *a = (unsigned char *)&things[i], *b = n + THING + 28 * i;
                        printf("pass %d thing %d kind %02x script %04x flags %02x:", pass - 1, i, p[THING + 28 * i + 2], w(p + THING + 28 * i + 7), p[THING + 28 * i]);
                        for (k = 0; k < 28; ++k) if (a[k] != b[k]) printf(" +%02X %02x/%02x", k, a[k], b[k]);
                        puts("");
                    }
            if (memcmp(p + LIST, n + LIST, 8)) seen_from = w(p + CAM);
            if (ok && k) ++same;
        }
    }
    printf("level %d: %d passes the same, Bart different in %d, things in %d\n", level, same, bart_bad, thing_bad);
    return bart_bad || thing_bad;
}

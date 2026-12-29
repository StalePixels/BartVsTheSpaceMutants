/* Steps the things beside a trace of the original, pass by pass.
 * usage: things TRACE MEMORY [LEVEL] */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define ACTIONS_TABLE
#include "../../src/rules/rules.h"
#include "../../src/rules/touch.h"
#include "../../src/rules/actions.h"
#define LEVELS_TABLE
#include "../../src/rules/levels.h"

#define ROW 428
enum { BART = 39, THING = 123, VARS = 378, LIST = 420 };
uint8_t level = 1;
static unsigned char row[2][ROW], mem[65536], undo[65536];
static int chance, asked, edges, unknown[65536], text;
static unsigned w(const unsigned char *p) { return p[0] | p[1] << 8; }

uint8_t orig_byte(uint16_t a) { return mem[a]; }
uint16_t orig_word(uint16_t a) { return w(mem + a); }
void orig_put(uint16_t a, uint8_t b) { mem[a] = b; }
uint8_t action_of(uint16_t a)
{
    const action_t *t = actions_1;
    for (; t->at; ++t) if (t->at == a) return action_places = t->places, t->action;
    unknown[a]++;
    return 0;
}
uint16_t script_of(uint8_t kind) { return w(mem + KINDS_1 + kind); }
uint8_t rules_random(void) { asked = 1; return chance; }
void text_show(uint16_t a, uint16_t b, uint16_t c) { (void)a; (void)b; (void)c; text = 1; }
uint8_t text_shows(void) { return text; }
void paint_at(const thing_t *t, uint16_t a, uint16_t b, uint16_t c) { (void)t; (void)a; (void)b; (void)c; }

uint8_t own_code(thing_t *t, uint16_t a, uint16_t *s)
{
    int16_t d;
    switch (a) {
    case 0xC5F1: sound = mem[(*s)++]; return 0;
    case 0xD358: *s += 4; return 0;
    case 0xD363: if (rules_random() & 3) *s += 4; return 0;
    case 0xD350: case 0xC6A7: case 0xC72C: case 0xCD9E: case 0xD972: return 0;
    case 0xD2ED: t->vx = w(mem + 0xD2FA + (rules_random() & 14)); return 0;
    case 0xD30A: d = bart.x - t->x; if (d >= 0) t->flags &= 0x7F; t->vx = w(mem + 0xD340 + (((d & 255) >> 4) & 14)); return 0;
    }
    unknown[a]++;
    return 0;
}

void points(uint8_t low, uint8_t high) { (void)low; (void)high; }
static int own[65536];
uint16_t checkpoint_before(uint16_t x) { return x; }
uint8_t touch_of(uint16_t a)
{
    const touch_at_t *t = touch_1;
    for (; t->at; ++t) if (t->at == a) return t->is;
    return TOUCH_OWN;
}
void touch_own(thing_t *t, uint16_t a, const uint8_t *box) { (void)t; (void)box; own[a]++; }
static unsigned char *prev, *next;
/* The turn of the pass before, touch, then the things. */
static void one_pass(void)
{
    camera = w(prev + 2 + 7);
    turn = w(prev + LIST) != w(next + LIST) || w(prev + LIST + 2) != w(next + LIST + 2) ? (w(next + LIST + 2) > w(prev + LIST + 2) || w(next + LIST) > w(prev + LIST) ? 1 : -1) : 0;
    come_from = w(prev + LIST); come_to = w(prev + LIST + 2); list_from = w(prev + LIST + 4); list_to = w(prev + LIST + 6);
    floor_from = w(prev + LIST - 4); floor_to = w(prev + LIST - 2);
    list_turn();
    if (come_from != w(next + LIST) || come_to != w(next + LIST + 2) || list_from != w(next + LIST + 4) || list_to != w(next + LIST + 6)
        || floor_from != w(next + LIST - 4) || floor_to != w(next + LIST - 2)) edges++;
    bart.y = prev[BART + 19]; bart.v = w(prev + BART + 16); bart.in_air = prev[376];
    spray.on = prev[BART + 0x38] >> 7; spray.x = w(prev + BART + 0x45); spray.y = prev[BART + 0x4B];
    game.safe = prev[VARS + 3]; game.goals = 0x20; pass_count = next[VARS + 6];
    touch_pass(at.touch_actions, at.touch_boxes);
    bart.x = w(next + BART + 13);
    things_pass();
}

int main(int n, char **v)
{
    FILE *t = fopen(v[1], "rb"), *m = fopen(v[2], "rb");
    int pass = 0, same = 0, bad = 0, i, k, r, best, live = 0;
    thing_t save[THINGS];
    if (n < 3 || !t || !m || fread(mem, 1, 65536, m) != 65536) return puts("no trace"), 2;
    at = levels[0]; (void)own_1; (void)own_2; (void)own_3; (void)own_4; (void)own_5; (void)touch_2; (void)touch_3; (void)touch_4; (void)touch_5; (void)actions_2; (void)actions_3; (void)actions_4; (void)actions_5;
    while (fread(row[pass & 1], 1, ROW, t) == ROW) {
        unsigned char *now = row[pass & 1], *was = row[~pass & 1];
        if (pass && now[BART] & 128 && was[BART] & 128) {
            memcpy(undo, mem, 65536);
            memcpy(save, was + THING, 252);
            best = 0; prev = was; next = now;
            for (r = 0; r < 128 && !best; ++r) {
                memcpy(things, save, 252); memcpy(mem, undo, 65536);
                bart.x = w(was + BART + 13); chance = r; asked = 0; text = was[VARS] ? 1 : 0; new_touch = 0x80;
                one_pass();
                for (i = 0; i < THINGS; ++i)        /* the drawing puts the width there */
                    things[i].flags = (things[i].flags & 0xFC) | (now[THING + 28 * i] & 3);
                best = !memcmp(things, now + THING, 252);
                if (!asked) break;
            }
            for (i = 0; i < THINGS; ++i) live += save[i].flags >> 7;
            if (best) ++same;
            else if (++bad <= 14) {
                for (i = 0; i < THINGS; ++i)
                    if (memcmp(&things[i], now + THING + 28 * i, 28)) {
                        unsigned char *p = (unsigned char *)&things[i], *q = now + THING + 28 * i;
                        printf("pass %d thing %d kind %02x script %04x flags %02x:", pass, i, save[i].kind, save[i].script, save[i].flags);
                        for (k = 0; k < 28; ++k) if (p[k] != q[k]) printf(" +%02X %02x/%02x", k, p[k], q[k]);
                        puts("");
                    }
            }
        }
        ++pass;
    }
    for (i = 0; i < 65536; ++i) if (own[i]) printf("touch of the level: %04x looked at %d times\n", i, own[i]);
    for (i = 0; i < 65536; ++i) if (unknown[i]) printf("not known: %04x, %d times\n", i, unknown[i]);
    printf("%d passes the same, %d different, %d things moved, windows wrong %d\n", same, bad, live, edges);
    return bad != 0;
}

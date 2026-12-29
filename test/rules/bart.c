/* Steps the rules of Bart beside a trace of the original, pass by pass.
 * usage: bart TRACE START     (test/rules/README.md has their layout) */
#include <stdio.h>
#include "../../src/rules/rules.h"
#define LEVELS_TABLE
#include "../../src/rules/touch.h"
#include "../../src/rules/levels.h"

uint8_t level = 1;
uint8_t orig_byte(uint16_t a) { (void)a; return 0; }
void shut(void) { (void)touch_1; (void)touch_2; (void)touch_3; (void)touch_4; (void)touch_5; (void)own_1; (void)own_2; (void)own_3; (void)own_4; (void)own_5; }

#define ROW 428
enum { SYS = 2, BART = 39, KEYS = 375, HOLD = 377, AIR = 376, VARS = 378, WIN = 416 };
static unsigned char row[2][ROW], mem[65536];
static unsigned w(const unsigned char *p) { return p[0] | p[1] << 8; }

int main(int n, char **v)
{
    FILE *t = fopen(v[1], "rb"), *m = fopen(v[2], "rb");
    int pass = 0, same = 0, bad = 0, i, was = 0;
    if (n < 3 || !t || !m || fread(mem, 1, 65536, m) != 65536) return puts("no trace"), 2;
    at = levels[0];
    while (fread(row[pass & 1], 1, ROW, t) == ROW) {
        unsigned char *r = row[pass & 1], *o = row[~pass & 1], *b = r + BART, *p = o + BART;
        if (was && b[0] & 128 && p[0] & 128) {
            /* the state of the last pass, then one pass of the rules */
            bart.x = w(p + 13); bart.x_part = p[12]; bart.y = p[19]; bart.y_part = p[18];
            bart.v = w(p + 16); bart.gravity = p[15]; bart.hold = o[HOLD]; bart.in_air = o[AIR];
            bart.held = r[VARS + 0xAD9E - 0xAD8A];
            bart.run = o[VARS + 0xAD9F - 0xAD8A]; bart.slide = w(p + 10);
            bart.least = w(o + VARS + 0xADA0 - 0xAD8A); bart.most = w(o + VARS + 0xADA2 - 0xAD8A);
            camera = w(o + SYS + 0xADB7 - 0xADB0); screen = camera != 0; keys = r[KEYS]; turn = 0;
            bart_jump();
            bart_floors((floor_t *)(mem + w(o + WIN)), (floor_t *)(mem + w(o + WIN + 2)));
            bart_move();
            i = bart.x == w(b + 13) && bart.y == b[19] && bart.y_part == b[18] && (bart.v & 65535) == (int)w(b + 16)
                && bart.hold == r[HOLD] && bart.in_air == r[AIR] && camera == w(r + SYS + 7);
            if (i) ++same;
            else if (++bad <= 25)
                printf("pass %d keys %02x: x %x/%x y %02x.%02x/%02x.%02x v %04x/%04x hold %02x/%02x air %02x/%02x cam %x/%x\n", pass, keys,
                    bart.x, w(b + 13), bart.y, bart.y_part, b[19], b[18], bart.v & 65535, w(b + 16), bart.hold, r[HOLD], bart.in_air, r[AIR], camera, w(r + SYS + 7));
        }
        was = 1; ++pass;
    }
    printf("%d passes the same, %d different\n", same, bad);
    return bad != 0;
}

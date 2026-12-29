#!/usr/bin/env python3
"""Colours for the figures of all levels.

It reads the original's pictures from the player's files, paints them by regions with
the rules below, and writes data/figures.bin: for each level a table of the pictures and
the difference between ours and the original's, 4 bits a pixel. Nothing of the original
is in this program or in what it writes: without the file the difference is noise.

A picture has black and white under a mask. What touches the outside is the outline and
gets black. A large black area inside is a fill, a small one is an eye or a mouth and
stays black. White is the light side of the region. The regions are rows from the top.
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig      # noqa: E402

CLEAR, BLACK, WHITE, YELLOW, GOLD, ORANGE, RED, BLUE, NAVY, SKIN, TAN, BROWN, GREEN, FOREST, GREY, PURPLE = range(16)
PALETTE = [0xE3, 0x00, 0xFF, 0xFC, 0xF4, 0xEC, 0xC4, 0x37, 0x0A, 0xFA, 0xD1, 0x84, 0x58, 0x2C, 0xB6, 0x8B]

LIGHT = {YELLOW: YELLOW, GOLD: YELLOW, ORANGE: ORANGE, RED: ORANGE, BLUE: BLUE, NAVY: BLUE, SKIN: SKIN, TAN: SKIN,
         BROWN: TAN, GREEN: GREEN, FOREST: GREEN, GREY: WHITE, PURPLE: PURPLE, BLACK: GREY, WHITE: WHITE}
SMALL = 7               # a black area of fewer pixels is a mark, not a fill

BART_TOP = [(13, YELLOW, GOLD), (16, ORANGE, RED)]
BART_LEGS = [(6, ORANGE, RED), (10, BLUE, NAVY), (12, YELLOW, GOLD), (15, WHITE, GREY)]
CLOTHES = [(GREEN, NAVY), (RED, BLUE), (BLUE, BROWN), (PURPLE, FOREST), (ORANGE, NAVY), (GREY, RED)]
HAIR = [BROWN, GOLD, RED, BLACK, GREY]

# Frame tables: the address, for each level, is in src/rules/levels.h. Regions of single
# pictures by level and number: rows from the top, light colour, fill.
LOOK = {
    1: {2: [(99, PURPLE, PURPLE)], 3: [(99, PURPLE, PURPLE)], 10: [(99, RED, RED)], 11: [(99, RED, RED)],
        12: [(99, RED, RED)], 13: [(99, RED, RED)], 14: [(99, PURPLE, PURPLE)], 15: [(99, PURPLE, PURPLE)],
        16: [(99, PURPLE, PURPLE)], 17: [(99, PURPLE, PURPLE)], 18: [(99, PURPLE, PURPLE)], 19: [(99, PURPLE, PURPLE)],
        20: [(99, PURPLE, PURPLE)], 21: [(99, PURPLE, PURPLE)], 22: [(99, PURPLE, PURPLE)],
        35: [(99, GREY, RED)], 40: [(99, GREY, GREY)], 36: [(99, TAN, BROWN)], 37: [(99, TAN, BROWN)],
        38: [(99, TAN, BROWN)], 39: [(99, TAN, BROWN)], 86: [(99, ORANGE, YELLOW)],
        81: 'boss', 82: 'boss', 83: 'boss', 84: 'boss', 87: 'alien', 88: 'alien', 89: 'alien', 90: 'alien',
        79: [(99, YELLOW, YELLOW)], 80: [(99, YELLOW, YELLOW)], 5: [(99, WHITE, RED)]},
    2: dict([(n, [(99, WHITE, RED)]) for n in range(11, 19)] + [(n, [(99, RED, RED)]) for n in range(80, 84)] +
            [(n, [(99, PURPLE, PURPLE)]) for n in (77, 78, 101, 102, 103, 104)] + [(n, [(99, WHITE, RED)]) for n in range(2, 10)] +
            [(n, [(99, TAN, BROWN)]) for n in range(105, 110)] + [(n, [(12, BLUE, NAVY), (24, BLUE, NAVY), (99, SKIN, TAN)]) for n in range(110, 114)] +
            [(n, [(99, GREEN, FOREST)]) for n in range(114, 124)] + [(10, [(99, YELLOW, GOLD)]), (79, [(99, WHITE, BLUE)])]),
    3: dict([(n, [(99, RED, RED)]) for n in (11, 12, 13, 14)] + [(n, [(99, ORANGE, RED)]) for n in (15, 21, 22, 23, 24, 25, 26, 27, 28)] +
            [(n, [(99, TAN, BROWN)]) for n in (16, 17, 18, 19, 29)] + [(n, 'alien') for n in (56, 57, 58, 59)] +
            [(n, [(99, SKIN, TAN)]) for n in (20, 45, 46, 47, 48)]),
    4: dict([(n, [(99, RED, RED)]) for n in (26, 27, 28, 29)] + [(n, [(99, PURPLE, PURPLE)]) for n in (2, 3)] +
            [(4, [(99, WHITE, RED)]), (62, [(99, BLUE, NAVY)]), (6, [(99, TAN, BROWN)]), (21, [(99, ORANGE, BROWN)])] +
            [(n, [(99, GREEN, FOREST)]) for n in list(range(34, 42)) + list(range(46, 54)) + [17]] +
            [(n, [(99, YELLOW, GOLD)]) for n in list(range(54, 58)) + list(range(65, 73))] +
            [(n, [(99, SKIN, TAN)]) for n in (23, 25)]),
    5: dict([(n, [(99, RED, RED)]) for n in (4, 5, 6, 7)] + [(n, [(99, PURPLE, PURPLE)]) for n in (2, 3)] +
            [(n, [(99, YELLOW, GOLD)]) for n in (8, 9, 10, 12, 13, 15)] + [(11, [(99, WHITE, GREY)])]),
}
NAMED = {
    'boss': [(9, GOLD, GOLD), (16, SKIN, TAN), (26, BLUE, NAVY), (31, RED, RED), (35, SKIN, TAN), (99, WHITE, GREY)],
    'alien': [(99, GREEN, FOREST)],
}


def rows_of(data, at, high, wide):
    """[[pixel]] with 0 clear, 1 black, 2 white, as the game's own step makes them."""
    out = []
    for _ in range(high):
        row = []
        for _ in range(wide):
            mask, bits = data[at & 65535], data[(at + 1) & 65535]
            at += 2
            row += [0 if mask >> i & 1 else 2 if bits >> i & 1 else 1 for i in range(7, -1, -1)]
        out.append(row)
    return out


def paint(p, regions, joins=''):
    """joins: 'low' or 'top', the edge where another piece of the same figure goes on."""
    high, wide = len(p), len(p[0])
    rows = ([p[0]] if joins == 'top' else [[0] * wide]) + p + ([p[-1]] if joins == 'low' else [[0] * wide])
    at = lambda y, x: rows[y + 1][x] if -1 <= y <= high and 0 <= x < wide else 0
    near = ((0, 1), (0, -1), (1, 0), (-1, 0))
    area = {}
    for y in range(high):               # the black areas
        for x in range(wide):
            if p[y][x] != 1 or (y, x) in area:
                continue
            todo, seen = [(y, x)], {(y, x)}
            while todo:
                a, b = todo.pop()
                for dy, dx in near:
                    q = a + dy, b + dx
                    if q not in seen and 0 <= q[0] < high and at(*q) == 1:
                        seen.add(q)
                        todo.append(q)
            inside = [q for q in seen if all(at(q[0] + dy, q[1] + dx) for dy, dx in near)]
            for q in seen:
                area[q] = len(inside)
    out = []
    for y in range(high):
        light, fill = next(r[1:] for r in regions if y < r[0])
        row = []
        for x in range(wide):
            v = p[y][x]
            if v and high > 8 and not all(at(y + dy, x + dx) for dy, dx in near):
                v = BLACK
            elif v == 2:
                v = light
            elif v == 1:
                v = fill if area[y, x] >= SMALL else BLACK
            row.append(v)
        out.append(row)
    return out


def regions_for(level, n, high):
    look = LOOK.get(level, {}).get(n)
    if isinstance(look, str):
        look = NAMED[look]
    if look:
        return look
    if high >= 30:                      # somebody who walks: hair, face, coat, trousers, shoes
        coat, legs = CLOTHES[(n // 4 + level) % len(CLOTHES)]
        hair = HAIR[(n // 4) % len(HAIR)]
        k = high / 43
        return [(int(4 * k), LIGHT[hair], hair), (int(11 * k), SKIN, TAN), (int(24 * k), LIGHT[coat], coat),
                (int(39 * k), LIGHT[legs], legs), (99, WHITE, BROWN)]
    return [(99, WHITE, GREY)]


def pictures(level):
    """[(address, height, width in bytes, regions)] of a level, each address once."""
    import re
    rows = re.findall(r'\{ (0x\w+(?:, 0x\w+)+), \d+(?:, \w+)+ \}', open(os.path.join(ROOT, 'src', 'rules', 'levels.h')).read())
    v = [int(x, 16) for x in rows[level - 1].split(', ')]
    frames, bart = v[6], v[7]
    mem, bank = orig.memory(level)
    data = bytes(mem[:0xC000]) + bank[7]
    word = lambda a: data[a] | data[a + 1] << 8
    out = {}
    for lists, n, high, look in ((0x00, 24, 16, BART_TOP), (0x30, 48, 15, BART_LEGS)):
        for i in range(n):
            out.setdefault(word(bart + lists + 2 * i), (high, 3, look, 'bart'))
    for n in range(2, 255):
        a, size = word(frames + 3 * n), data[frames + 3 * n + 2]
        high, wide = size >> 2, (size & 3) + 1
        if frames + 3 * n + 3 > frames + 0x200 or high == 0 or a < 0x5B00:
            continue
        # a pointer that is none: hardly any clear pixel, or a mask over set bits
        p = [data[(a + i) & 65535] for i in range(2 * high * wide)]
        if a + len(p) > 65536 or sum(m & b != 0 for m, b in zip(p[::2], p[1::2])) > 2:
            continue
        out.setdefault(a, (high, wide, regions_for(level, n, high), n))
    return data, [(a,) + out[a] for a in sorted(out)]


PAGES = [62, 66, 72, 76, 80]            # the first page of each level: banks 31, 33, 36, 38, 40


def main():
    os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
    for level in range(1, 6):
        data, pics = pictures(level)
        start = 4 * (len(pics) + 1)
        table, body = b'', b''
        for a, high, wide, look, _n in pics:
            p = rows_of(data, a, high, wide)
            q = paint(p, look, 'low' if look is BART_TOP else 'top' if look is BART_LEGS else '')
            table += struct.pack('<HH', a, (start + len(body)) // 4)
            for old, new in zip(p, q):
                body += bytes((old[i] ^ new[i]) << 4 | old[i + 1] ^ new[i + 1] for i in range(0, len(old), 2))
        blob = table + struct.pack('<HH', 0xFFFF, 0) + body
        end = (PAGES + [84])[level] * 8192
        assert PAGES[level - 1] * 8192 + len(blob) <= end, level
        for i in range(0, len(blob), 16384):
            with open(os.path.join(ROOT, 'data', 'figures%d%s.bin' % (level, 'abc'[i // 16384])), 'wb') as f:
                f.write(blob[i:i + 16384])
        print('level', level, len(pics), 'pictures,', len(blob), 'bytes')
    with open(os.path.join(ROOT, 'src', 'view', 'figures.h'), 'w') as f:
        f.write("""/* Written by tools/art/figures.py. */
#ifndef FIGURES_H
#define FIGURES_H

/* The first page of the figures of each level. There: the address of each picture of
 * the original and the place of its colours / 4, then the colours. */
static const uint8_t figure_pages_room[5] = { %s };
BANK_TABLE(uint8_t, figure_pages);

/* The colours of the sprites. */
static const uint8_t figure_colours_room[16] = { %s };
BANK_TABLE(uint8_t, figure_colours);

#endif
""" % (', '.join(map(str, PAGES)), ', '.join('0x%02X' % c for c in PALETTE)))


if __name__ == '__main__':
    main()

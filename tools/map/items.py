#!/usr/bin/env python3
"""Writes tools/map/map.json: where each part of the original is in the two disk files.

An item has an id, a kind, its pieces ([side, offset, length] in the file of that
side), its address when the game runs, and who reads it. check.py checks the list.
"""
import json
import os
import re

import level as background
import orig
import scripts

HERE = os.path.dirname(os.path.abspath(__file__))
ITEMS = []
# file of a level: where it is in the memory of the game, first and last + 1
AREA = {'1': (0x5B15, 0x8520), '2': (0x8520, 0xC000), '4': (0xC000, 0x10000)}


def add(id_, kind, side, name, start, length, address, used_by, bank=None):
    pieces = [[side, o, n] for o, n in orig.file_place(side, name, start, length)]
    item = {'id': id_, 'kind': kind, 'pieces': pieces, 'address': '0x%04X' % address, 'used_by': used_by}
    if bank is not None:
        item['bank'] = bank
    ITEMS.append(item)


def rows():
    """The rows of src/rules/levels.h as numbers."""
    with open(os.path.join(orig.ROOT, 'src', 'rules', 'levels.h')) as f:
        text = re.search(r'levels_room\[5\] = \{\n(.*?)\n\};', f.read(), re.S).group(1)
    return [[int(v, 0) for v in re.findall(r'0x[0-9A-F]+|\d+', r)] for r in text.split('\n')]


def of_level(n, row):
    side, lv = 1 if n < 3 else 2, scripts.Level(n)
    kinds, actions, boxes, things, floors, checks, _frames, bart, font, cells, names = row[:11]
    letters = row[-1]
    sizes = {k: len(orig.file(side, str(n) + k)) for k in '123456'}

    def put(what, kind, at, length, used_by):
        k = next(k for k, (a, b) in AREA.items() if a <= at < b)
        add('level%d/%s' % (n, what), kind, side, str(n) + k, at - AREA[k][0], length, at, used_by, 3 if k == '4' else None)

    used = 0
    while 0xC000 <= lv.word(kinds + 2 * used) < 0xF000 and used < 128:
        used += 1
    put('kinds', 'table', kinds, 2 * used, 'the things: the script of each kind')
    put('touch', 'table', actions, boxes - actions, 'touch: the code of each action')
    put('boxes', 'table', boxes, 6 * used, 'touch: action, box and next kind of each kind')
    at = things
    while lv.word(at) < 0x7FFF:
        at += 10
    put('list', 'list', things, at + 2 - things, 'the things: place, kind and flags, sorted by x')
    if floors:
        at = floors
        while lv.mem[at] < 0x60:
            at += 6
        put('floors', 'list', floors, at + 1 - floors, 'Bart: where a floor stops him')
    at = checks
    while lv.word(at) < 0x7FFF:
        at += 2
    put('checkpoints', 'list', checks, at + 2 - checks, 'Bart: where he starts again')
    put('bart', 'table', bart, 0x30, 'Bart: his upper frames')
    put('font', 'font', font, 5 * 43, 'the panel and the texts: 8 x 5 pixels, from code 0x30')
    put('names', 'table', names, 2, 'the menu: the texts of the objects')
    if letters:
        length = 0
        while 0x41 <= lv.mem[letters + length] <= 0x5A:
            length += 1
        put('helper', 'text', letters, length, 'the panel: the name of who helps Bart')
    most, two = 0, {}
    for k, bank in (('5', 4), ('6', 6)):
        columns, end = background.columns(orig.file(side, str(n) + k))
        two[k] = len(columns)
        most = max([most] + [max(c) for c in columns])
        add('level%d/map%s' % (n, k), 'map', side, str(n) + k, 0, end, 0xC000, 'the background: %d columns of 20 cells' % len(columns), bank)
    put('cells', 'cells', cells, 9 * (most + 1), 'the background: 8 lines and the colours of each cell')
    add('level%d/pictures' % n, 'pictures', side, str(n) + '3', 0, sizes['3'], 0xDB00, 'the things: masks and pixels', 7)


def main():
    add('boot/resident', 'code', 1, 'BOOT', 0x0E, 0x38D, 0x8190, 'the loader of the levels')
    add('loading/screen', 'screen', 1, '0', 0, 6912, 0x4000, 'the start')
    add('sound', 'sound', 1, '7', 0, len(orig.file(1, '7')), 0xC000, 'the interrupt: code, tunes and effects', 1)
    for n, row in enumerate(rows(), 1):
        of_level(n, row)
    with open(os.path.join(HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in ITEMS) + '\n]\n')
    print(len(ITEMS), 'items')


if __name__ == '__main__':
    main()

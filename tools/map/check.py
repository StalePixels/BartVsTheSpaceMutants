#!/usr/bin/env python3
"""Checks map.json against the player's two disk files, and decodes what it names.

It stops when an item is outside its file, when two items have the same byte, when a
script has an action that nobody knows, when a thing of a list has no script, or when
a column of a background is not whole. Then it says how much of each file of the game
is in no item: that is the code, and tables that the code has to itself.
"""
import json
import os
import re
import sys

import actions
import level as background
import orig
import scripts

HERE = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(HERE, 'map.json')) as f:
    ITEMS = json.load(f)
DISKS = {1: orig.data(1), 2: orig.data(2)}


def fail(*text):
    sys.exit('check.py: ' + ' '.join(str(t) for t in text))


def data(id_):
    item = next(i for i in ITEMS if i['id'] == id_)
    return b''.join(DISKS[s][o:o + n] for s, o, n in item['pieces'])


def owners():
    owner = {}
    for i in ITEMS:
        for side, offset, length in i['pieces']:
            if offset < 0 or offset + length > len(DISKS[side]):
                fail(i['id'], 'is outside the file')
            for at in range(offset, offset + length):
                if (side, at) in owner:
                    fail(i['id'], 'and', owner[side, at], 'have the same byte: side', side, hex(at))
                owner[side, at] = i['id']
    return owner


def of_level(n):
    lv = scripts.Level(n)
    kinds = len(data('level%d/kinds' % n)) // 2
    known = actions.uses(lv)
    for a, name in known.items():
        if name is None:
            fail('level', n, 'has an action that is not known:', hex(a))
    things = data('level%d/list' % n)
    x = late = 0
    for at in range(0, len(things) - 2, 10):
        now, kind = things[at] | things[at + 1] << 8, things[at + 6]
        late += now < x
        if kind & 1 or kind // 2 >= kinds:
            fail('level', n, 'has a thing of kind', hex(kind), 'that has no script')
        x = now
    columns = 0
    for k in '56':
        d = data('level%d/map%s' % (n, k))
        got, end = background.columns(d + b'\xff\xff\xff\xff')
        if end < len(d):
            fail('level', n, 'has a map that ends too early: file', k)
        columns += len(got)
    print('level %d: %d things, %d kinds, %d actions, %d columns; %d things are not in the order of x' % (
        n, len(things) // 10, kinds, len(known), columns, late))


def main():
    owner = owners()
    for n in range(1, 6):
        of_level(n)
    for side in (1, 2):
        for name in orig.files(side):
            if not re.match(r'\d+$|BOOT$', name):
                continue
            size = len(orig.file(side, name))
            free = sum(length for o, length in orig.file_place(side, name, 0, size)) - \
                sum((side, at) in owner for o, length in orig.file_place(side, name, 0, size) for at in range(o, o + length))
            print('side %d, file %s: %d bytes, %d in no item' % (side, name, size, free))


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Writes src/rules/actions.h: the actions of the scripts, with the address of
each one in each level. An action is known by its code (scripts.py), so the
addresses are found in the player's file and not typed."""
import os
import re
import sys

import orig
import scripts

NAMES = [   # name, start or part of the code with the addresses out
    ('SPEED_Y', r'pop de; ld \(ix\+16\),e; ld \(ix\+17\),d; ld \(ix\+18\),e'),
    ('GOTO', r'ld sp,hl; pop hl; ld sp,hl; jp @$'),
    ('SPEED_X', r'pop de; ld \(ix\+10\),e; ld \(ix\+11\),d; ld \(ix\+12\),\$00'),
    ('ADD_Y', r'pop de; dec sp; ld \(ix\+15\),e'),
    ('AT_Y', r'^ex de,hl; ld sp,hl; pop de; dec sp; ld \(ix\+19\),e; j'),
    ('ADD_X', r'pop de; ld \(ix\+9\),e; jp'),
    ('OWN', r'ld sp,hl; pop hl; jp \(hl\)$'),
    ('ONE_S', r'ld \(ix\+24\),\$01; ld \(ix\+21\),\$01; ld \(ix\+23\),\$00; ld a,\(ix\+1\)'),
    ('ONE', r'ld \(ix\+24\),\$01; ld \(ix\+21\),\$01; ld \(ix\+23\),\$00; jp'),
    ('FRAMES_X', r'ld \(ix\+26\),d; pop de; dec sp; ld a,\(ix\+1\); and \$f8; or e'),
    ('STILL', r'ld \(ix\+26\),d; ld \(ix\+24\),\$00; ld \(ix\+21\),\$00; ld \(ix\+23\),\$00; ld a,\(ix\+1\)'),
    ('FRAMES', r'ld \(ix\+26\),d; pop de; ld \(ix\+24\),d; ld \(ix\+21\),e; ld \(ix\+22\),e'),
    ('PAINT_NEG', r'ld a,d; ld \(@\),a; pop de; ld a,\(@\); neg'),
    ('PAINT_HIT', r'ld a,d; ld \(@\),a; pop de; ld \(@\),de; ld a,\(ix\+27\); and \$03; jp z'),
    ('PAINT', r'ld a,d; ld \(@\),a; pop de; ld \(@\),de; jp @'),
    ('TOUCH', r'^ex de,hl; ld sp,hl; set 7,\(ix\+27\)'),
    ('NO_TOUCH', r'^ex de,hl; ld sp,hl; res 7,\(ix\+27\)'),
    ('WAIT_Y', r'ld h,\(ix\+19\); ld l,\(ix\+20\); and a; sbc hl,de; jp nc'),
    ('FORGET', r'ld \(hl\),\$00; ld \(ix\+3\),\$00; ld \(ix\+4\),\$00'),
    ('GO', r'^ex de,hl; ld sp,hl; ld \(ix\+0\),\$00; jp'),
    ('SHOW', r'^ex de,hl; ld sp,hl; res 3,\(ix\+0\)'),
    ('HIDE', r'^ex de,hl; ld sp,hl; set 3,\(ix\+0\)'),
    ('HIT', r'ld a,\(ix\+27\); and \$03; sub \$01'),
    ('TWO_HITS', r'ld a,\(ix\+27\); and \$80; or \$02'),
    ('LEFT_OF', r'ld l,\(ix\+13\); ld h,\(ix\+14\); ld de,\(@\); and a; sbc hl,de; pop hl; jp c'),
    ('NEW_TOUCH', r'^ld a,\$80; ld \(@\),a; ex de,hl; ld sp,hl; ld iy,@'),
    ('NEW_NONE', r'^xor a; ld \(@\),a; j[rp] @$'),
    ('NEW', r'^ex de,hl; ld sp,hl; ld iy,@; ld de,@; ld a,\$0[89]; bit 7,\(iy\+0\)'),
    ('STOP', r'xor a; ld \(ix\+10\),a; ld \(ix\+11\),a; ld \(ix\+9\),a'),
    ('LOOK_LEFT', r'^ex de,hl; ld sp,hl; set 2,\(ix\+0\)'),
    ('LOOK_RIGHT', r'^ex de,hl; ld sp,hl; res 2,\(ix\+0\)'),
    ('BECOME', r'pop de; dec sp; ld \(ix\+2\),e; ld h,\(ix\+4\)'),
    ('CHANGE', r'pop de; ld a,e; ld \(hl\),a; inc hl; inc hl'),
    ('NEW_LINK', r'^never$'),
    ('BOUNCE', r'ld \(ix\+16\),\$00; ld a,\(ix\+1\); add a,\$08'),
    ('TEXT_NOW', r'^ex de,hl; ld sp,hl; jp @$'),
    ('TEXT', r'ld a,\(@\); and a; j[rp] z,@; pop de; pop de; pop de; jp'),
]


def uses(lv):
    """Every address of an action that a script of this level can reach."""
    found, todo, done = {}, [], set()
    n = 0
    while n < 90 and 0xC300 <= lv.word(lv.kinds + 2 * n) < 0xEF00:
        todo.append(lv.word(lv.kinds + 2 * n))
        n += 1
    while todo:
        a = todo.pop()
        for _ in range(300):
            if a in done:
                break
            done.add(a)
            w = lv.word(a)
            if not w:
                a += 3
                continue
            if not 0xC000 <= w < 0xF000:
                break
            name = name_of(lv, w)
            if name is None:
                break
            found[w] = name
            if name in ('GOTO', 'LEFT_OF'):
                todo.append(lv.word(a + 2))
            if name in ('GOTO', 'GO', 'CHANGE', 'OWN'):
                break
            a += 2 + ARGS[name]
    return found


ARGS = dict(GOTO=2, OWN=2, SPEED_Y=2, SPEED_X=2, ADD_Y=1, AT_Y=1, ADD_X=2, ONE_S=2, ONE=2, FRAMES_X=3, STILL=2, FRAMES=4,
            PAINT=6, PAINT_HIT=6, PAINT_NEG=6, WAIT_Y=2, LEFT_OF=2, NEW=5, NEW_TOUCH=5, NEW_NONE=5, NEW_LINK=5, BECOME=1, CHANGE=2, TEXT=6, TEXT_NOW=6)
for _n, _ in NAMES:
    ARGS.setdefault(_n, 0)


def name_of(lv, a):
    code = lv.code(a)
    for name, pattern in NAMES:
        if re.search(pattern, code):
            if name == 'NEW' and links(lv, a):
                name = 'NEW_LINK'
            return name
    return None


def links(lv, a):
    """Whether an action that makes a thing keeps its number: LD (address),IY where it
    found a place."""
    for _ in range(12):
        n, text, target, kind, ref = lv.dis.decode(a)
        if kind == 'cond' and text.startswith('j') and ' z,' in text:
            return lv.dis.decode(target)[1].endswith(',iy')
        a += n
    return False


def places(lv, a):
    """How many places such an action looks at."""
    m = re.search(rb'\x3e([\x08\x09])\xfd\xcb\x00\x7e', lv.mem[a:a + 40], re.S)
    return m.group(1)[0] if m else 0


def main():
    out = ['/* Written by tools/map/actions.py. The addresses of the actions in each level. */',
           '#ifndef ACTIONS_H', '#define ACTIONS_H', '', 'enum {', '    ACT_NONE,']
    out += ['    ACT_%s,' % n for n, _ in NAMES] + ['};', '']
    tables = []
    for n in range(1, 6):
        lv = scripts.Level(n)
        # every place in the bank with the code of an action, used or not yet seen
        known = uses(lv)
        for a in range(0xCF00, 0xE300):
            if lv.mem[a:a + 2] == b'\xeb\xf9' and a not in known and name_of(lv, a):
                known[a] = name_of(lv, a)
        tables.append(known)
        out.append('#define KINDS_%d 0x%04X' % (n, lv.kinds))
        print('level', n, len(known), 'addresses,', len(set(known.values())), 'actions')
    out += ['', 'typedef struct { uint16_t at; uint8_t action, places; } action_t;', '', '#ifdef ACTIONS_TABLE']
    for n, known in enumerate(tables, 1):
        out.append('static const action_t actions_%d[] = {' % n)
        lv = scripts.Level(n)
        out += ['    { 0x%04X, ACT_%s, %d },' % (a, known[a], places(lv, a) if known[a].startswith('NEW') else 0) for a in sorted(known)]
        out.append('    { 0, 0, 0 }\n};')
    out += ['#endif', '', '#endif', '']
    with open(os.path.join(orig.ROOT, 'src', 'rules', 'actions.h'), 'w') as f:
        f.write('\n'.join(out))


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Writes src/rules/levels.h: what differs from level to level, as addresses in the
player's file. Each one is found by the code around it, never typed."""
import os
import re

import level as background
import orig
import scripts

W = '(..)'


def pattern(h):
    return re.compile(b''.join(b'(..)' if t == 'W' else b'.' if t == '?' else re.escape(bytes.fromhex(t))
                               for t in h.split()), re.S)


FIND = {        # name: (code, which of its words)
    'bart': ('21 W e6 07 c2', 0),                       # the first of Bart's lists of pictures
    'font': ('21 W 09 7e 12 23 14', 0),
    'touch_boxes': ('11 W 19 e5 fd e1 5e 16 00 21 W 19', 0),
    'touch_actions': ('11 W 19 e5 fd e1 5e 16 00 21 W 19', 1),
    'list_at': ('dd 2a W fd 2a W 21 W 06 09', 0),       # where the program keeps its place in the list
    'floors_at': ('fd 2a W ed 5b W d9 dd 21', 0),       # and in the floors
    'checkpoints': ('fd 21 W fd 5e 00 fd 56 01 2a W a7 ed 52', 0),
    'names': ('21 W 87 5f 16 00 19 5e 23 56 ed 53', 0),     # of the objects
    'hint': ('21 W 22 ? ? 21 a0 10 22', 0),             # what to do in this level
    'done': ('21 W 22 ? ? 21 a0 12 22', 0),             # when all goals are done
    'frames': ('fd 36 19 ? fd 36 1a ?', None),
}

TOUCH = [       # the common actions of touch, by their code
    ('NOTHING', r'^ret'),
    ('HURTS_MOVING', r'^ld a,\(ix\+10\); or \(ix\+11\)'),
    ('HURTS', r'^call @; ld a,\(iy\+5\); and a; jp nz,@; ld a,\(@\); and a; ret nz; ld a,\$64'),
    ('SPRAY', r'^call @; ld a,\(@\); and \$03; ret nz; ld a,\(ix\+1\); and \$78'),
    ('JUMP_ON', r'^call @; ld a,\(@\); and a; (ret z|jp z,@); push iy; ld iy,@; bit 7,\(iy\+17\)'),
    ('CHANGES', r'^call @; jp @$'),
    ('WALL', r'^call @; ld l,\(ix\+13\); ld h,\(ix\+14\); ld de,\(@\); and a; sbc hl,de; ret z'),
    ('TAKE', r'^call @; ld \(ix\+0\),\$00; ld e,\(iy\+5\)'),
    ('POPS_OUT', r'^call @; res 3,\(ix\+0\); ld hl,@; push hl; call @; ld a,\(ix\+1\)'),
    ('GOAL_TAKE', r'^call @; ld \(ix\+0\),\$00; ld hl,@; ld \(@\),hl; ld a,\$ff; ld \(@\),a; ld a,\(@\); sub \$01'),
    ('POINTS', r'^call @; ld \(ix\+0\),\$00; ld hl,@; ld \(@\),hl; ld a,\$ff; ld \(@\),a; jp'),
    ('GOAL_SHOT', r'^ld hl,@; push hl; call @; pop hl; jp'),
    ('STOMPS', r'^ld a,\(@\); bit 7,a; ret nz; call @; ld a,\(@\); and a; ret z; ld a,\(ix\+1\); srl a'),
    ('SHOT_GOES', r'^call @; res 7,\(ix\+0\); ret'),
    ('PUSHES', r'^call @; ld a,\$ff; ld \(@\),a; ld a,\(@\); and \$01; ret nz'),
    ('SHOWS', r'^call @; res 3,\(ix\+0\); j[rp] @'),
    ('SHOWS_UP', r'^call @; ld a,\(@\); bit 7,a; ret z; res 3,\(ix\+0\); j[rp] @'),
    ('SHOT', r'^call @; xor a; ld \(@\),a; jp @'),
]


OWN = [         # own code that several levels have, by its start
    ('SOUND', r'^dec sp; pop af; ld \(@\),a; jp'),
    ('LIMITS', r'^pop hl; ld \(@\),hl; pop hl; ld \(@\),hl; jp'),
    ('QUAKE', r'^ld a,\$40; ld \(@\),a; jp'),
    ('MAYBE_4', r'^ld a,r; and \$03; jp z,@; ld \(@\),sp; ld hl,@; ld de,@; add hl,de; ld sp,hl'),
    ('MAYBE_2', r'^ld a,r; and \$01; jp z,@; ld \(@\),sp; ld hl,@; ld de,@; add hl,de; ld sp,hl'),
    ('TOWARDS', r'^ld hl,\(@\); ld e,\(ix\+13\); ld d,\(ix\+14\); and a; sbc hl,de; j[rp] c,@'),
    ('SPECS_4', r'^ld a,r; and \$03; jp nz,@; set 4,\(ix\+0\)'),
    ('SPECS_2', r'^ld a,r; and \$01; jp z,@; set 4,\(ix\+0\)'),
    ('STAYS', r'^set 6,\(ix\+0\); jp'),
    ('LEAVES', r'^ld l,\(ix\+3\); ld h,\(ix\+4\); ld de,@; add hl,de; res 5,\(hl\)'),
    ('END', r'^ld a,\$0[46]; ld \(@\),a; jp'),
    ('GUARD', r'^ld \(@\),ix; jp'),
]


def whole(lv, a, most=40):
    out = []
    for _ in range(most):
        n, text, target, kind, ref = lv.dis.decode(a)
        out.append(re.sub(r'\$[0-9a-f]{4}', '@', text))
        a += n
        if kind in ('jump', 'stop') or text == 'ret':
            break
    return '; '.join(out)


def own_code(lv):
    """{address: bytes of arguments} of the code that only this level has."""
    out, m = {}, lv.mem
    for a in range(0xC000, 0xF000):
        if m[a:a + 4] != b'\xeb\xf9\xe1\xe9':
            continue
        word, p = bytes((a & 255, a >> 8)), 0xC000
        while True:
            p = m.find(word, p, 0xF000)
            if p < 0:
                break
            to = lv.word(p + 2)
            if 0xC000 <= to < 0xF000:
                n, pc = 0, to
                for _ in range(30):
                    k, text, _t, kind, _r = lv.dis.decode(pc)
                    n += {'pop hl': 2, 'pop de': 2, 'dec sp': -1, 'pop af': 2}.get(text, 0)
                    pc += k
                    if kind in ('jump', 'stop'):
                        break
                out[to] = n
            p += 1
    return out


def touch_of_new(full, n):
    m = re.search(rb'\xfd\x36\x1b(.)', full[0xD000:0xE400], re.S)
    if m is None:
        return 2
    # an instruction elsewhere that changes the value: it is that of the last one
    at = 0xD000 + m.start(1)
    return 1 if bytes((0x32, at & 255, at >> 8)) in full else m.group(1)[0]


def towards_of(lv):
    for a in own_code(lv):
        if re.search(dict(OWN)['TOWARDS'], whole(lv, a)):
            return lv.word(lv.mem.index(b'\x16\x00\x21', a) + 3)
    return 0


def letters_of(full):
    """The name that the aliens' letters make: LD HL,name; ADD HL,BC; LDI."""
    for m in re.finditer(rb'\x21(..)\x09\xed\xa0', full, re.S):
        at = m.group(1)[0] | m.group(1)[1] << 8
        if re.match(rb'[A-Z]{4}', full[at:at + 4]):
            return at
    return 0


def ends(n, full):
    """(most, open, goals)"""
    goals = re.search(rb'\x3e(.)\x32\x0b\x5b', full[0x8000:], re.S).group(1)[0]
    limit = re.search(rb'\xe5\xed\x5b(..)\xa7\xed\x52\xe1\xd0', full, re.S)
    if limit is None:
        return 0x7FFF, 0x7FFF, goals
    at = limit.group(1)
    word = lambda b: b[0] | b[1] << 8
    writes = [word(m.group(1)) for m in re.finditer(rb'\x21(..)\x22' + re.escape(at), full, re.S)]
    first = word(full[word(at):word(at) + 2])
    also = re.search(rb'\x21(..)\x22..\x22' + re.escape(at), full, re.S)
    return first, max(writes + [word(also.group(1))] if also else writes or [first]), goals


def main():
    out = ['/* Written by tools/map/levels.py. Addresses in the memory of each level. */',
           '#ifndef LEVELS_H', '#define LEVELS_H', '', '#include <stdint.h>', '', 'typedef struct {',
           '    uint16_t kinds, touch_actions, touch_boxes;',
           '    uint16_t list, floors, checkpoints;     /* the first entry. floors can be 0 */',
           '    uint16_t frames, bart, font, cells, names, hint, done;', '    uint16_t most, open;                    /* how far Bart can go: at first, and with all goals done */', '    uint8_t goals;                          /* BCD */', '    uint8_t screens;                        /* in bank 4. The others are in bank 6 */', '    uint8_t ground;                         /* Bart\'s y on it */', '    uint8_t new_flags;                      /* of a thing that another one makes */', '    uint8_t list_y;                         /* the list has y less this */', '    uint8_t turn_hits;                      /* a turn of the picture gives all things two hits */', '    uint8_t new_touch;                      /* touch of a new thing. 1: as the last one, 2: it keeps what was there */', '    uint16_t towards;                       /* speeds of what comes at Bart, by how far it is */', '    uint16_t letters;                       /* the name of who helps him. 0: nobody */', '} level_at_t;', '', 'extern level_at_t at;                   /* of the level that plays */', '', '/* Own code that several levels have. */', 'enum { OWN_ONLY, ' + ', '.join('OWN_' + k for k, _ in OWN) + ' };', '',
           '/* The actions of touch that all levels share. */', 'typedef struct { uint16_t at; uint8_t is; } touch_at_t;',
           '/* The code that only one level has, and the bytes of its arguments. */', 'typedef struct { uint16_t at; uint8_t bytes, is; } own_at_t;', '', '#ifdef LEVELS_TABLE', '#include "bank.h"', '',
           'static const level_at_t levels_room[5] = {']
    touch, own = [], []
    for n in range(1, 6):
        lv = scripts.Level(n)
        mem = orig.memory(n)[0]
        full = mem[:0xC000] + orig.memory(n)[1][3]
        v = {}
        for name, (code, word) in FIND.items():
            m = pattern(code).search(full, 0x7F00 if name in ('hint', 'done') else 0x5B15)
            if m is None:
                v[name] = 0
            elif word is None:
                v[name] = full[m.start() + 3] | full[m.start() + 7] << 8
            else:
                v[name] = m.groups()[word][0] | m.groups()[word][1] << 8
        first = lambda a: full[a] | full[a + 1] << 8 if a else 0
        v['list'], v['floors'] = first(v['list_at']), first(v['floors_at'])
        v['kinds'], v['cells'] = lv.kinds, background.cells_at(mem)
        order = ('kinds', 'touch_actions', 'touch_boxes', 'list', 'floors', 'checkpoints', 'frames', 'bart', 'font', 'cells', 'names', 'hint', 'done')
        turn = re.search(rb'\xfe(.)\x3e\x04(?:\x38.|\xda..)\x3e\x06', full[0xC000:], re.S)
        out.append('    { ' + ', '.join('0x%04X' % (v[k] or 0) for k in order) + ', 0x%04X, 0x%04X, 0x%02X, %d, 0x%02X, 0x%02X, 0x%02X, %d, 0x%02X, 0x%04X, 0x%04X },' % (*ends(n, full), turn.group(1)[0], re.search(rb'\x7c\xfe(.)\xda', full, re.S).group(1)[0],
                   re.search(rb'\xfd\x36\x00([\x80-\xff])\xfd', full[0xC000:], re.S).group(1)[0],
                   re.search(rb'\xdd\x7e\x04\xc6(.)\xfd\x77\x13', full, re.S).group(1)[0],
                   b'\x7e\xe6\x80\xf6\x02\x77\x19\x10' in full, touch_of_new(full, n), towards_of(lv), letters_of(full)))
        print(n, ' '.join('%s %04x' % (k, v[k] or 0) for k in order))
        acts, changes, hit = {}, [], 0
        a = v['touch_actions']
        while a < v['touch_boxes'] and 0xC000 <= lv.word(a) < 0xF000:
            code = whole(lv, lv.word(a))
            name = next((k for k, p in TOUCH if re.search(p, code)), None)
            called = lv.word(lv.word(a) + 1)
            if name == 'JUMP_ON' and b'\x21\x00\xff' in lv.mem[lv.word(a):lv.word(a) + 48]:
                name = 'JUMP_HITS'      # it throws him less, and takes one of its hits
            if name == 'HURTS':
                hit = called                    # looks whether Bart meets it
            if name == 'CHANGES':
                changes.append((lv.word(a), called))
            if name:
                acts[lv.word(a)] = name
            a += 2
        for a, called in changes:               # the same form, but with Bart's shot
            if called != hit:
                acts[a] = 'SHOT'
        touch.append(acts)
        own.append(own_code(lv))
        print('   touch', len(acts), 'known; own code', len(own[-1]))
    out += ['};', 'BANK_TABLE(level_at_t, levels);']
    for n, acts in enumerate(touch, 1):
        out.append('static const touch_at_t touch_%d[] = {' % n)
        out += ['    { 0x%04X, TOUCH_%s },' % (a, acts[a]) for a in sorted(acts)] + ['    { 0, 0 }\n};']
    out += ['', ]
    for n, code in enumerate(own, 1):
        out.append('static const own_at_t own_%d[] = {' % n)
        lv = scripts.Level(n)
        for a in sorted(code):
            is_ = next((k for k, p in OWN if re.search(p, whole(lv, a))), 'ONLY')
            out.append('    { 0x%04X, %d, OWN_%s },' % (a, 1 if is_ == 'SOUND' else code[a], is_))
        out.append('    { 0, 0, 0 }\n};')
    out += ['#endif', '', '#endif', '']
    with open(os.path.join(orig.ROOT, 'src', 'rules', 'levels.h'), 'w') as f:
        f.write('\n'.join(out))


if __name__ == '__main__':
    main()

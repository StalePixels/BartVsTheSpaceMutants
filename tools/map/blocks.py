#!/usr/bin/env python3
"""Writes src/game/blocks.h: where each sector of the two disks is in its file,
and the sectors of each file of the original. Places only, nothing of the disk."""
import os

import orig

NAMES = ['11', '12', '13', '14', '15', '16', '7', '21', '22', '23', '24', '25', '26'], \
        ['31', '32', '33', '34', '35', '36', '41', '42', '43', '44', '45', '46', '51', '52', '53', '54', '55', '56']
out = ['/* Written by tools/map/blocks.py. */', '#ifndef BLOCKS_H', '#define BLOCKS_H', '',
       '/* For each sector in the order of the disk: its place in the file / 256. */']
for side in (1, 2):
    where = orig.order(side)
    assert not any(o % 256 for o in where)
    out.append('static const uint16_t sectors_%d[] = {' % side)
    out += ['    ' + ', '.join(str(o // 256) for o in where[i:i + 16]) + ',' for i in range(0, len(where), 16)] + ['};']
runs, places = [], []
for side in (1, 2):
    have = orig.files(side)
    for name in NAMES[side - 1]:
        first, blocks = len(runs), have[name]
        for b in blocks:
            if len(runs) > first and runs[-1][0] + runs[-1][1] == b:
                runs[-1][1] += 1
            else:
                runs.append([b, 1])
        places.append((name, side, first, len(runs) - first))
out += ['', '/* Runs of sectors: the first, and how many. */', 'typedef struct { uint16_t first; uint8_t count; } run_t;', 'static const run_t runs_room[] = {']
out += ['    { %d, %d },' % tuple(r) for r in runs] + ['};', 'BANK_TABLE(run_t, runs);', '', 'typedef struct { uint8_t side, first, runs; } file_t;', 'static const file_t files_room[] = {']
out += ['    { %d, %d, %d },    /* %s */' % (s - 1, f, n, name) for name, s, f, n in places] + ['};', 'BANK_TABLE(file_t, files);', '']
out += ['#define FILE_%s %d' % (p[0], i) for i, p in enumerate(places)] + ['', '#endif', '']
open(os.path.join(orig.ROOT, 'src', 'game', 'blocks.h'), 'w').write('\n'.join(out))
print(len(runs), 'runs,', len(places), 'files')

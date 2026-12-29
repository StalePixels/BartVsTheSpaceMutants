"""The background of a level, from the files.

A level is a row of columns, 20 cells high, read one after the other from
0xC000 in bank 4, and a second part in bank 6. In a column, a byte with bit 7
starts a run: bits 0 and 1 with the next byte are the cell, bits 2 to 6 the
length less 1. Otherwise two bytes are one cell, high byte first. A run does not
go past the end of its column. A cell is 9 bytes: 8 lines, then the colours.
"""
import re

import orig

CELLS = re.compile(rb'\x29\x29\x29\x11(..)\x19\xed\x5b..\x19\xf9\xd9\xc1', re.S)
ROWS = 20


def cells_at(mem):
    """The address of the cells. The program writes it into its own code: the
    first LD HL,address before LD (operand),HL that is not the one of the start
    screens, 0xFA00 or 0xFA20. The last room of level 5 has its own, 0x655B."""
    m = CELLS.search(mem, 0x8190)
    if not m:
        return None
    operand = bytes((m.start(1) & 255, m.start(1) >> 8))
    found = [mem[i.start() + 1] | mem[i.start() + 2] << 8
             for i in re.finditer(rb'\x21..\x22' + re.escape(operand), mem, re.S)]
    found = [a for a in found if a not in (0xFA00, 0xFA20)]
    return min(found) if found else None


def columns(data, most=1000):
    """[[cell, ...20], ...], and the offset after the last one."""
    out, at = [], 0
    while len(out) < most and at < len(data) - 2:
        col = []
        while len(col) < ROWS and at < len(data) - 1:
            a, b = data[at], data[at + 1]
            at += 2
            cell = (a & 3 if a & 128 else a) << 8 | b
            col += [cell] * min((a >> 2 & 31) + 1 if a & 128 else 1, ROWS - len(col))
        if len(col) < ROWS or max(col) > 1023:
            break
        out.append(col)
    return out, at

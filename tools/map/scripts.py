"""The scripts of the things in a level, decoded.

A script is a row of actions: a word with the address of the action's code in
bank 3, then its arguments. A word of 0 and a byte is a wait. The same action is
at another address in each level, so an action is known by its code with the
addresses taken out.
"""
import os
import re
import sys

os.environ.setdefault('PAGE', '3')
import orig

SPAWN = re.compile(rb'\x5f\x16\x00\x21(..)\x19\x7e\xfd\x77\x07', re.S)


class Level:
    def __init__(self, n):
        self.n = n
        mem, bank = orig.memory(n)
        self.mem = mem[:0xC000] + bank[3]
        import importlib
        argv, sys.argv = sys.argv, ['dis.py', str(n)]
        sys.modules.pop('dis', None)
        self.dis = importlib.import_module('dis')
        sys.argv = argv
        self.dis.MEM = self.mem
        m = SPAWN.search(self.mem, 0xC000)
        self.kinds = m.group(1)[0] | m.group(1)[1] << 8 if m else None

    def word(self, a):
        return self.mem[a] | self.mem[a + 1] << 8

    def code(self, a, limit=60):
        """The instructions from a to the first jump or return, addresses out."""
        out = []
        for _ in range(limit):
            n, text, target, kind, ref = self.dis.decode(a)
            out.append(re.sub(r'\$[0-9a-f]{4}', '@', text))
            a += n
            if kind in ('jump', 'stop') or text.startswith('jp (') or a > 0xFFF0:
                break
        return '; '.join(out)


if __name__ == '__main__':
    seen = {}
    for n in range(1, 6):
        lv = Level(n)
        ends = [lv.word(lv.kinds + 2 * i) for i in range(128)] if lv.kinds else []
        print('level', n, 'kinds at', lv.kinds and hex(lv.kinds), [hex(e) for e in ends[:90]])

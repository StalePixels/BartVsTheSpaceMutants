"""The original's two disk sides as the loader reads them.

sectors(side) gives the data of tracks 2 to 39 in the order of the sector ids,
0x81 to 0x8A, 5120 bytes to a track. place(side, start, length) gives the
pieces of such a range in the file: [[offset, length], ...].
"""
import glob
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
FIRST, LAST, TRACK, SECTOR = 2, 39, 5120, 512


def data(side):
    with open(glob.glob(os.path.join(ROOT, 'original', '*Side %d*.dsk' % side))[0], 'rb') as f:
        return f.read()


def offsets(side):
    """{(track, sector id): offset in the file}"""
    disk, out, at = data(side), {}, 256
    for track in range(disk[0x30]):
        size = disk[0x34 + track] * 256
        if not size:
            continue
        p = at + 256
        for i in range(disk[at + 0x15]):
            info = disk[at + 0x18 + 8 * i:at + 0x20 + 8 * i]
            out[track, info[2]] = p
            p += info[6] | info[7] << 8
        at += size
    return out


def order(side):
    where = offsets(side)
    return [where[t, s] for t in range(FIRST, LAST + 1) for s in range(0x81, 0x8B)]


def sectors(side):
    disk = data(side)
    return b''.join(disk[o:o + SECTOR] for o in order(side))


def place(side, start, length):
    out, where = [], order(side)
    while length:
        inside = start % SECTOR
        n = min(SECTOR - inside, length)
        at = where[start // SECTOR] + inside
        if out and sum(out[-1]) == at:
            out[-1][1] += n
        else:
            out.append([at, n])
        start, length = start + n, length - n
    return out


def files(side):
    """{name: [block, ...]}, from the loader's directory on track 0.

    Sector 0xC8 has the names, 8 bytes each. Sector 0xCA has a byte for each
    block of 512 bytes: the number of its file in bits 0 to 5, bit 6 in the
    last block of a file, bit 7 when the file is deleted.
    """
    disk, where = data(side), offsets(side)
    names, blocks = where[0, 0xC8], where[0, 0xCA]
    out = {}
    for b in range((LAST + 1 - FIRST) * 10):
        code = disk[blocks + b]
        if code & 0x80:
            continue
        name = disk[names + 8 * (code & 63):names + 8 * (code & 63) + 8].decode('latin-1').strip()
        out.setdefault(name, []).append(b)
    return out


def file(side, name):
    s = sectors(side)
    return b''.join(s[b * SECTOR:(b + 1) * SECTOR] for b in files(side)[name])


def file_place(side, name, start, length):
    """The pieces of a range of a file, as place() gives them."""
    blocks, out = files(side)[name], []
    while length:
        n = min(SECTOR - start % SECTOR, length)
        for piece in place(side, blocks[start // SECTOR] * SECTOR + start % SECTOR, n):
            if out and sum(out[-1]) == piece[0]:
                out[-1][1] += piece[1]
            else:
                out.append(piece)
        start, length = start + n, length - n
    return out


def memory(level):
    """(mem, bank): 64K as the program of a level starts, with bank 7 at
    0xC000, and the banks 1, 3, 4, 6 and 7. The boot file moves its resident
    part to 0x8190."""
    side = 1 if level < 3 else 2
    have = files(side)
    mem, bank = bytearray(65536), {b: bytearray(16384) for b in (1, 3, 4, 6, 7)}

    def put(to, at, name, where=side):
        if name in files(where):
            d = file(where, name)[:len(to) - at]
            to[at:at + len(d)] = d

    boot = file(1, 'BOOT')
    mem[0x8190:0x8190 + 0x38D] = boot[0x0E:0x0E + 0x38D]
    n = str(level)
    put(mem, 0x5B15, n + '1')
    put(mem, 0x8520, n + '2')
    put(bank[1], 0, '7', 1)
    put(bank[7], 0x1B00, n + '3')
    for b, k in ((3, '4'), (4, '5'), (6, '6')):
        put(bank[b], 0, n + k)
    mem[0xC000:] = bank[7]
    assert have
    return bytes(mem), {b: bytes(v) for b, v in bank.items()}

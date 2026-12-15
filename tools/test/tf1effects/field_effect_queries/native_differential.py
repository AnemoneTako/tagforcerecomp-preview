"""Check EU effect-list query swaps against a locally supplied PRX using Unicorn."""

import argparse
import ctypes as ct, random, struct, hashlib
from unicorn import *
from unicorn.mips_const import *

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument(
    "--prx", required=True, help="Local extracted original EU libduel_eng.prx"
)
parser.add_argument(
    "--library", required=True, help="Host native_driver shared library"
)
args = parser.parse_args()
data = open(args.prx, "rb").read()
assert (
    hashlib.sha256(data).hexdigest()
    == "6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91"
)
lib = ct.CDLL(args.library)
lib.init()
mem = ct.c_void_p.in_dll(lib, "g_mem").value
regs = [UC_MIPS_REG_0 + i for i in range(32)] + [UC_MIPS_REG_HI, UC_MIPS_REG_LO]
rng = random.Random(135)
chain = [1, 2, 7, 31, 255, 511]
for off, size in [(0xD9FC8, 176), (0xDA1DC, 176), (0xDAE78, 148), (0xDF0FC, 92)]:
    visited = set()
    outcomes = set()
    for base in [0x9E6B800, 0x9000000]:
        u = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
        u.mem_map(base & ~4095, 0x120000)
        u.mem_map(0x8800000, 0x4000)
        code = bytearray(data[96 + off : 96 + off + size])
        words = list(struct.unpack("<" + "I" * (size // 4), code))
        original = words[:]
        for i, w in enumerate(original):
            if w >> 26 == 15 and w & 65535 == 17:
                reg = (w >> 16) & 31
                for j in range(i + 1, len(words)):
                    q = original[j]
                    if q >> 26 in (9, 35) and (q >> 21) & 31 == reg:
                        low = q & 65535
                        signed = low if low < 32768 else low - 65536
                        address = base + 0x110000 + signed
                        words[i] = (w & 0xFFFF0000) | ((address + 0x8000) >> 16)
                        words[j] = (q & 0xFFFF0000) | (address & 65535)
                        break
                else:
                    raise AssertionError(("unpaired relocation", hex(off), i))
        u.mem_write(base + off, struct.pack("<" + "I" * len(words), *words))
        writes = []
        u.hook_add(UC_HOOK_MEM_WRITE, lambda u, k, a, n, v, t: writes.append(a))
        u.hook_add(UC_HOOK_CODE, lambda u, a, n, t: visited.add(a - base - off))
        for i in range(2048):

            def put(a, b):
                u.mem_write(a, b)
                ct.memmove(mem + a, b, len(b))

            def word(relative, value):
                put(base + relative, struct.pack("<I", value))

            def half(relative, value):
                put(base + relative, struct.pack("<H", value))

            put(base + 0x10E4EC, rng.randbytes(0x4000))
            player = rng.choice([0, 1, 2, 3, 0xFFFFFFFF])
            zone = rng.choice([0, 1, 4, 10, 0xFFFFFFFF, 0x40000000])
            slot = (0x10E51C + (player & 1) * 4012 + zone * 20) & 0xFFFFFFFF
            count = i % 7
            selected = None
            for j in range(count):
                entry = 0x110C58 + chain[j] * 8
                code = (rng.choice([0, 4, 10, 31, 255]) << 8) | rng.choice(
                    [0, 1, 2, 255]
                )
                value = rng.randrange(65536)
                half(entry, code)
                put(
                    base + entry + 2, bytes([(rng.randrange(16) << 4) | ((i + j) & 15)])
                )
                half(entry + 4, value)
                half(entry + 6, chain[j + 1] if j + 1 < count else 0)
                if j == (i >> 5) % count:
                    selected = (code, value)
                source = 0x10E51C + (code & 1) * 4012 + (code >> 8) * 20
                half(source, rng.choice([0, 4172]))
            word(slot, 4172 if i & 8 else 0)
            half(slot + 10, chain[0] if count else 0)
            code, value = selected or (0, 0)
            r = [rng.getrandbits(32) for _ in regs]
            r[0] = 0
            r[4:8] = (
                player,
                zone,
                code & 255 if i & 16 else 0xFFFFFFFF,
                code >> 8 if i & 32 else 0xFFFFFFFF,
            )
            r[31] = 0x8803000
            if off == 0xDAE78:
                r[6:8] = code if i & 16 else 0xFFFFFFFF, value if i & 32 else 0xFFFFFFFF
            if off == 0xDF0FC:
                r[4] = (i & 8191) if i & 1 else 0xFFFFFFFF
                for j in range(512):
                    word(
                        0x110458 + j * 4,
                        (rng.randrange(8192) if i & 4 else 0)
                        | (0x8000 if j % 3 == 0 else 0),
                    )
                half(
                    0x110458 + ((i >> 2) % 512) * 4,
                    (i & 8191) | (0x8000 if i & 2 else 0),
                )
            arr = (ct.c_uint32 * 34)(*r)
            assert lib.run(off, base, arr) == 0
            for reg, v in zip(regs, r):
                u.reg_write(reg, v)
            u.emu_start(base + off, 0x8803000, count=20000)
            assert u.reg_read(UC_MIPS_REG_PC) == 0x8803000
            actual = [u.reg_read(reg) & 0xFFFFFFFF for reg in regs]
            assert list(arr) == actual, (
                hex(off),
                hex(base),
                i,
                [(j, a, b) for j, (a, b) in enumerate(zip(arr, actual)) if a != b],
            )
            assert not writes
            outcomes.add(actual[2])
        print(hex(off), hex(base), 2048, "native cases passed", flush=True)
    missing = sorted(set(range(0, size, 4)) - visited)
    print(
        len(visited),
        "of",
        size // 4,
        "instruction offsets visited; unvisited",
        missing,
        "result values",
        len(outcomes),
        flush=True,
    )
    assert not missing

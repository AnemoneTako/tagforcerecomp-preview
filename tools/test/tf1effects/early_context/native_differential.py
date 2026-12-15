"""Compare EU leaf predicates against locally supplied original PRX instructions."""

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
ids = [
    0x1A7E,
    0x1A7F,
    0x1921,
    0x1920,
    0x1A5C,
    0x149C,
    0x18FE,
    0x1303,
    0x12E5,
    0x1325,
    0x12D5,
    0,
    65535,
]
bounds = [0, 1, 2, 3, 4, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
for off, size in [
    (0xB78C, 156),
    (0xC0C0, 148),
    (0xCF90, 108),
    (0xD6F8, 88),
    (0xF780, 132),
    (0x10388, 108),
    (0x10A88, 84),
    (0x17298, 76),
    (0x1AFFC, 112),
]:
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
                # The branch-likely delay-slot LUI at +D72C reaches the phase
                # load at +D73C. The intervening LUI belongs to the event path.
                candidates = (
                    [17] if off == 0xD6F8 and i == 13 else range(i + 1, len(words))
                )
                if off == 0xD6F8 and i == 13:
                    assert original[17] & 65535 == 0x1C6C
                for j in candidates:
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
        for i in range(4096):

            def put(a, b):
                u.mem_write(a, b)
                ct.memmove(mem + a, b, len(b))

            def word(relative, value):
                put(base + relative, struct.pack("<I", value))

            context = bytearray(rng.randbytes(24))
            operand = bytearray(rng.randbytes(24))
            struct.pack_into("<H", context, 2, (i & 1) | (((i >> 1) & 63) << 6))
            struct.pack_into("<H", operand, 0, ids[(i >> 4) % len(ids)])
            operand[2] = (i >> 1) & 255
            put(0x8801000, bytes(context))
            put(0x8802000, bytes(operand))
            put(base + 0x10E4EC, rng.randbytes(8400))
            for p in range(2):
                record = 0x10E4EC + p * 4012
                for offset in [0, 12, 16, 20]:
                    word(record + offset, rng.choice(bounds))
                for z in range(11):
                    word(record + 48 + 20 * z, rng.choice([0, 4172, 8191]))
                    put(
                        base + record + 54 + 20 * z,
                        struct.pack("<H", rng.choice([0, 1, 256])),
                    )
                    word(record + 64 + 20 * z, rng.choice([0, 1 << 20, 0xFFFFFFFF]))
                put(
                    base + record + 248,
                    struct.pack("<H", rng.choice([0, 4340, 5982, 8191])),
                )
            word(0x10C5A0, (i >> 2) & 3)
            word(0x10C5A4, (i >> 4) & 3)
            word(0x10C5A8, rng.choice(bounds))
            word(0x10C5BC, rng.choice([0, 1, 4, 10, 0xFFFFFFFF, 0x40000000]))
            word(0x10C5C0, rng.choice([0, 1, 4, 10, 0xFFFFFFFF, 0x40000000]))
            word(0x111C60, (i >> 5) & 3)
            word(0x111C6C, (i >> 7) & 7)
            word(0x110444, rng.getrandbits(32))
            r = [rng.getrandbits(32) for _ in regs]
            r[0] = 0
            r[4] = 0x8801000
            r[5] = 0x8802000 if off == 0xF780 or i & 8 else 0
            r[31] = 0x8803000
            arr = (ct.c_uint32 * 34)(*r)
            assert lib.run(off, base, arr) == 0
            for reg, v in zip(regs, r):
                u.reg_write(reg, v)
            u.emu_start(base + off, 0x8803000, count=512)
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
        print(hex(off), hex(base), 4096, "native cases passed", flush=True)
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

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
    (0xC8D0, 192),
    (0x6B98C, 208),
    (0x73908, 216),
    (0x7528C, 220),
    (0x75B14, 184),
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
                candidates = range(i + 1, len(words))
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
            owner = i & 1
            events = [13, 18, 19, 20, 22, 27, 0, 63]
            event = events[(i >> 3) % 8]
            struct.pack_into("<H", context, 2, owner | (event << 6))
            struct.pack_into(
                "<H", operand, 0, struct.unpack_from("<H", context)[0] ^ ((i >> 1) & 1)
            )
            if i & 4:
                context[21] = 128 | (owner << 1) | (((i >> 6) % 5) << 2)
                context[22] = (14 << 3) | 2
            if not i & 2:
                context[20:24] = b"\0" * 4
            put(0x8801000, bytes(context))
            put(0x8802000, bytes(operand))
            put(base + 0x10E4EC, rng.randbytes(8400))
            put(base + 0x10C9E0, rng.randbytes(1600))
            count = i % 9
            word(0x10CFB0, count)
            codes = [6, 7, 8, 31, 32, 33, 0, 255]
            for j in range(9):
                put(base + 0x10C9E0 + 1496 + j, bytes([codes[(i + j) % 8]]))
                word(0x10C9E0 + 1528 + j * 4, rng.getrandbits(32))
            for p in range(2):
                for z in range(11):
                    word(0x10E51C + p * 4012 + 20 * z, rng.choice([0, 4172, 8191]))
                    put(
                        base + 0x10E522 + p * 4012 + 20 * z,
                        struct.pack(
                            "<HH", rng.choice([0, 1, 256]), rng.choice([0, 1, 65535])
                        ),
                    )
            word(0x10C5A0, 1 - owner if i & 16 else rng.randrange(4))
            word(0x10C5A4, owner if i & 32 else rng.randrange(4))
            word(0x10C5A8, 0 if i & 64 else rng.getrandbits(32))
            word(0x10C5C0, rng.choice([0, 1, 4, 10, 0xFFFFFFFF, 0x40000000]))
            r = [rng.getrandbits(32) for _ in regs]
            r[0] = 0
            r[4] = 0x8801000
            r[5] = 0x8802000 if i & 8 else 0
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

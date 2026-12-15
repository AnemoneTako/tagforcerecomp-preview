"""Compare context policy C++ with original EU PRX instructions using Unicorn."""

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
CB = ct.CFUNCTYPE(
    None,
    ct.c_uint32,
    ct.POINTER(ct.c_uint32),
    ct.POINTER(ct.c_uint32),
    ct.POINTER(ct.c_uint32),
)
regs = [UC_MIPS_REG_0 + i for i in range(32)] + [UC_MIPS_REG_HI, UC_MIPS_REG_LO]
trace = []
generator = None
mask = 0
query = 0
cpp = True
base = 0


def mutation(off, values):
    global query
    trace.append((off, tuple(values), read(base + 0x111C60, 4)))
    result = (
        (index >> 4) & 1
        if off == 0xFC150
        else (
            (index >> 5) & 7
            if off == 0xFC108
            else (index >> 8) & 1 if off == 0xE80AC else (index >> 9) & 1
        )
    )
    for j in range(2, 16):
        values[j] = generator.getrandbits(32)
    values[32] = generator.getrandbits(32)
    values[33] = generator.getrandbits(32)
    values[2] = result
    write(
        0x8801000,
        struct.pack(
            "<H",
            generator.choice(
                [6761, 6680, 6528, 5532, 5396, 4664, 4657, 6819, 5120, 4354, 4078, 4172]
            ),
        ),
    )
    write(0x8801004, bytes([generator.randrange(256)]))
    return values


def read(addr, n):
    return ct.string_at(mem + addr, n) if cpp else bytes(u.mem_read(addr, n))


def write(addr, b):
    if cpp:
        ct.memmove(mem + addr, b, len(b))
    else:
        u.mem_write(addr, b)


@CB
def callback(off, r, hi, lo):
    values = mutation(off, list(r[:32]) + [hi[0], lo[0]])
    for i in range(32):
        r[i] = values[i]
    hi[0], lo[0] = values[32:]


lib.init(callback)
mem = ct.c_void_p.in_dll(lib, "g_mem").value
rng = random.Random(134)
for off, size in [(0x4A6AC, 340), (0x571A0, 276)]:
    visited = set()
    counts = set()
    for base in [0x9E6B800, 0x9000000]:
        end = 0x8803000
        sp = 0x8810000
        u = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
        u.mem_map(0x8800000, 0x20000)
        u.mem_map(base & ~4095, 0x120000)
        code = bytearray(data[96 + off : 96 + off + size])
        words = list(struct.unpack("<" + "I" * (size // 4), code))
        original = words[:]
        for i, w in enumerate(original):
            op = w >> 26
            if op == 3:
                words[i] = (w & 0xFC000000) | (
                    ((base + ((w & 0x3FFFFFF) << 2)) >> 2) & 0x3FFFFFF
                )
            elif op == 15 and w & 65535 == 17:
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
                    raise AssertionError(("unpaired relocation", i))
        u.mem_write(base + off, struct.pack("<" + "I" * len(words), *words))
        callees = [0xFC150, 0xFC108, 0xE80AC, 0xE7FD8]
        for fn in callees:
            u.mem_write(base + fn, b"\x08\x00\xe0\x03\x00\x00\x00\x00")

        def hook(u, addr, n, t):
            if base + off <= addr < base + off + size:
                visited.add(addr - base - off)
            elif addr - base in callees:
                values = mutation(
                    addr - base, [u.reg_read(r) & 0xFFFFFFFF for r in regs]
                )
                for r, v in zip(regs, values):
                    u.reg_write(r, v)

        u.hook_add(UC_HOOK_CODE, hook)
        for index in range(4096):
            player = (index >> 2) & 3
            zone = 0xFFFFFFFF if index & 1 else (index >> 4) % 8
            slot = base + 0x10E51C + (player & 1) * 4012 + ((zone * 20) & 0xFFFFFFFF)
            slot &= 0xFFFFFFFF
            context = bytearray(rng.randbytes(24))
            context[3] = (context[3] & ~48) | ((index & 3) << 4)
            context[4] = (index >> 2) & 12
            struct.pack_into("<H", context, 0, index)
            initial = rng.randbytes(0x5000)
            stack = rng.randbytes(64)
            selected = struct.pack("<I", player if index & 8 else player ^ 1)
            selectedzone = struct.pack("<I", zone if index & 16 else zone ^ 1)
            r = [rng.getrandbits(32) for _ in regs]
            r[0] = 0
            r[4:7] = 0x8801000, player, zone
            r[29] = sp
            r[31] = end
            mask = index & 1023
            query = 0
            generator = random.Random(index)
            trace = []
            cpp = True
            for address, buf in [
                (base + 0x10D800, initial),
                (sp - 32, stack),
                (0x8801000, bytes(context)),
                (base + 0x10C5A0, selected),
                (base + 0x10C5BC, selectedzone),
                (base + 0x111C60, b"\0" * 4),
                (slot, struct.pack("<I", 4172 if index & 2 else 0)),
                (slot + 8, struct.pack("<I", 256 if index & 4 else 0)),
            ]:
                write(address, buf)
            arr = (ct.c_uint32 * 34)(*r)
            assert lib.run(off, base, arr) == 0
            expected = tuple(arr)
            expectedTrace = trace[:]
            expectedData = read(base + 0x10D800, 0x5000)
            expectedStack = read(sp - 32, 64)
            expectedContext = read(0x8801000, 24)
            query = 0
            generator = random.Random(index)
            trace = []
            cpp = False
            for address, buf in [
                (base + 0x10D800, initial),
                (sp - 32, stack),
                (0x8801000, bytes(context)),
                (base + 0x10C5A0, selected),
                (base + 0x10C5BC, selectedzone),
                (base + 0x111C60, b"\0" * 4),
                (slot, struct.pack("<I", 4172 if index & 2 else 0)),
                (slot + 8, struct.pack("<I", 256 if index & 4 else 0)),
            ]:
                write(address, buf)
            for reg, v in zip(regs, r):
                u.reg_write(reg, v)
            u.emu_start(base + off, end, count=1000)
            assert u.reg_read(UC_MIPS_REG_PC) == end
            actual = tuple(u.reg_read(reg) & 0xFFFFFFFF for reg in regs)
            assert expectedTrace == trace, (hex(base), hex(off), index, "call trace")
            assert expected == actual, (
                hex(base),
                hex(off),
                index,
                [(j, a, b) for j, (a, b) in enumerate(zip(expected, actual)) if a != b],
            )
            assert expectedData == read(base + 0x10D800, 0x5000)
            assert expectedStack == read(sp - 32, 64)
            assert expectedContext == read(0x8801000, 24)
            counts.add(len(trace))
        print(
            hex(off),
            hex(base),
            4096,
            "native instruction differential cases passed",
            flush=True,
        )
    print(
        len(visited),
        "of",
        size // 4,
        "instruction offsets visited, call counts",
        sorted(counts),
        flush=True,
    )
    assert visited == set(range(0, size, 4)), sorted(set(range(0, size, 4)) - visited)

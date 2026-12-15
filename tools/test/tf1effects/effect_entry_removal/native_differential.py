"""Compare EU removal instructions from a local original PRX with C++."""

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
    result = values[4]
    assert off == 0xF7644 and values[5] == 8
    write(values[4], b"\0" * 8)
    for j in range(2, 16):
        values[j] = generator.getrandbits(32)
    values[32] = generator.getrandbits(32)
    values[33] = generator.getrandbits(32)
    values[2] = result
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
rng = random.Random(133)
visited = set()
callcounts = set()
for base in [0x9E6B800, 0x9000000]:
    off = 0xD8AE0
    size = 344
    end = 0x8803000
    sp = 0x8810000
    u = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
    u.mem_map(0x8800000, 0x20000)
    u.mem_map(base & ~4095, 0x200000)
    code = bytearray(data[96 + off : 96 + off + size])
    words = list(struct.unpack("<" + "I" * (size // 4), code))
    original = words[:]
    for i, w in enumerate(original):
        if w >> 26 == 3:
            words[i] = (w & 0xFC000000) | (
                ((base + ((w & 0x3FFFFFF) << 2)) >> 2) & 0x3FFFFFF
            )
        elif w >> 26 == 15 and w & 65535 in (16, 17):
            reg = (w >> 16) & 31
            for j in range(i + 1, len(words)):
                q = original[j]
                if q >> 26 in (9, 35) and (q >> 21) & 31 == reg:
                    low = q & 65535
                    signed = low if low < 32768 else low - 65536
                    address = base + ((w & 65535) << 16) + signed
                    words[i] = (w & 0xFFFF0000) | ((address + 0x8000) >> 16)
                    words[j] = (q & 0xFFFF0000) | (address & 65535)
                    break
            else:
                raise AssertionError(("unpaired relocation", i))
    code = struct.pack("<" + "I" * len(words), *words)
    u.mem_write(base + off, bytes(code))
    for fn in [0xF7644]:
        u.mem_write(base + fn, b"\x08\x00\xe0\x03\x00\x00\x00\x00")

    def hook(u, addr, n, t):
        if base + off <= addr < base + off + size:
            visited.add(addr - base - off)
        elif addr - base in (0xF7644,):
            values = mutation(addr - base, [u.reg_read(r) & 0xFFFFFFFF for r in regs])
            for r, v in zip(regs, values):
                u.reg_write(r, v)

    u.hook_add(UC_HOOK_CODE, hook)
    for i in range(128):
        initial = rng.randbytes(0x80000)
        stack = rng.randbytes(64)
        r = [rng.getrandbits(32) for _ in regs]
        r[0] = 0
        r[4] = [0, 1, 7, 31, 255, 511, 65535, 0x40000000, 0xFFFFFFFF][i % 9]
        r[29] = sp
        r[31] = end
        initial = bytearray(initial)
        for p in range(2):
            struct.pack_into(
                "<H", initial, 0x10C5A0 + 206 + p * 20 - 0x10C000, r[4] & 65535
            )
            for z in range(12):
                struct.pack_into(
                    "<H",
                    initial,
                    0x10E4EC + p * 4012 + 58 + z * 20 - 0x10C000,
                    (r[4] if z & 1 else i) & 65535,
                )
        for j in range(1, 512):
            if j & 1:
                struct.pack_into(
                    "<H", initial, 0x110458 + j * 4 + 2 - 0x10C000, r[4] & 65535
                )
                struct.pack_into(
                    "<H", initial, 0x110C58 + j * 8 + 6 - 0x10C000, r[4] & 65535
                )
        initial = bytes(initial)
        mask = i & 1023
        query = 0
        generator = random.Random(i)
        trace = []
        cpp = True
        write(base + 0x10C000, initial)
        write(sp - 32, stack)
        write(base + 0x111C60, struct.pack("<I", i & 3))
        arr = (ct.c_uint32 * 34)(*r)
        lib.run(base, arr)
        expected = tuple(arr)
        expectedTrace = trace[:]
        expectedData = read(base + 0x10C000, 0x80000)
        expectedStack = read(sp - 32, 64)
        query = 0
        generator = random.Random(i)
        trace = []
        cpp = False
        write(base + 0x10C000, initial)
        write(sp - 32, stack)
        write(base + 0x111C60, struct.pack("<I", i & 3))
        for reg, v in zip(regs, r):
            u.reg_write(reg, v)
        u.emu_start(base + off, end, count=30000)
        assert u.reg_read(UC_MIPS_REG_PC) == end
        actual = tuple(u.reg_read(reg) & 0xFFFFFFFF for reg in regs)
        assert expectedTrace == trace, (hex(base), i, "call trace")
        assert expected == actual, (
            hex(base),
            i,
            [(j, a, b) for j, (a, b) in enumerate(zip(expected, actual)) if a != b],
        )
        assert expectedData == read(base + 0x10C000, 0x80000)
        assert expectedStack == read(sp - 32, 64)
        callcounts.add(len(trace))
    print(hex(base), 128, "native instruction differential cases passed", flush=True)
assert visited == set(range(0, 344, 4)), sorted(set(range(0, 344, 4)) - visited)
print("all 86 instruction offsets visited, call counts", sorted(callcounts))

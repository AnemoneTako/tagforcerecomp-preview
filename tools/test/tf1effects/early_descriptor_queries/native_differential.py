"""Compare EU early descriptor queries against locally supplied original PRX instructions."""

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
    trace.append(
        (
            off,
            tuple(values),
            read(base + 0x111C60, 4),
            read(0x8801000, 24),
            read(0x8801100, 24),
            read(values[29], 16),
        )
    )
    boundaries = [0, 1, 2, 3, 0xFFFFFFFF, 0x80000000, 0x7FFFFFFF, 22, 23, 1499, 1500]
    result = boundaries[(index // (11**query)) % 11]
    query += 1
    for j in range(2, 16):
        values[j] = generator.getrandbits(32)
    values[32] = generator.getrandbits(32)
    values[33] = generator.getrandbits(32)
    values[2] = result
    write(0x8801002, bytes([generator.randrange(256)]))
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
for off, size in [
    (0xD750, 76),
    (0xD8C4, 88),
    (0xD91C, 96),
    (0xF9C0, 92),
    (0xFA1C, 92),
    (0xFA78, 112),
    (0xFB10, 116),
    (0xFB84, 104),
    (0xFBEC, 76),
    (0xFC38, 144),
]:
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
            elif op == 15:
                reg = (w >> 16) & 31
                for j in range(i + 1, len(words)):
                    q = original[j]
                    if q >> 26 in (9, 35, 36) and (q >> 21) & 31 == reg:
                        low = q & 65535
                        signed = low if low < 32768 else low - 65536
                        target = ((w & 65535) << 16) + signed
                        assert target in {0x10E4EC, 0x10CFB0, 0x10CFB8}, hex(target)
                        address = base + target
                        words[i] = (w & 0xFFFF0000) | ((address + 0x8000) >> 16)
                        words[j] = (q & 0xFFFF0000) | (address & 65535)
                        break
                else:
                    raise AssertionError(("unpaired relocation", i))
        u.mem_write(base + off, struct.pack("<" + "I" * len(words), *words))
        callees = [
            0xE2628,
            0xFC120,
            0xFC2C0,
            0xFC0F0,
            0xF804,
            0xF830,
            0xC8D0,
            0xA30AC,
            0x48F1C,
            0xDBB5C,
            0x39E0,
        ]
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
        for index in range(2048):
            context = bytearray(rng.randbytes(24))
            context[2] = index & 255
            initial = bytearray(rng.randbytes(0x5000))
            packed = (index % 64) * 64 + (index & 1)
            struct.pack_into("<H", context, 2, packed)
            struct.pack_into("<H", context, 20, index)
            for owner in range(2):
                value = [0, 2500, 2501, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF][
                    (index // (6 if owner else 1)) % 6
                ]
                struct.pack_into(
                    "<I", initial, 0x10E4EC - 0x10D800 + owner * 4012, value
                )
                struct.pack_into(
                    "<I",
                    initial,
                    0x10E4F8 - 0x10D800 + owner * 4012,
                    (index // (6 if owner else 1)) % 6,
                )
                for slot in range(5):
                    struct.pack_into(
                        "<I",
                        initial,
                        0x10E60C - 0x10D800 + owner * 4012 + slot * 4,
                        6588 if (index + slot) % 3 == 0 else (index + slot) | 0xE000,
                    )
            for slot in range(512):
                struct.pack_into(
                    "<I",
                    initial,
                    0x110458 - 0x10D800 + slot * 4,
                    6588 if index % 3 == 0 else (index + slot) | 0xE000,
                )
            initial = bytes(initial)
            pending = struct.pack(
                "<II8B", 0 if index % 3 == 0 else 1, 0, index % 256, 0, 0, 0, 0, 0, 0, 0
            )
            target = rng.randbytes(24)
            stack = rng.randbytes(64)
            phase = struct.pack("<I", index % 8)
            turn = struct.pack("<I", (index >> 3) & 3)
            r = [rng.getrandbits(32) for _ in regs]
            r[0] = 0
            r[4] = 0x8801000
            r[5] = 0 if index % 3 == 0 else 0x8801100
            r[29] = sp
            r[31] = end
            mask = index & 1023
            query = 0
            generator = random.Random(index)
            trace = []
            cpp = True
            for address, buf in [
                (base + 0x10D800, initial),
                (base + 0x10CFB0, pending),
                (0x8801100, target),
                (sp - 32, stack),
                (0x8801000, bytes(context)),
                (base + 0x111C60, turn),
                (base + 0x111C6C, phase),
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
                (base + 0x10CFB0, pending),
                (0x8801100, target),
                (sp - 32, stack),
                (0x8801000, bytes(context)),
                (base + 0x111C60, turn),
                (base + 0x111C6C, phase),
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
            2048,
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

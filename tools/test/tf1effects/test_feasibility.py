"""Differential test of EU +0x49520. Supply a local, unmodified PRX.

Only the instruction subset used by this function is implemented. Lookup
and indirect callbacks are controlled in both executions. No PRX data is
stored in the repository. This is not a full emulator or runtime replay.
"""
import argparse
import hashlib
import itertools
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

PRX_SHA256 = "6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91"
START, END, FILE_TEXT = 0x49520, 0x49644, 0x60

def signed(value):
    return value if value < 0x80000000 else value - 0x100000000

def original(code, case):
    base, has_row, has_feas, has_cand, result, accept_at, mutate = case
    context, row = base + 0x100, base + 0x200
    active, mode = base + 0x10CE6C, base + 0x10CFA0
    memory = {active: 0xDEAD, mode: 0xBEEF,
              row+8: base+0x400 if has_cand else 0,
              row+12: base+0x300 if has_feas else 0}
    regs = [0]*32
    regs[4], regs[5], regs[29], regs[31] = context, 77, base+0x120000, 0xFFFFFFFF
    count = 0

    def execute_nonbranch(word):
        op, rs, rt, rd = word>>26, (word>>21)&31, (word>>16)&31, (word>>11)&31
        imm = word & 65535
        delta = imm if imm < 32768 else imm-65536
        if word == 0:
            pass
        elif op == 0 and word & 63 == 33:  # ADDU
            regs[rd] = (regs[rs]+regs[rt]) & 0xFFFFFFFF
        elif op == 9:  # ADDIU
            regs[rt] = (regs[rs]+delta) & 0xFFFFFFFF
        elif op == 10:  # SLTI
            regs[rt] = int(signed(regs[rs]) < delta)
        elif op == 15:  # LUI: model this routine's module-data relocation
            assert imm == 0x11
            regs[rt] = base + (imm<<16)
        elif op == 35:  # LW
            regs[rt] = memory.get(regs[rs]+delta, 0)
        elif op == 43:  # SW
            memory[regs[rs]+delta] = regs[rt]
        else:
            raise ValueError(f"unsupported instruction {word:08x}")
        regs[0] = 0

    pc = START
    for _ in range(4096):
        if pc == 0xFFFFFFFF:
            break
        word = code[pc]
        op, rs, rt = word>>26, (word>>21)&31, (word>>16)&31
        imm = word & 65535
        delta = imm if imm < 32768 else imm-65536
        if op in (4, 5, 20, 21):  # BEQ/BNE and branch-likely forms
            taken = (regs[rs] == regs[rt]) == (op in (4, 20))
            if taken or op in (4, 5):
                execute_nonbranch(code[pc+4])
            pc = pc+4+4*delta if taken else pc+8
        elif op == 3 or (op == 0 and word & 63 in (8, 9)):
            # Execute the delay slot before dispatching controlled callees.
            target = (word & 0x3FFFFFF)*4 if op == 3 else regs[rs]
            if op == 3 or word & 63 == 9:
                regs[31] = pc+8
            execute_nonbranch(code[pc+4])
            if target == 0xFFFFFFFF:
                pc = target
                continue
            if op == 3:
                assert target == 0x48D74
                assert (regs[4], regs[5], regs[9]) == (context, 77, 77)
                regs[2] = row if has_row else 0
            elif target == base+0x300:
                assert (regs[4], regs[5], memory[active]) == (context, 77, context)
                memory[active] = 0xAAAA
                regs[2] = result
            else:
                assert target == base + (0x500 if mutate and count else 0x400)
                assert (regs[4], regs[5], regs[6]) == (context, count//11, count%11)
                assert memory[active] == (0xBBBB if count else context)
                if not count:
                    assert memory[mode] == 0
                memory[active], memory[mode] = 0xBBBB, 0x1234
                if mutate:
                    memory[row+8] = base+0x500
                regs[2] = 0xFFFFFFFF if count == accept_at else 0
                count += 1
            pc = regs[31]
        else:
            execute_nonbranch(word)
            pc += 4
    else:
        raise RuntimeError("native instruction budget exhausted")
    assert regs[29] == base+0x120000
    return regs[2], count, memory[active], memory[mode], memory[row+8]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prx", type=Path)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    binary = args.prx.read_bytes()
    if hashlib.sha256(binary).hexdigest() != PRX_SHA256:
        raise SystemExit("EU original PRX SHA-256 mismatch")
    words = struct.unpack("<73I", binary[START+FILE_TEXT:END+FILE_TEXT])
    code = dict(zip(range(START, END, 4), words))

    here = Path(__file__).resolve().parent
    production = here.parents[2] / "decomp/libduel_eng"
    cases = list(itertools.product(
        [0x09E6B800, 0x08A00000], range(2), range(2), range(2),
        [0, 1, 2, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF],
        range(23), range(2)))
    with tempfile.TemporaryDirectory() as temporary:
        temp = Path(temporary)
        shutil.copyfile(here/"feasibility_test_double.h", temp/"duel_data.h")
        for name in ("effect_feasibility.cpp", "effect_program.h"):
            shutil.copyfile(production/name, temp/name)
        shutil.copyfile(here/"feasibility_driver.cpp", temp/"driver.cpp")
        executable = temp/"feasibility_test"
        subprocess.run([args.cxx, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        str(temp/"effect_feasibility.cpp"), str(temp/"driver.cpp"),
                        "-o", str(executable)], check=True)
        process = subprocess.run([str(executable)],
            input="".join(" ".join(f"{value:x}" for value in case)+"\n" for case in cases),
            text=True, capture_output=True, check=True)

    lines = process.stdout.splitlines()
    assert len(lines) == len(cases)
    for case, line in zip(cases, lines):
        actual = tuple(int(value, 16) for value in line.split())
        expected = original(code, case)
        assert actual == expected, (case, actual, expected)
    print(f"PASS: {len(cases)} original-MIPS / C++ comparisons, two modeled bases, zero differences")

if __name__ == "__main__":
    main()

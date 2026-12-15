# EU stat output and message adapters

Coordination claim [#77](https://github.com/SLADJANDROO/tagforce-decomp/issues/77). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original binary, generated game code or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F5A224` | `EEA24` | 32 | `ReadBaseAttack` | Allocate 64-byte guest frame, call +EAF98 with output pointer SP+20 and read word SP+48 (output+28). |
| `09F5A264` | `EEA64` | 32 | `ReadBaseDefense` | Same calculator call; read SP+52 (output+32). |
| `09F5A690` | `EEE90` | 8 | `ReadFieldType` | Tail forward to +EEE98 with a2=0xFFFFFFFF. |
| `09F5AFAC` | `EF7AC` | 8 | `ReadFieldKind` | Tail forward to +EF344 with a2=0. |
| `09F5B0A8` | `EF8A8` | 52 | `CheckFieldAttributeBit` | Call +EF7B4; test signed (result AND (1 << (original a2&31))) >0. |
| `09F5B0DC` | `EF8DC` | 52 | `SendThreeHalfwordCommand` | 32-byte guest frame, store command and three truncated halfwords at SP+24, call +EFA80(command, all ones, SP+26, 6), return native result. |
| `09F5BC68` | `F0468` | 12 | `ReadMessageState` | Return word at +0x111C80. |
| `09F5BDE4` | `F05E4` | 48 | `ForwardContextOwnerOperation` | Extract owner bit from context byte +2; call +2DC78(owner,1,0,0), return zero. |
| `09F5C2F8` | `F0AF8` | 32 | `SetEffectArgumentBit5` | Set bit 5 in byte at second argument+4; return zero. |
| `09F524E0` | `E6CE0` | 68 | `CheckDirectAttackGate` | Call +E68E4 with original player. Zero denies; otherwise call +E6BF4 with 1-player and accept when zero. |

The stat output offsets are base values, not the previously exposed calculated values. Scratch is native guest stack storage and is not zero-filled by the replacement. The command adapter passes a six-byte payload, with the command halfword immediately preceding it; preserve native truncation, ordering and the full command argument. The attribute test preserves MIPS variable shift masking and the signed positive test.

## Reproduction and limits

Host C++17 test-double build with `-Wall -Wextra -Werror -O2` and 2,880 original-instruction/C++ comparisons (288 per entry), at three modeled bases 0, 0x10000 and 0x1B800. All 86 native instructions reached; zero observed differences. Compare r2 on return, stack balance, ordered a0–a7, r2 and SP at native calls, CRC32 of modeled duel-state and scratch memory before calls/on return, and request payload bytes at command submission where applicable. Apply the original selected PSP HI16/LO16 relocation pairs; not a full PRX loader. All five groups were rerun together (14,400 comparisons) and source/test blob hashes matched local files.

```sh
python3 tools/test/tf1effects/native_adapters/compare.py /path/to/libduel_eng.prx --group stats
```

The identical shared harness is included with each independent PR, converging to one copy after merge. Requires Python 3, g++, zlib development headers and the previous query-count/zone-storage/context-scheduler test files. Native leaves have controlled behavior; no arbitrary callee register clobbering, plugin mutations, full guest memory or all-register equivalence is established. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending. Instruction coverage does not prove all paths or all input domains.

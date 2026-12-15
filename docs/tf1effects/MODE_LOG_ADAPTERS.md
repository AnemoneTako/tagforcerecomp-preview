# EU mode, log and Deck setup adapters

Coordination claim [#78](https://github.com/SLADJANDROO/tagforce-decomp/issues/78). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original binary, generated game code or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F43784` | `D7F84` | 76 | `SetDuelModeFlag` | Set or clear bit (a0&31) of word +0x110444 based on nonzero a1; preserve incidental r2. |
| `09F41E58` | `D6658` | 60 | `SeekLogIfRequestMatches` | Compare +0x111CB4 word to +0x10D0C4 halfword; on match call +D65C0 with that value. Clear request state after either path. |
| `09F62BA4` | `F73A4` | 44 | `CheckNativeRange7To72` | Test unsigned word at +0x10D8E0 in inclusive range 7..72. |
| `09F62C44` | `F7444` | 36 | `ReadPlayerWord2C` | Return word at +0x10E518 plus (player&1)*0xFAC; gameplay meaning of the field not established. |
| `09F62CF4` | `F74F4` | 24 | `AdvanceNativeLogCursor` | Increment word +0x112808 modulo 2^32, preserving r2. |
| `09F62D0C` | `F750C` | 12 | `RewindNativeLogCursor` | Zero cursor word, preserving r2. |
| `09F62D38` | `F7538` | 28 | `InitializeNativeLog` | Store a0 as mode, zero cursor, store a1 as guest pointer. |
| `09F62D54` | `F7554` | 52 | `FinalizeNativeLog` | Only mode 1 writes cursor to guest output pointer; return pointer word reloaded after the write (aliasing may change it). |
| `09F622FC` | `F6AFC` | 36 | `CopyDeckSetupBuffer` | Use full a0 as index into 264-byte records at +0x10C080; call +F7650(record+20,source,264), preserve native call result. |
| `09F623B4` | `F6BB4` | 52 | `StartDeckSetup` | Nonzero a0 forwards to +45ED8 with address +0x112284; zero forwards to +45CF4 with a0=0. |

Native log globals are mode +0x112804, cursor +0x112808 and pointer +0x11280C. The finalize path deliberately reloads the pointer after the write, preserving an observable aliasing case. Do not mask the Deck setup buffer index to one bit: this path differs from ordinary player-record access. No buffer bounds or log-pointer validity checks are introduced; those remain caller preconditions. Tests cover wrap, mode and range edges, high player bits, pointer-word aliasing, and setup branch selection.

## Reproduction and limits

Host C++17 test-double build with `-Wall -Wextra -Werror -O2` and 2,880 original-instruction/C++ comparisons (288 per entry), at three modeled bases 0, 0x10000 and 0x1B800. All 105 native instructions reached; zero observed differences. Compare r2 on return, stack balance, ordered a0–a7, r2 and SP at native calls, CRC32 of modeled duel-state and scratch memory before calls/on return, and request payload bytes at command submission where applicable. Apply the original selected PSP HI16/LO16 relocation pairs; not a full PRX loader. All five groups were rerun together (14,400 comparisons) and source/test blob hashes matched local files.

```sh
python3 tools/test/tf1effects/native_adapters/compare.py /path/to/libduel_eng.prx --group mode_log
```

The identical shared harness is included with each independent PR, converging to one copy after merge. Requires Python 3, g++, zlib development headers and the previous query-count/zone-storage/context-scheduler test files. Native leaves have controlled behavior; no arbitrary callee register clobbering, plugin mutations, full guest memory or all-register equivalence is established. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending. Instruction coverage does not prove all paths or all input domains.

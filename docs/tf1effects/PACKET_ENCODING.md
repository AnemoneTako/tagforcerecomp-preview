# EU native packet encoding adapters

Coordination claim [#85](https://github.com/SLADJANDROO/tagforce-decomp/issues/85). Original ULES-00600 EU `libduel_eng.prx` SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. Independent original-instruction review; no original game code/data or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F2BD04` | `C0504` | 36 | `QueueCommand51` | Queue 0x51 with nonzero-owner bit15, low16(a1), zero, zero; r2=command at the native call. |
| `09F2BDF8` | `C05F8` | 48 | `QueueDeckShuffleSeed` | Queue 0x54 with nonzero-owner bit15, low/high halfwords of seed word +111C58, zero; r2=command. |
| `09F2BE28` | `C0628` | 48 | `QueueCommand4ESeed` | Same snapshot and packet layout with command 0x4E. |
| `09F2BE58` | `C0658` | 20 | `QueueCommand59` | Queue 0x59 with low16(a0), zero, zero; preserve incidental incoming r2. |
| `09F2C0B0` | `C08B0` | 20 | `QueueCommand0A` | Queue 0x0A with low16(a0), zero, zero; preserve incidental incoming r2. |
| `09F2CCB4` | `C14B4` | 48 | `QueueCommand36` | Queue 0x36 with nonzero-owner bit15, low8(a1) plus low8(a3) shifted by eight, full a2, full a4; r2=packed byte pair. |
| `09F2CD80` | `C1580` | 68 | `QueueCommand36PackedCoordinate` | Queue 0x36 with bit15 from a0 bit0, low8(a0>>1) plus low8(a2) shifted by eight, low16(a1) OR 0x8000, full a3; r2=marked halfword. |
| `09F2D048` | `C1848` | 52 | `QueueCommand38` | Queue 0x38 with nonzero-owner bit15, packed low bytes of a1/a2, full a3, full a4; r2=packed byte pair. |
| `09F2FE38` | `C4638` | 36 | `QueueCommand29` | Queue 0x29 with nonzero-owner bit15, low16(a1), low16(a2), zero; r2=command. |
| `09F30664` | `C4E64` | 40 | `QueueCommand3A` | Queue 0x3A with nonzero-owner bit15, low8(a1), low16(a2), high16(a2); r2=low16(a2). |

All ten tail-call +CD700 and preserve its return value. Only the arguments explicitly truncated by the wrapper are narrowed before the call; CD700 owns further packet truncation, capacity, and dispatch. The ordinary nonzero-owner convention differs from the packed-coordinate bit test. The seed wrappers snapshot one word before splitting. No movement, shuffle completion or generic gameplay meaning is implied by packet creation. Historical associations: DECK_INSTANT_LUA.md, NATIVE_EVENT_COVERAGE.csv, generic_sdk_re/relevant_summon_functions.txt and evidence/runtime_wrappers_final.txt in the private archive.

## Validation and reproduction

Host C++17 test-double build using `-Wall -Wextra -Werror -O2` and 3840 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), all 104 native instructions reached, zero observed differences. Combined final run across the 38 entries: 14,592 comparisons, 413/413 instructions reached. The harness applies selected original HI16/LO16 relocations, compares r2 on return, stack balance, ordered native call offsets, a0–a7/r2/SP at calls, and CRC32 of the duel-state/scratch fixture before calls and on return. It uses the actual existing effect_context.h with a minimal test-double duel_data.h. Source, common helper and test blob hashes matched the locally tested files after refactoring.

```sh
python3 tools/test/tf1effects/native_packet_selection/compare.py /path/to/libduel_eng.prx --group packets
```

The identical shared helper and harness are included in each independent PR, converging to one copy after merge. Requires Python 3, g++, zlib development headers and the original PRX. Native leaves return controlled values without arbitrary register clobbering or side effects. This does not establish full composition, full memory, all registers, all paths, actual packet consumption, selection completion, full relocation or runtime/plugin equivalence. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

# EU packet producer and consumer utility adapters

Coordination claim [#87](https://github.com/SLADJANDROO/tagforce-decomp/issues/87). Original ULES-00600 EU `libduel_eng.prx` SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. Independent original-instruction review; no original game code/data or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F28A8C` | `BD28C` | 36 | `QueueCommand2BMode1` | Queue 0x2B with bit15 for nonzero owner, low16(a1), 1, 0. Forward native result. |
| `09F28AB0` | `BD2B0` | 56 | `QueueCommand26Saturated` | Queue 0x26 with bit15 for nonzero owner; if signed a1>=65536 use 65535, otherwise truncate original a1 to halfword; remaining arguments zero. |
| `09F2F8F4` | `C40F4` | 76 | `QueueCommand33GraveyardKey` | Queue 0x33 with bit15 for nonzero owner, coordinate 14, Boolean(a2), and nine-bit physical key decoded from descriptor at a1. r2=key at call. |
| `09F2F318` | `C3B18` | 76 | `RequestHandIndexToDestination14` | If signed a1 is negative, return without call. Otherwise call +D761C(a0,11,a1) and +C31CC(player,returnedDescriptor,0,14,0,1); retain residual a6/a7. |
| `09F39AD4` | `CE2D4` | 80 | `ConsumeHost9And24` | Read owner bit15 of active packet +10D0C0. Invoke +F7588(9,owner,0,0) followed by +F7588(0x24,0,0,0), then clear +10D8CC. |
| `09F3A470` | `CEC70` | 44 | `ConsumeReset42And45` | Call +42BCC(0,residual args) and +45894(0,residual args) in that order; clear active word +10D8CC. |
| `09F3A580` | `CED80` | 72 | `ConsumeResult6` | Write result kind 6 at +111C9C, side 1 minus bit0 of packet halfword +10D0C2 at +111CA0; clear active word then set bit0 of +110444. Preserve r2. |
| `09F3A644` | `CEE44` | 56 | `ConsumeResult9` | Call +42BCC with a0=0 and residual arguments, then write result kind 9 and side 0, and clear the active word. |
| `09F2D07C` | `C187C` | 8 | `ForwardC1884Mode10` | Tail-call +C1884 with a3=10, forwarding residual arguments. |
| `09F2FA48` | `C4248` | 8 | `ForwardC4250Flag1` | Tail-call +C4250 with a2=1, forwarding residual arguments. |

The signed saturation in BD2B0 intentionally does not clamp negative words. C40F4 uses the physical key, not printed card ID. The hand-index wrapper does not implement movement itself. Consumer utilities preserve the exact order of host calls and global writes, without inventing match-result semantics for numeric kinds 6/9. Historical associations include NATIVE_EVENT_COVERAGE.csv, generic_sdk_re/relevant_summon_functions.txt and NATIVE_EVENT_1E_COUNTEREXAMPLE.md in the independent archive.

## Validation and reproduction

Host C++17 test-double build using `-Wall -Wextra -Werror -O2` and 3840 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), all 128 native instructions reached, zero observed differences. Combined final run across the 38 entries: 14,592 comparisons, 413/413 instructions reached. The harness applies selected original HI16/LO16 relocations, compares r2 on return, stack balance, ordered native call offsets, a0–a7/r2/SP at calls, and CRC32 of the duel-state/scratch fixture before calls and on return. It uses the actual existing effect_context.h with a minimal test-double duel_data.h. Source, common helper and test blob hashes matched the locally tested files after refactoring.

```sh
python3 tools/test/tf1effects/native_packet_selection/compare.py /path/to/libduel_eng.prx --group utilities
```

The identical shared helper and harness are included in each independent PR, converging to one copy after merge. Requires Python 3, g++, zlib development headers and the original PRX. Native leaves return controlled values without arbitrary register clobbering or side effects. This does not establish full composition, full memory, all registers, all paths, actual packet consumption, selection completion, full relocation or runtime/plugin equivalence. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

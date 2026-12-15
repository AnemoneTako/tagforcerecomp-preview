# EU notification batch and mode-change boundaries

Coordination claim [#82](https://github.com/SLADJANDROO/tagforce-decomp/issues/82). Original ULES-00600 EU `libduel_eng.prx` SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. Independent TF1Effects original-instruction review; no original game code/data or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F2C0C4` | `C08C4` | 176 | `OpenNativeNotificationBatch` | If +10CFB4 is nonzero, return without local mutation or deferred submission. Otherwise, when +111C7C is nonzero and the mode at +10C088+4*currentSide equals 2, submit command 10 with argument -1 and a two-byte halfword 1 at SP+30. Otherwise increment depth +10CFA8; on old depth zero, clear pending +10CFB0 and scheduler +10D064, then increment epoch +10CFAC. |
| `09F2C174` | `C0974` | 156 | `OpenNestedNotificationBatch` | Same block-before-routing order. Deferred command 10 carries halfword 2; local depth increments, and old depth zero increments epoch without clearing pending count or scheduler. |
| `09F2C210` | `C0A10` | 132 | `CloseNativeNotificationBatch` | Same block-before-routing order. Deferred command 10 carries halfword zero; local path decrements depth modulo 2^32, including underflow on unmatched close. |
| `09F2C294` | `C0A94` | 96 | `PublishDuelModeChange` | Read the selected bit of +110444 using the low five shift bits. Compare against full a1, not a normalized Boolean. On mismatch call +D7F84 with original arguments, then +CD700(9,low16(bit),low16(value),0). |
| `09F2C2F4` | `C0AF4` | 148 | `PublishPlayerModeChange` | Select player record with a0&1, stride 0xFAC; test selected bit of +10E608+stride against full a2. On mismatch call +D7FD0 with original side, bit, value and stride in a3; then +CD700(0x22 &#124; (originalSide!=0 ? 0x8000 : 0),low16(bit),low16(value),0). Native r2 at the second call equals the command word. |

The first three entry points share a template with a typed boundary enum. Their block gate comes BEFORE deferred routing, unlike +A9E94 notification publication. On local paths, depth and epoch are native unsigned words and retain wraparound. Nested open is not interchangeable with ordinary open. Neither a request packet nor batch close proves action completion. Mode-change wrappers compare the untruncated requested word before producing halfword packet fields. No new bounds checks or Boolean normalization are added. Evidence: private independent TF1Effects archive `build/evidence/5g10_85/rea-native-batch-boundaries.json` and `tests/test_native_batch_boundaries_mips.py`; no original instruction listing is published.

## Reproduction and limits

Host C++17 test-double build using `-Wall -Wextra -Werror -O2` and 2880 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800). 177/177 native instructions reached; zero observed differences after correcting the FIFO argument mismatch. The combined run of both groups passed 4,608 comparisons, reaching 427/428 instructions. Compare r2 and stack balance at return, ordered native call offsets, a0–a7, r2 and SP at calls, CRC32 of the modeled duel-state region, and deferred-command payload bytes. Apply selected original PSP HI16/LO16 relocations. The branch-likely decoder executes delay slots only on taken likely branches; this is a limited instruction interpreter, not a general PSP emulator. The SHA-256 is checked by the harness. The actual existing `effect_context.h` was used with a minimal test-double `duel_data.h`.

```sh
python3 tools/test/tf1effects/notification_publication/compare.py /path/to/libduel_eng.prx --group boundaries
```

The identical shared harness is included with both independent PRs and converges to one copy after merge. Requires Python 3, g++ and zlib development headers. Native leaf calls are controlled; modeled byte clears, mode-bit writes and hypothetical endpoint count mutation are explicit test fixtures, not a reconstruction of every callee. The two groups are not executed as a full composed call chain. CRC32 is a fixture comparison, not whole-memory or all-register equivalence. No automatic runtime verification flags are asserted. The official full-tree registration scan, real-header/full Recomp build, and vanilla/TF3Cards runtime replay remain pending.

# EU life-point request and field utility adapters

Coordination claim [#81](https://github.com/SLADJANDROO/tagforce-decomp/issues/81). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original binary, generated game code or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F38D00` | `CD500` | 8 | `RequestLifePointGain` | Tail call +CCEF4 with a0=1 and other arguments preserved. |
| `09F38D08` | `CD508` | 8 | `RequestLifePointLoss` | Tail call +CCEF4 with a0=0 and other arguments preserved. |
| `09F4B2D0` | `DFAD0` | 64 | `DrawOneDescriptor` | Call +DF934(player,0,SP+28,residual a3) in 32-byte guest frame; if nonzero, pass original player and scratch descriptor to +E9E0C, return native result. |
| `09F4AAC8` | `DF2C8` | 48 | `ReadSlot1130Minimum` | Initialize word SP+28 to 0x10000 in 32-byte frame, call +DB2D4 with relocated +DF294 callback pointer in a2 and accumulator pointer in a3. Return low16 accumulator. |
| `09F4BE20` | `E0620` | 48 | `ClearFieldSlot` | Call +D8E90(slot,...) before +F7644(slot,20,residual a2,a3), return native result. |
| `09F4D758` | `E1F58` | 8 | `CountFieldType` | Tail call +E1E80 with a2=0xFFFFFFFF, forwarding other arguments. |
| `09F4EE6C` | `E366C` | 16 | `CountAllFieldCards` | Tail call +E367C with a1=0, a2=0, a3=1. |

The draw wrapper uses native descriptor transfer; no UI or actual hand movement is claimed by this isolated comparison. The accumulator is a word but the result is an unsigned halfword, so initial 0x10000 yields zero if untouched. The callback address is module-relocated; avoid host function pointers. The clear routine must retain the linked-effect cleanup boundary before clearing exactly one existing FieldCardSlot (20 bytes). Existing context call and slot-size definitions are reused. The LP wrappers initiate native requests, not direct LP mutations.

Historical independent evidence: `NATIVE_STATE_QUERY_HELPERS.md` and `NATIVE_PENDING_MOVEMENT.md`; the new contracts are based on original EU instructions and the controlled call boundaries. No new end-to-end movement or LP consumer replay is claimed.

## Reproduction and limits

Host C++17 test-double build with `-Wall -Wextra -Werror -O2` and 2016 original-instruction/C++ comparisons (288 per entry), at three modeled bases 0, 0x10000 and 0x1B800. All 50 native instructions reached; zero observed differences. Compare r2 on return, stack balance, ordered a0–a7, r2 and SP at controlled native calls, CRC32 of modeled duel-state and scratch memory before calls/on return, and relevant stack descriptor/accumulator bytes. Apply selected original PSP HI16/LO16 relocation pairs; not a full PRX loader. All 27 swaps rerun after refactoring to reuse the existing context helper: 7,776 comparisons and 398/398 instructions reached. Source and test Git blob hashes match the locally tested versions.

```sh
python3 tools/test/tf1effects/operand_requests/compare.py /path/to/libduel_eng.prx --group utilities
```

The identical shared harness is included with each independent PR and converges to one copy after merge. Requires Python 3, g++, zlib development headers and the previous native-adapter/query-count/zone-storage/context-scheduler test files. The scalar append, packed append, coordinate read, zero-fill and descriptor/accumulator writes have controlled modeled behavior; the remaining endpoints have controlled returns. In particular A2E18 is not executed as a callee in this harness. No arbitrary callee register clobbering, plugin mutations, full guest memory, all-register or runtime equivalence is established. Instruction reach is not complete path or input-domain coverage. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

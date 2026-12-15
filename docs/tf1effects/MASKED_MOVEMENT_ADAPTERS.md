# EU masked movement request adapters

Coordination claim [#80](https://github.com/SLADJANDROO/tagforce-decomp/issues/80). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original binary, generated game code or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F358C0` | `CA0C0` | 12 | `RequestDestructionMask` | Tail call +C9D80 with destination 14 and mode 2; retain returned mask. |
| `09F3592C` | `CA12C` | 68 | `RequestAlternateSingleSlot` | Form mask from 16*a0+a1 (low5 shift count), call +CA0CC with (a0 XOR a2, original a3, mask, original a3); return whether result retains the bit. |
| `09F35B78` | `CA378` | 64 | `RequestSingleSlotDestination15` | Form mask from 16*a1+a2, call +C9D80 with original a0, mask, destination 15, original a3; Boolean intersection. |
| `09F35D34` | `CA534` | 68 | `RequestSingleSlotDestination11` | Same mask and return rule, destination 11, mode 0. |
| `09F35E08` | `CA608` | 68 | `RequestSingleSlotDestination13` | Destination 13, mode 0. |
| `09F35E4C` | `CA64C` | 68 | `RequestSingleSlotDestination13ModeHigh` | Destination 13, mode 0x800000. |
| `09F36054` | `CA854` | 68 | `RequestSingleSlotDestination14Mode1000` | Destination 14, mode 0x1000. |
| `09F36098` | `CA898` | 48 | `RequestMaskDestination14Mode1000` | Use caller mask unchanged, call destination 14 mode 0x1000, return mask AND result, not a Boolean. |
| `09F3614C` | `CA94C` | 68 | `RequestSingleSlotDestination14` | Destination 14, mode 0. |
| `09F359AC` | `CA1AC` | 108 | `RequestSingleFieldSlotDestruction` | Require nonzero +E8290(caller,side,slot,1), form bit mask and call +CA0C0(caller,mask,residual a2,a3). Return whether result retains requested bit. |

All single-slot wrappers use MIPS low-five-bit variable-shift semantics and word wrapping. Native endpoints retain their policy, state changes and call ordering; the wrappers do not implement completed movement, destruction, target legality or event lifetime. Numeric destination/mode constants are intentionally not assigned unproved gameplay names. The destruction route to destination 14 and mode 2 is supported by earlier independent Sakuretsu evidence. Preserve the mask-versus-Boolean distinction of +CA898 and +CA0C0. `contextCall` reuses existing residual register forwarding.

Historical independent evidence: `NATIVE_SAKURETSU_CALLBACKS.md` (5G10.213–217; +CA1AC and +CA0C0; earlier native movement and FIFO composition) and `NATIVE_PENDING_MOVEMENT.md`. These private archive references are provenance, not files claimed to exist in this repository. The new isolated tests stop at controlled movement helpers, and do not claim the historical consumer paths are newly executed.

## Reproduction and limits

Host C++17 test-double build with `-Wall -Wextra -Werror -O2` and 2880 original-instruction/C++ comparisons (288 per entry), at three modeled bases 0, 0x10000 and 0x1B800. All 160 native instructions reached; zero observed differences. Compare r2 on return, stack balance, ordered a0–a7, r2 and SP at controlled native calls, CRC32 of modeled duel-state and scratch memory before calls/on return, and relevant stack descriptor/accumulator bytes. Apply selected original PSP HI16/LO16 relocation pairs; not a full PRX loader. All 27 swaps rerun after refactoring to reuse the existing context helper: 7,776 comparisons and 398/398 instructions reached. Source and test Git blob hashes match the locally tested versions.

```sh
python3 tools/test/tf1effects/operand_requests/compare.py /path/to/libduel_eng.prx --group movement
```

The identical shared harness is included with each independent PR and converges to one copy after merge. Requires Python 3, g++, zlib development headers and the previous native-adapter/query-count/zone-storage/context-scheduler test files. The scalar append, packed append, coordinate read, zero-fill and descriptor/accumulator writes have controlled modeled behavior; the remaining endpoints have controlled returns. In particular A2E18 is not executed as a callee in this harness. No arbitrary callee register clobbering, plugin mutations, full guest memory, all-register or runtime equivalence is established. Instruction reach is not complete path or input-domain coverage. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

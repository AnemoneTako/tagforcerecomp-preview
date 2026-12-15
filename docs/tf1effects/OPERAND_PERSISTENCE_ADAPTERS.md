# EU operand persistence and coordinate queries

Coordination claim [#79](https://github.com/SLADJANDROO/tagforce-decomp/issues/79). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original binary, generated game code or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E8D3E4` | `21BE4` | 12 | `EnterPolicy2SummonConstructor` | Tail forward to +219D8 with a3=2, previous a3 in a4; preserve the remaining arguments. |
| `09F0E500` | `A2D00` | 28 | `AppendScalarOperand` | Read old count byte context+7, increment modulo 256, write low16(a1) at context+8+2*oldCount. Native a2 becomes old count and r2 is unchanged. |
| `09F10134` | `A4934` | 36 | `AppendOwnerOperand` | Read context+2 owner bit; call +A2D00 with owner; return 1 regardless of native result. |
| `09F10158` | `A4958` | 48 | `AppendOppositeOwnerOperand` | Call +A2D00 with 1 minus context owner; return 1. |
| `09F10188` | `A4988` | 44 | `SelectSakuretsuBattleOperand` | Read battle side/slot words +10C5A0/+10C5BC and forward them to +A2EAC. Return 1. |
| `09F101B4` | `A49B4` | 96 | `CheckUnselectedCandidate` | Require nonzero +48F1C candidate result; then accept only if +A3458 reports no stored matching coordinate. |
| `09F0E80C` | `A300C` | 160 | `AppendSelectedOperandAndRequest` | When context+6 count <5 call +A2E18; at 5 store low16 of +10CE74 at context+18; above 5 skip inline append. Call +C45C8(side,zone,key,liveCount), then increment byte+6 modulo 256. |
| `09F0FB30` | `A4330` | 100 | `SelectFieldTargetCoroutine` | Compute owner XOR bit6 of context+3. If corresponding mode word at +10C088 equals 1, use +13188 with card ID in a2. Otherwise call +A4240 with original owner in a2. Forward return. |
| `09F0E8AC` | `A30AC` | 108 | `ReadOperandCoordinate` | Signed index <5 reads inline low byte at context+8+2*index; otherwise address via signed remainder of token+index-5 modulo 128 in pool +10CE78. Decode bit0 as side and bits1–4 into coordinate high byte. |
| `09F0EC58` | `A3458` | 120 | `ContainsOperandCoordinate` | Scan count byte+6 from index zero, call +A30AC for each, compare low8 requested side plus low8 slot shifted by 8. First matching coordinate returns 1; exhausted scan returns 0. |

Context+6 is the logical selection count; context+7 is the scalar/inline-write count. Do not equate these or interpret the inline scalar append as a capacity-checked container. +A300C retains the full arguments passed to the selection request, distinct from the narrower inline representation. The coordinate reader exposes side/slot only, not the physical identity or the packed metadata. Signed negative inline indices and signed overflow residues preserve native arithmetic in the tested memory domain; this is not a validity guarantee for arbitrary indices. `contextCall` is reused from `effect_context.h` instead of duplicating argument forwarding. The overflow reader uses the same unsigned arithmetic expression as the previously integrated physical-key reader. Existing native selection coroutines, command FIFO and movement consumers are not replaced here.

Historical independent evidence: `NATIVE_SELECTION_OPERANDS_AND_FIFO.md` (5G10.189, 190, byte+6/+7, +A300C, +A2E18, +C45C8); `NATIVE_SAKURETSU_CALLBACKS.md` (5G10.213–215, +A4988); `NATIVE_EVENT_REQUEST_AUDIT.md` (+21BE4 caller paths). These private archive references are provenance, not files claimed to exist in this repository. Historical counts are not included in the new test total.

## Reproduction and limits

Host C++17 test-double build with `-Wall -Wextra -Werror -O2` and 2880 original-instruction/C++ comparisons (288 per entry), at three modeled bases 0, 0x10000 and 0x1B800. All 188 native instructions reached; zero observed differences. Compare r2 on return, stack balance, ordered a0–a7, r2 and SP at controlled native calls, CRC32 of modeled duel-state and scratch memory before calls/on return, and relevant stack descriptor/accumulator bytes. Apply selected original PSP HI16/LO16 relocation pairs; not a full PRX loader. All 27 swaps rerun after refactoring to reuse the existing context helper: 7,776 comparisons and 398/398 instructions reached. Source and test Git blob hashes match the locally tested versions.

```sh
python3 tools/test/tf1effects/operand_requests/compare.py /path/to/libduel_eng.prx --group operands
```

The identical shared harness is included with each independent PR and converges to one copy after merge. Requires Python 3, g++, zlib development headers and the previous native-adapter/query-count/zone-storage/context-scheduler test files. The scalar append, packed append, coordinate read, zero-fill and descriptor/accumulator writes have controlled modeled behavior; the remaining endpoints have controlled returns. In particular A2E18 is not executed as a callee in this harness. No arbitrary callee register clobbering, plugin mutations, full guest memory, all-register or runtime equivalence is established. Instruction reach is not complete path or input-domain coverage. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

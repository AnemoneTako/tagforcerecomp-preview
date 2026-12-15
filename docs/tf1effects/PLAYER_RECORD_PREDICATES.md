# EU player record predicates

Coordination claim [#99](https://github.com/SLADJANDROO/tagforce-decomp/issues/99). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original game bytes, generated code or US implementation code is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E82654` | `16E54` | 48 | `IsOwnerPlayerFlag25Set` | Read owner record word +0x11C; return bit25. |
| `09E82A30` | `17230` | 56 | `IsOwnerFieldOffsetF8IdZero` | Read owner record halfword +0xF8, mask low13, test ID zero. |
| `09E851E8` | `199E8` | 48 | `IsOwnerHandBelowSeven` | Read owner record Hand count +0xC; test unsigned <7. |
| `09E86FF4` | `1B7F4` | 56 | `IsOwnerFieldOffsetF8Id175E` | Read owner record halfword +0xF8, mask low13, test ID 0x175E. |
| `09ED3400` | `67C00` | 64 | `IsSelectedSideDeckNonempty` | Read Deck count +0x10 for owner XOR bit6 of context byte +3; test nonzero. |
| `09ED3704` | `67F04` | 48 | `IsOwnerRecordWord18Nonzero` | Read owner record word +0x18; test nonzero. |
| `09ED4388` | `68B88` | 56 | `IsOpponentHandNonempty` | Read opposite record Hand count +0xC; test nonzero. |
| `09ED7D78` | `6C578` | 52 | `HasOwnerThreeDeckCards` | Read owner record Deck count +0x10; test unsigned >=3. |
| `09ED97B8` | `6DFB8` | 56 | `IsOpponentDeckNonempty` | Read opposite record Deck count +0x10; test nonzero. |
| `09ED9A90` | `6E290` | 60 | `HasOpponentFourHandCards` | Read opposite record Hand count +0xC; test unsigned >=4. |

These are read-only predicates with no native calls. Player records begin at module offset +10E4EC, stride 0xFAC; mask side to bit0. The selected-side reader uses source flags independently of ordinary owner/opponent reads. Field halfword +F8 retains the existing low13 card-ID convention. Word +18 and flag25 are left numeric in the public contract. Counts are not normalized or clamped.

## Historical provenance

The private independent archive `research/registration_records_tf1_eu.csv` was reopened. All ten entries in this claim appear directly in slot0–slot4 or secondary-handler cells, with 88 matching cells. Across the five claims the archive contains 191 matching cells for all 50 distinct functions. These associations are not proofs of every card-specific effect or full callee semantics; the wrapper contracts above were derived independently from the original EU instructions.

## Validation and reproduction

Host C++17 test-double compilation with `-Wall -Wextra -Werror -O2` and 3,840 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), all 136/136 native instructions reached. Final combined run across five groups: 19,200 comparisons and 616/616 instructions reached, zero observed differences in r2, stack balance, ordered a0–a7/r2/SP call traces and modeled duel-state/scratch CRC32. Selected original HI16/LO16 relocations applied. Fixtures vary source, event/group bits, player records, count thresholds, context payload and phase values, and controlled signed/unsigned callee returns. The existing effect_context.h and callback_query_helpers.h were reused. Published source and test Git blob hashes match the locally tested files.

```sh
python3 tools/test/tf1effects/context_predicates/compare.py /path/to/libduel_eng.prx --group 99
```

The identical shared harness is included with each independent PR. It uses a minimal host test-double duel_data.h. Requires Python 3, g++, zlib development headers and the original EU PRX. Callees have controlled return values without arbitrary register clobbering or side effects. Instruction reach is not complete path or input-domain coverage. No full guest-memory, all-register, full composition, runtime, plugin or complete relocation equivalence is asserted. No automatic runtime verification flags are set. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

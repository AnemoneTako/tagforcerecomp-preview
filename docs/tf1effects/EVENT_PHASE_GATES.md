# EU event and phase gates

Coordination claim [#100](https://github.com/SLADJANDROO/tagforce-decomp/issues/100). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original game bytes, generated code or US implementation code is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E82A68` | `17268` | 48 | `Call17230ForGroupZero` | If context source group nonzero return 1; otherwise call +17230 with original arguments and r2=0. |
| `09E855F0` | `19DF0` | 48 | `Call15B94ForGroupZero` | If context source group nonzero return 1; otherwise call +15B94 with original arguments and r2=0. |
| `09EC952C` | `5DD2C` | 52 | `Call5C820ForEvent22` | Call +5C820 only for event 22, else return 1; r2=22 at call. |
| `09ECB384` | `5FB84` | 60 | `Call614F0UnlessEvent15` | Return 1 for event 15; otherwise call +614F0 with r2=15. |
| `09ECCE5C` | `6165C` | 60 | `Call610BCForEvent2` | Call +610BC only for event 2, else return 1; r2=2 at call. |
| `09ECE89C` | `6309C` | 52 | `Call602A4ForEvent15` | Call +602A4 only for event 15, else return 1; r2=15 at call. |
| `09ECF3B4` | `63BB4` | 48 | `Call5C4D8ForZeroPayload` | Return 1 if context payload word +20 nonzero; otherwise call +5C4D8 with r2=0. |
| `09ED3FB8` | `687B8` | 56 | `Call67810ForPhase2` | Call +67810 only for duel phase word 2, else return 0; r2=2 at call. |
| `09EDAC7C` | `6F47C` | 56 | `Call678B8ForPhase3` | Call +678B8 only for duel phase word 3, else return 0; r2=3 at call. |
| `09EDDDC4` | `725C4` | 52 | `Call7263CForEvent2` | Call +7263C only for event 2, else return 1; r2=2 at call. |

All forwarding paths preserve original a0–a7 and the native result. Context source event is bits6–11 of halfword +2; group is bits12–13. A group gate differs from an event gate, and a phase gate has a different skipped return value. The 16-byte guest frame is retained on every path. Phase reads use the existing named constant. The +17230 and +67810 callees are controlled in these comparisons, not composed execution of the complete call chain.

## Historical provenance

The private independent archive `research/registration_records_tf1_eu.csv` was reopened. All ten entries in this claim appear directly in slot0–slot4 or secondary-handler cells, with 13 matching cells. Across the five claims the archive contains 191 matching cells for all 50 distinct functions. These associations are not proofs of every card-specific effect or full callee semantics; the wrapper contracts above were derived independently from the original EU instructions.

## Validation and reproduction

Host C++17 test-double compilation with `-Wall -Wextra -Werror -O2` and 3,840 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), all 133/133 native instructions reached. Final combined run across five groups: 19,200 comparisons and 616/616 instructions reached, zero observed differences in r2, stack balance, ordered a0–a7/r2/SP call traces and modeled duel-state/scratch CRC32. Selected original HI16/LO16 relocations applied. Fixtures vary source, event/group bits, player records, count thresholds, context payload and phase values, and controlled signed/unsigned callee returns. The existing effect_context.h and callback_query_helpers.h were reused. Published source and test Git blob hashes match the locally tested files.

```sh
python3 tools/test/tf1effects/context_predicates/compare.py /path/to/libduel_eng.prx --group 100
```

The identical shared harness is included with each independent PR. It uses a minimal host test-double duel_data.h. Requires Python 3, g++, zlib development headers and the original EU PRX. Callees have controlled return values without arbitrary register clobbering or side effects. Instruction reach is not complete path or input-domain coverage. No full guest-memory, all-register, full composition, runtime, plugin or complete relocation equivalence is asserted. No automatic runtime verification flags are set. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

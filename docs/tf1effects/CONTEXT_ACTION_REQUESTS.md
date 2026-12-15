# EU context action requests

Coordination claim [#98](https://github.com/SLADJANDROO/tagforce-decomp/issues/98). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original game bytes, generated code or US implementation code is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09EC97F0` | `5DFF0` | 44 | `RequestOwner2DF0CMode2` | Call +2DF0C(owner,0xFFFF,2,residual a3); return 1. |
| `09EC981C` | `5E01C` | 44 | `RequestOwnerBEFF4Mode3` | Call +BEFF4(owner,3,0,residual a3); return 1. |
| `09EC99CC` | `5E1CC` | 44 | `RequestOwner2DE4CMode1` | Call +2DE4C(owner,0,1,residual a3); return 1. |
| `09ECB4F4` | `5FCF4` | 48 | `RequestOwnerContextIdMode1` | Call +C04EC(owner,context ID,1,0); return 1. |
| `09ECBCFC` | `604FC` | 48 | `RequestOwner2DD64Mode1` | Call +2DD64(owner,1,0,1); return 1. |
| `09EE6B3C` | `7B33C` | 48 | `RequestOpponent2DE4CMode1` | Call +2DE4C(opponent,1,1,residual a3); return 0. |
| `09EE7F58` | `7C758` | 48 | `RequestOpponentBEBFCMode2` | Call +BEBFC(opponent,2,residual a2,a3); return 0. |
| `09EE9104` | `7D904` | 44 | `RequestPlayerZeroContextIdMode1At7D904` | Call +C04EC(0,context ID,1,0); return 0. |
| `09EEE30C` | `82B0C` | 44 | `RequestPlayerZeroContextIdMode1At82B0C` | Same native contract as 7D904, separately registered entry. |
| `09EF30F8` | `878F8` | 44 | `RequestPlayerZeroContextIdMode17` | Call +C04EC(0,context ID,17,0); return 0. |

All call frames are 16 bytes. The first five preserve raw source byte in r2 at the call; +7B33C uses the masked owner, +7C758 uses 1, and the fixed-player C04EC wrappers preserve incoming r2. Context ID is the full halfword at +0. Fixed callback return values do not prove action completion. Keep numeric modes rather than inventing gameplay semantics.

## Historical provenance

The private independent archive `research/registration_records_tf1_eu.csv` was reopened. All ten entries in this claim appear directly in slot0–slot4 or secondary-handler cells, with 26 matching cells. Across the five claims the archive contains 191 matching cells for all 50 distinct functions. These associations are not proofs of every card-specific effect or full callee semantics; the wrapper contracts above were derived independently from the original EU instructions.

## Validation and reproduction

Host C++17 test-double compilation with `-Wall -Wextra -Werror -O2` and 3,840 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), all 114/114 native instructions reached. Final combined run across five groups: 19,200 comparisons and 616/616 instructions reached, zero observed differences in r2, stack balance, ordered a0–a7/r2/SP call traces and modeled duel-state/scratch CRC32. Selected original HI16/LO16 relocations applied. Fixtures vary source, event/group bits, player records, count thresholds, context payload and phase values, and controlled signed/unsigned callee returns. The existing effect_context.h and callback_query_helpers.h were reused. Published source and test Git blob hashes match the locally tested files.

```sh
python3 tools/test/tf1effects/context_predicates/compare.py /path/to/libduel_eng.prx --group 98
```

The identical shared harness is included with each independent PR. It uses a minimal host test-double duel_data.h. Requires Python 3, g++, zlib development headers and the original EU PRX. Callees have controlled return values without arbitrary register clobbering or side effects. Instruction reach is not complete path or input-domain coverage. No full guest-memory, all-register, full composition, runtime, plugin or complete relocation equivalence is asserted. No automatic runtime verification flags are set. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

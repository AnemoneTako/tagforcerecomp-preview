# EU owner criteria

Coordination claim [#97](https://github.com/SLADJANDROO/tagforce-decomp/issues/97). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original game bytes, generated code or US implementation code is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E82994` | `17194` | 44 | `IsOwner3440Mode0Nonnegative` | Call +3440(owner,0,residual a2,a3); return signed result >=0. |
| `09E8467C` | `18E7C` | 44 | `HasOwnerActiveEffectFF8` | Call +E0C90(owner,0xFF8,0xFFFFFFFF,residual a3); return signed result >0. |
| `09E848BC` | `190BC` | 48 | `IsContext646CNonnegative` | Call +646C(context,owner,0xFFFFFFFF,0); return signed result >=0. |
| `09E855C0` | `19DC0` | 48 | `HasNoHandContextEffect` | Call +DADC0(owner,11,context ID,residual a3); test result zero. |
| `09E87168` | `1B968` | 44 | `IsOwnerE2040Criterion19FDZero` | Call +E2040(owner,0x19FD,residual a2,a3); test result zero. |
| `09E86F10` | `1B710` | 48 | `IsOwnerE367CMode1Positive` | Call +E367C(owner,0,1,0); test signed result >0. |
| `09ED7D4C` | `6C54C` | 44 | `IsOwnerE345CAtLeastTwo` | Call +E345C(owner,0xFFFFFFFF,residual a2,a3); test signed result >=2. |
| `09ED978C` | `6DF8C` | 44 | `HasOwnerHandEffect1846` | Call +DADC0(owner,11,0x1846,residual a3); test result nonzero. |
| `09EDBD98` | `70598` | 52 | `HasNoHandContextEffectMode2` | Call +DAF9C(owner,11,context ID,2); test result zero. |
| `09EDE3B8` | `72BB8` | 48 | `HasSourceZoneContextEffect` | Call +DADC0(owner,source zone,context ID,residual a3); test result nonzero. |

Owner is context byte +2 bit0. The context ID is a full unsigned halfword at +0, not a low13 descriptor ID. Source zone is bits1–5 of the source byte. Native r2 is the raw source byte before calls except +72BB8, which uses source byte shifted left 26. The original signed-negative tests and zero/nonzero tests are not interchangeable. All use 16-byte guest frames.

## Historical provenance

The private independent archive `research/registration_records_tf1_eu.csv` was reopened. All ten entries in this claim appear directly in slot0–slot4 or secondary-handler cells, with 23 matching cells. Across the five claims the archive contains 191 matching cells for all 50 distinct functions. These associations are not proofs of every card-specific effect or full callee semantics; the wrapper contracts above were derived independently from the original EU instructions.

## Validation and reproduction

Host C++17 test-double compilation with `-Wall -Wextra -Werror -O2` and 3,840 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), all 116/116 native instructions reached. Final combined run across five groups: 19,200 comparisons and 616/616 instructions reached, zero observed differences in r2, stack balance, ordered a0–a7/r2/SP call traces and modeled duel-state/scratch CRC32. Selected original HI16/LO16 relocations applied. Fixtures vary source, event/group bits, player records, count thresholds, context payload and phase values, and controlled signed/unsigned callee returns. The existing effect_context.h and callback_query_helpers.h were reused. Published source and test Git blob hashes match the locally tested files.

```sh
python3 tools/test/tf1effects/context_predicates/compare.py /path/to/libduel_eng.prx --group 97
```

The identical shared harness is included with each independent PR. It uses a minimal host test-double duel_data.h. Requires Python 3, g++, zlib development headers and the original EU PRX. Callees have controlled return values without arbitrary register clobbering or side effects. Instruction reach is not complete path or input-domain coverage. No full guest-memory, all-register, full composition, runtime, plugin or complete relocation equivalence is asserted. No automatic runtime verification flags are set. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

# EU field and target predicate adapters

Coordination claim [#76](https://github.com/SLADJANDROO/tagforce-decomp/issues/76). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original binary, generated game code or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F43AB4` | `D82B4` | 40 | `NoZoneEffect1A1B` | Call +DADC0 with original player, zone 11 and effect 0x1A1B; return true for zero. |
| `09F43D74` | `D8574` | 68 | `CheckPhaseWithout13FF` | Call +E0C90 with player, 0x13FF and all-ones sentinel; nonzero denies. Otherwise forward to +D84A0. |
| `09F49B74` | `DE374` | 60 | `IsActionTargetMonster` | Require byte at request+6 to be 1. Read target via +A30AC with index 0 and test returned coordinate byte 1 <5. |
| `09F4AA94` | `DF294` | 52 | `AccumulateEffect1130Minimum` | On code 0x1130, lower signed accumulator to the unsigned value halfword at entry+4 if old >= value. Return zero. |
| `09F4ADF4` | `DF5F4` | 48 | `MatchEffectiveFieldProperty` | Resolve effective ID via +DF3F0 and pass it with the original property to +FC148. |
| `09F4E4CC` | `E2CCC` | 52 | `PickAllowedMonsterZone` | If +E2BB0 denies, return all ones; otherwise forward to +E2D00. |
| `09F4F91C` | `E411C` | 64 | `MatchCurrentCardId` | Compare requested ID with current word +0x110450; request 0x10F4 also matches current 0x150B. |
| `09F53674` | `E7E74` | 48 | `CheckSlotImmunityMask` | Call +E7C30 and test signed (result AND (a2+1)) >0; mask addition wraps. |
| `09F537A8` | `E7FA8` | 48 | `CheckReferenceImmunityMask` | Same signed test on result of +E7EA4. |
| `09F557CC` | `E9FCC` | 76 | `ReadPackedLevelModifier` | Require code 0x18D9, entry kind low nibble <6 and packed low12 equal to requested word. Write high nibble to output+4 on match; return zero. |

Keep native signed comparisons, sentinel widths, call ordering and argument register forwarding. Do not equate imported predicates with generalized game legality. The two immunity adapters use a2+1, not a shift mask; signed positive is intentionally different from nonzero. The accumulator and packed-level callback write only on their native predicates, and can be called repeatedly by the original list walker.

## Reproduction and limits

Host C++17 test-double build with `-Wall -Wextra -Werror -O2` and 2,880 original-instruction/C++ comparisons (288 per entry), at three modeled bases 0, 0x10000 and 0x1B800. All 139 native instructions reached; zero observed differences. Compare r2 on return, stack balance, ordered a0–a7, r2 and SP at native calls, CRC32 of modeled duel-state and scratch memory before calls/on return, and request payload bytes at command submission where applicable. Apply the original selected PSP HI16/LO16 relocation pairs; not a full PRX loader. All five groups were rerun together (14,400 comparisons) and source/test blob hashes matched local files.

```sh
python3 tools/test/tf1effects/native_adapters/compare.py /path/to/libduel_eng.prx --group predicates
```

The identical shared harness is included with each independent PR, converging to one copy after merge. Requires Python 3, g++, zlib development headers and the previous query-count/zone-storage/context-scheduler test files. Native leaves have controlled behavior; no arbitrary callee register clobbering, plugin mutations, full guest memory or all-register equivalence is established. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending. Instruction coverage does not prove all paths or all input domains.

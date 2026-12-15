# EU effect-context selection callbacks

Coordination claim [#86](https://github.com/SLADJANDROO/tagforce-decomp/issues/86). Original ULES-00600 EU `libduel_eng.prx` SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. Independent original-instruction review; no original game code/data or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F14174` | `A8974` | 40 | `SelectFieldIfModeNonzero` | Read unsigned context+12 halfword. Return 1 if zero; otherwise call +A4330 with original arguments and r2=mode, forward result. |
| `09F14430` | `A8C30` | 40 | `QueueSourceCardId` | Read context+2 byte and context+0 halfword; call +BD268(owner bit0, card ID, residual a2/a3) with r2=source byte; return 1. |
| `09F14A14` | `A9214` | 52 | `ResolveWithSourceIdThen183E` | Read halfword at a1, write it into context+0 before +496C4 with original arguments and r2=source ID. After call write fixed 0x183E; forward native r2, not original context ID. |
| `09F14AB8` | `A92B8` | 60 | `SelectAlternateUnlessEvent2` | Extract bits6–11 from context+2 halfword. Return 1 for event 2; else call +A4764 with r2=2 and forward result. |
| `09F150B4` | `A98B4` | 44 | `AppendAlternateBattleCoordinate` | Read full side/slot words +10C5A4/+10C5C0, call +A2D1C(context,side,slot,residual a3), return 1. Incidental r2 at call is relocated high half of slot address. |
| `09F15398` | `A9B98` | 48 | `AppendPayloadCoordinateAtA9B98` | Read context+21 byte; call +A2D1C with bit1 as owner and bits2–5 as coordinate; r2=byte<<26. Return 1. |
| `09F15668` | `A9E68` | 44 | `PersistAlternateBattleCoordinate` | Same side/slot words as A98B4, but call +A2EAC. Return 1. |
| `09F1377C` | `A7F7C` | 52 | `SelectUnlessEvent13` | Return 1 if packed event equals 13; otherwise call +A622C with r2=13, forward result. |
| `09F137B0` | `A7FB0` | 52 | `SelectFieldIfMode2` | Call +A4330 only for exact context+12 halfword 2, r2=2; otherwise return 1. |
| `09F13C48` | `A8448` | 52 | `SelectAlternateIfMonsterSource` | Read bits1–5 of source byte +2; for zone<5 call +A4764 with r2=zone, forward result; otherwise return 1. |

All callbacks with native calls use a 16-byte guest frame. The alternate battle pair is distinct from +10C5A0/+10C5BC used by the earlier Sakuretsu wrapper. The payload coordinate helper is shared with claim #88. Temporary card-ID replacement is not generic restoration: the native post-call ID is fixed. Exact event, mode and source-zone checks remain numeric. The archive's registration_records_tf1_eu.csv associates each entry with native callback registrations, including multiple associations for A8448. Association is not an independent proof of universal effect semantics; the new contracts were derived from the exact EU instructions.

## Validation and reproduction

Host C++17 test-double build using `-Wall -Wextra -Werror -O2` and 3840 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), all 121 native instructions reached, zero observed differences. Combined final run across the 38 entries: 14,592 comparisons, 413/413 instructions reached. The harness applies selected original HI16/LO16 relocations, compares r2 on return, stack balance, ordered native call offsets, a0–a7/r2/SP at calls, and CRC32 of the duel-state/scratch fixture before calls and on return. It uses the actual existing effect_context.h with a minimal test-double duel_data.h. Source, common helper and test blob hashes matched the locally tested files after refactoring.

```sh
python3 tools/test/tf1effects/native_packet_selection/compare.py /path/to/libduel_eng.prx --group callbacks
```

The identical shared helper and harness are included in each independent PR, converging to one copy after merge. Requires Python 3, g++, zlib development headers and the original PRX. Native leaves return controlled values without arbitrary register clobbering or side effects. This does not establish full composition, full memory, all registers, all paths, actual packet consumption, selection completion, full relocation or runtime/plugin equivalence. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

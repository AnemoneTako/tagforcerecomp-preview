# EU conditional callback dispatch

## Scope and evidence

24 independently rewritten EU entries, each 68 bytes (1,632 native bytes total), grouped in claims #112–114 (8 entries each). All entries were confirmed todo in the upstream live function index before claiming. Historical registry evidence is used for discovery and attribution, not proof of implementation. No US implementation, original binary, or generated game code is included.

The packed source halfword at context +2 holds owner in bit 0, zone in bits 1–5, and event in bits 6–11. The source byte view preserves the observed byte-load width. EffectContext remains the canonical 24-byte layout; the partial views expose the exact-width reads without inventing fields. Native callees remain original-policy boundaries. Names on opaque callees are provisional caller-side descriptions, not recovered engine semantics.

Every non-leaf here preserves a 16-byte guest stack adjustment at each native call, original call order, the observed argument registers, and relevant r2 values. Pure leaves do not adjust SP. Native stack save words and all caller-clobbered register values after return are not modeled as an equivalence claim.

## Per-entry contracts

Addresses are absolute EU addresses; offsets are relative to module base 0x09E6B800. Unless otherwise specified, a0 points to the effect context, a1 is the incoming secondary argument, remaining arguments are forwarded where applicable, and the result is r2. No explicit guest-memory write outside the native stack frame; called native helpers can have their own effects. For a boolean result, true is 1 and false is 0. Signed comparisons are 32-bit. All native callee addresses below are module-relative.

### Group 1 — claim #112

| EU address | Offset | Function | Contract |
|---|---|---|---|
| 09e82cb0 | 174B0 | DispatchAfterQuery15C1CTo15C8C | Call 0x15C1C with incoming arguments; if r2 is zero, return zero. Otherwise call 0x15C8C with original a0/a1 and remaining argument registers from the first call; return its r2. |
| 09e83ad8 | 182D8 | QueryIndexedAttackBelow2400 | Read source owner; call 0x3684(owner, 0). If result is UINT32_MAX return zero. Otherwise forward the low eight bits as both coordinates to calculated-ATK reader 0xEEA04. Return signed ATK < 2400. |
| 09e8729c | 1BA9C | DispatchAfterQuery15C1CTo15BE0 | Call 0x15C1C; return zero if it returns zero; otherwise dispatch to 0x15BE0 with saved a0/a1, retaining other argument registers and r2. |
| 09ec8330 | 5CB30 | RequestOwnerUnlessEvent35 | Return one unconditionally. Unless event code is 35, call 0x2DF0C(owner, 0xFFFF, 1, preserved a3...). The raw source low byte is in r2 at the call. |
| 09ec8924 | 5D124 | RequestCoordinateOnEvent2 | Return one unconditionally. For event code 2, call 0xCA7A4(owner, zone, preserved a2...). r2 at entry to the native callee equals sourceLow << 26 (modulo 2^32). |
| 09ec933c | 5DB3C | DispatchAfterQuery678B8OrFailure | Call gate 0x678B8. If zero return UINT32_MAX. Otherwise call 0x5C4D8 with saved a0/a1 and residual a2..a7; propagate r2. |
| 09ecb3c0 | 5FBC0 | DispatchBySourceZone | Extract zone bits 1..5 from the source low byte. Call 0x5C4A0 for zone < 5, otherwise 0x5D168; r2 carries zone. Return callee r2. |
| 09ecbd2c | 6052C | DispatchAfterQuery67A50OrFailure | Call gate 0x67A50. If zero return UINT32_MAX; otherwise dispatch to 0x5C4D8 with saved a0/a1 and residual a2..a7; propagate r2. |

### Group 2 — claim #113

| EU address | Offset | Function | Contract |
|---|---|---|---|
| 09ed70d0 | 6B8D0 | IsEventSixThroughEight | Pure predicate: return one for packed event codes 6, 7 or 8, zero for all other codes. |
| 09ed8018 | 6C818 | QueryDuringPhaseTwoOrFour | Read 32-bit duel phase at module+0x111C6C. Call 0x6FDE4 only in phases 2 or 4, with r2 equal to phase. Otherwise return zero. |
| 09ed8ebc | 6D6BC | AcceptEvent35OrPositiveOwnerQuery | Return one for event 35. Otherwise call 0xE1F58(owner,1), with raw source byte in r2, and return one only if the signed result is strictly positive (not negative/nonzero). |
| 09ed988c | 6E08C | QueryOwnerWhenFixedCardQueryIsZero | Call 0xE0F04 with fixed first argument 0x135D. If result is nonzero return zero. Otherwise read the saved context source byte and call 0xD82B4(owner, residual a1...), returning normalized nonzero. |
| 09edaab8 | 6F2B8 | IsEvent22WithOpposingPayloadOwner | Pure predicate: event must be 22 and bit 1 of context byte +21 must equal the opposing owner (1 - source owner). Return zero otherwise. |
| 09edac38 | 6F438 | DispatchAfterQuery67810To6799C | Call gate 0x67810; if zero return zero, otherwise call 0x6799C with saved a0/a1 and residual a2..a7; return r2. |
| 09edce3c | 7163C | DispatchAfterQuery67810To71864 | Call gate 0x67810; if zero return zero, otherwise call 0x71864 with saved a0/a1 and residual a2..a7; return r2. |
| 09edd020 | 71820 | QueryIndexedDefenseAtLeast2000 | Call 0x72950; if zero return zero. Otherwise read words at module+0x10C5A4/+0x10C5C0 and call calculated-DEF reader 0xEEA44 with them. Preserve relocated HI16 of the second address in r2 at call; return signed DEF >= 2000. |

### Group 3 — claim #114

| EU address | Offset | Function | Contract |
|---|---|---|---|
| 09edddf8 | 725F8 | DispatchByEventFive | Call 0x7256C if event is 5, otherwise 0x6DE44. Both receive incoming arguments and r2=5; propagate callee result. |
| 09edee28 | 73628 | OpponentRecordResult | Pure predicate with non-boolean result: read opposing player word at module+0x10E4F8 + opponent*0xFAC; return 2 if nonzero, else 1. Exact field meaning unresolved. |
| 09ee1edc | 766DC | QueryOwnerCardDuringPhaseThree | Only in phase 3, call 0xDADC0(owner,11,raw 16-bit card ID, preserved a3...) with raw source byte in r2. Return normalized nonzero; otherwise zero. |
| 09ee299c | 7719C | QueryThenInspectSourceHighByte | Call 0x71724. If nonzero return 2. Otherwise inspect bits 4..5 of the saved context byte +3 and return one iff both bits are clear. |
| 09ee2bb8 | 773B8 | IsEvent31Or32WithoutSecondArgument | Pure predicate: return zero immediately if incoming a1 is nonzero, without dereferencing a0. Otherwise return one for event code 31 or 32, zero for all others. |
| 09ee66f0 | 7AEF0 | EnqueueOwnerTaggedPacket39 | Enqueue action via 0xCD700 with a0=39 OR (owner<<15), a1=a2=a3=0, r2 equal to a0 and residual a4..a7 preserved. Return zero. |
| 09eebcf8 | 804F8 | RequestContextWhenFixedCardQueryNonpositive | Call 0xE0F04 with fixed first argument 0x12FB. Only if the signed return is <=0, call 0x78240 with original a0 and residual a1..a7. Return zero. |
| 09eecbcc | 813CC | EnqueueOwnerTaggedPacket28 | Enqueue action via 0xCD700 with a0=28 OR (owner<<15), a1=1, a2=a3=0, r2 equal to a0 and residual a4..a7 preserved. Return zero. |

## Historical registration evidence

Each tuple is (card ID, registry, group, index, field). M = main; S = secondary, sh = secondary_handler. Source: historical research/registration_records_tf1_eu.csv, line numbers in matching tuple order. These associations do not prove gameplay semantics. No secondary entry recorded in the historical registry for the final 24 entries.

| EU address | Registration tuples | CSV lines |
|---|---|---|
| 09e82cb0 | (6046,S,3,13,sh) | 2029 |
| 09e83ad8 | (5613,S,3,55,sh) | 2071 |
| 09e8729c | (6574,S,6,217,sh) | 2424 |
| 09ec8330 | (4889,M,0,156,slot3); (5613,M,0,404,slot3); (5980,M,0,513,slot3); (6493,M,0,663,slot3); (4518,M,3,10,slot3); (5477,M,3,66,slot3); (5671,M,3,98,slot3) | 158,406,515,665,1408,1464,1496 |
| 09ec8924 | (4738,M,1,38,slot3) | 805 |
| 09ec933c | (4970,M,1,68,slot3); (6479,M,1,382,slot3); (6736,M,1,433,slot3); (4915,M,2,22,slot3); (4917,M,2,23,slot3); (4924,M,2,27,slot3); (4926,M,2,28,slot3); (4927,M,2,29,slot3); (4930,M,2,30,slot3); (5021,M,2,31,slot3); (5423,M,2,64,slot3); (5650,M,2,76,slot3); (6117,M,2,113,slot3); (6118,M,2,114,slot3); (6205,M,2,117,slot3); (6247,M,2,121,slot3); (6388,M,2,130,slot3); (6457,M,2,136,slot3); (6597,M,2,149,slot3) | 835,1149,1200,1244,1245,1249,1250,1251,1252,1253,1286,1298,1335,1336,1339,1343,1352,1358,1371 |
| 09ecb3c0 | (5583,M,3,75,slot3); (5587,M,3,77,slot3); (6422,M,3,175,slot3) | 1473,1475,1573 |
| 09ecbd2c | (5880,M,1,247,slot3) | 1014 |
| 09ed70d0 | (5114,M,0,236,slot2) | 238 |
| 09ed8018 | (5234,M,0,282,slot2) | 284 |
| 09ed8ebc | (5345,M,0,322,slot2) | 324 |
| 09ed988c | (5331,M,0,317,slot2); (5432,M,0,353,slot2) | 319,355 |
| 09edaab8 | (5596,M,1,195,slot2) | 962 |
| 09edac38 | (5602,M,3,84,slot2) | 1482 |
| 09edce3c | (5927,M,3,116,slot2) | 1514 |
| 09edd020 | (5970,M,1,275,slot2) | 1042 |
| 09edddf8 | (6103,M,1,305,slot2); (6104,M,1,306,slot2) | 1072,1073 |
| 09edee28 | (6221,M,0,585,slot2) | 587 |
| 09ee1edc | (6584,M,0,700,slot2) | 702 |
| 09ee299c | (6682,M,0,729,slot2) | 731 |
| 09ee2bb8 | (6712,M,0,735,slot2) | 737 |
| 09ee66f0 | (4064,M,2,1,slot0) | 1223 |
| 09eebcf8 | (4842,M,0,117,slot0) | 119 |
| 09eecbcc | (4875,M,0,149,slot0); (4875,M,2,20,slot0) | 151,1242 |

## Deferred entry

The initial tail adapter at offset 0x6B87C passed its entry-only comparison, but the upstream catalog assigns 84 bytes to the containing function, including registered secondary entry 0x6B884 (card 5113, slot2). The primary entry is card 5111. Do not register this function as complete until the secondary-entry behavior and hook mechanism have been verified. Replaced with 0x813CC; the final batch therefore retains 24 full catalog functions.

## Reproduction

Use a locally owned EU ULES-00600 PRX (SHA-256 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91). From the repository root:

    python3 tools/test/tf1effects/conditional_dispatch/compare.py /path/to/libduel_eng.prx --group 1
    python3 tools/test/tf1effects/conditional_dispatch/compare.py /path/to/libduel_eng.prx --group 2
    python3 tools/test/tf1effects/conditional_dispatch/compare.py /path/to/libduel_eng.prx --group 3

Use the group corresponding to the PR. Use --group all when all three source units are present. The original-instruction interpreter reads the EU text section from the supplied PRX, handles branch-likely and delay-slot behavior, and applies selected HI16 relocations for three bases aligned to 64 KiB. Native J/JAL callees are controlled test doubles, with identical scripted results and preserved argument registers except explicit argument updates. The C++ test double logs module-relative callee, r2, SP and a0–a7. Final r2, stack balance and ordered traces are compared. Source inputs cover all 64 event codes, both owners, all zones, phase values 0–7, zero/nonzero a1, and edge signed results including 1999/2000 and 2399/2400.

| Group | Comparisons | Native instructions reached | Differences |
|---|---:|---:|---:|
| 1 | 15,360 | 136/136 | 0 |
| 2 | 15,360 | 136/136 | 0 |
| 3 | 15,360 | 136/136 | 0 |
| Combined | 46,080 | 408/408 | 0 |

Each group compiles independently with C++17 -Wall -Wextra -Werror -O2. Initial testing caught an inverted signed comparison in 0x6D6BC; corrected before the final combined and individual runs. The combined run was reproduced on 15 December 2026; see conditional_dispatch_validation.txt.

## Remaining validation and readability debt

- This is a bounded host comparison, not full runtime equivalence. Native callees are not executed, arbitrary callee register clobbering and memory effects are not exercised, and full PRX relocation, stack scratch bytes, all-register parity, and composed swaps are not proved.
- Full Recomp compile against the actual game runtime, full-tree upstream scanner, game replay and plugin replay remain pending; do not mark as runtime verified.
- Several named callee offsets are intentionally provisional until their own native contracts are integrated. The per-player record word and payload byte meanings remain incomplete. No semantic card-effect claims are inferred from registration alone.
- Confirm any uncatalogued secondary entry and current claims again before merging.

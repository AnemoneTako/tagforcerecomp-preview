# EU extended context callbacks (claims 101–106)

Independent ULES-00600 EU original-instruction review. Original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. This shared batch reference describes six independent contributions, not a claim that every group has been merged. Each PR contains only its ten swaps plus identical test files and this reference.

| Claim | Group | Functions | Native bytes | Instructions | Historical callback registrations |
|---|---|---:|---:|---:|---:|
| [#101](https://github.com/SLADJANDROO/tagforce-decomp/issues/101) | context ID requests | 10 | 524 | 131 | 22 |
| [#102](https://github.com/SLADJANDROO/tagforce-decomp/issues/102) | coordinate and serial requests | 10 | 520 | 130 | 110 |
| [#103](https://github.com/SLADJANDROO/tagforce-decomp/issues/103) | player record threshold callbacks | 10 | 572 | 143 | 11 |
| [#104](https://github.com/SLADJANDROO/tagforce-decomp/issues/104) | event and turn predicates | 10 | 536 | 134 | 37 |
| [#105](https://github.com/SLADJANDROO/tagforce-decomp/issues/105) | coordinate and opponent query callbacks | 10 | 488 | 122 | 41 |
| [#106](https://github.com/SLADJANDROO/tagforce-decomp/issues/106) | additional query result callbacks | 10 | 524 | 131 | 17 |
| Total | | 60 | 3164 | 791 | 238 |

The private independent archive's `research/registration_records_tf1_eu.csv` was reopened. Counting matching slot0–slot4 and secondary-handler cells gives 238 registrations across all 60 distinct entries. Repeated registrations are associations, not separate proofs of card-specific or underlying callee semantics. Reuse existing `effect_context.h`, `callback_query_helpers.h`, named layout constants and the context call boundary.

## Claim 101: context ID requests

Source: `context_id_requests.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09ECB1CC` | `5F9CC` | 56 | `RequestOwnerIdMode1Serial` | Owner, context ID, mode 1, nine-bit serial; return 1. |
| `09ECB8A0` | `600A0` | 56 | `RequestOwner16BEMode1Serial` | Owner, fixed ID 0x16BE, mode 1, nine-bit serial; return 1. |
| `09EF70A8` | `8B8A8` | 48 | `RequestOwnerIdMode4` | Owner, context ID, mode 4, zero payload; return 0. |
| `09EFAEA8` | `8F6A8` | 44 | `RequestPlayerZeroIdMode17At8F6A8` | Player zero, context ID, mode 17, zero payload; return 0. |
| `09EFC810` | `91010` | 48 | `RequestOwnerIdMode5` | Owner, context ID, mode 5, zero payload; return 0. |
| `09EFCDC0` | `915C0` | 56 | `RequestOpponentIdMode17` | Opposite owner, context ID, mode 17, zero payload; return 0. |
| `09EFD884` | `92084` | 56 | `RequestOwnerIdMode4Serial` | Owner, context ID, mode 4, nine-bit serial; return 0. |
| `09F00380` | `94B80` | 56 | `RequestOpponentIdMode1Payload12` | Opposite owner, context ID, mode 1, halfword +12 as payload; return 0. |
| `09F01060` | `95860` | 56 | `RequestOpponentIdMode5` | Opposite owner, context ID, mode 5, zero payload; return 0. |
| `09EF8810` | `8D010` | 48 | `RequestTurnPlayerIdMode1` | Full relocated turn-player word, context ID, mode 1, zero payload; return 0. |

All entries call +C04EC in a 16-byte guest frame. Context ID is the full halfword at +0, and the serial is bits6–14 of halfword +4. The owner is source byte +2 bit0. At the native call r2 is the shifted packed serial for serial variants, raw source byte for ordinary owner variants, 1 for ordinary opposite variants, masked owner for +94B80, rounded relocated HI16 for +8D010, and incoming r2 for +8F6A8. Residual a4–a7 are preserved. Fixed callback return values do not imply action completion.

## Claim 102: coordinate and serial requests

Source: `coordinate_serial_requests.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09EC7CA0` | `5C4A0` | 56 | `RequestSourceCodeFB6Mode2` | Call +C14B4(owner,zone,0xFB6,2,0); return 1. |
| `09EC80D8` | `5C8D8` | 56 | `RequestSourceCode1119Mode3` | Call +C14B4(owner,zone,0x1119,3,0); return 1. |
| `09ECAA7C` | `5F27C` | 56 | `RequestSourceCode152AMode1` | Call +C14B4(owner,zone,0x152A,1,0); return 1. |
| `09EC9380` | `5DB80` | 44 | `RequestSourceCoordinateCA7A4` | Call +CA7A4(owner,zone,residual a2,a3); return 1. |
| `09ECCCC4` | `614C4` | 44 | `RequestContextCoordinateCA9D0` | Call +CA9D0(context,owner,zone,residual a3); return 1. |
| `09EFA7D0` | `8EFD0` | 44 | `RequestContextCoordinateC2A10` | Call +C2A10(context,owner,zone,residual a3); return 0. |
| `09EC7F54` | `5C754` | 60 | `RequestOwnerPackedCoordinateMode1` | Call +2DF0C(owner,owner OR (zone shifted left eight),1,residual a3); return 1. |
| `09EC9100` | `5D900` | 56 | `RequestOwnerSerial12A1` | Call +C17DC(owner,11,0x12A1,serial); return 1. |
| `09EE6F14` | `7B714` | 52 | `RequestOwnerSerialMode1` | Call +C310C(owner,serial,1,residual a3); return 0. |
| `09EF820C` | `8CA0C` | 52 | `WalkHandEffectsWithContext8C9BC` | Call +DB2D4(owner,11,relocated guest callback +8C9BC,context); return 0. |

All use a 16-byte guest frame. Owner and zone come from source byte +2 bit0 and bits1–5. Serial is bits6–14 of halfword +4. At native calls r2 is source byte shifted left 26 for the first six coordinate wrappers, the packed coordinate for +5C754, the serial halfword shifted left 17 for +5D900 and +7B714, and raw source byte for +8CA0C. The C14B4 wrappers explicitly zero a4. Callback address is guest-relative and relocated, not a host function pointer.

## Claim 103: player record threshold callbacks

Source: `record_threshold_callbacks.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09ED61BC` | `6A9BC` | 56 | `IsOpponentRecordWord0Below3001` | Read opposite record word +0; return signed value &lt;3001. |
| `09ED6868` | `6B068` | 64 | `MapOwnerRecordWord0ToOneOrTwo` | Read owner record word +0; return 1 if signed value &lt;2, else 2. |
| `09EDA330` | `6EB30` | 48 | `IsOwnerDeckNonemptyAt6EB30` | Read owner Deck count +0x10; return nonzero predicate. |
| `09EDD4D0` | `71CD0` | 60 | `MapOwnerDeckNonemptyToTwo` | Read owner Deck count +0x10; return 2 if nonzero, else 0. |
| `09EDE37C` | `72B7C` | 60 | `HasOpponentEightHandCards` | Read opposite Hand count +0xC; return unsigned >=8. |
| `09EDE3E8` | `72BE8` | 56 | `IsOpponentGraveyardNonempty` | Read opposite Graveyard count +0x14; return nonzero predicate. |
| `09EDF5D4` | `73DD4` | 60 | `HasOpponentExactlyFourHandCards` | Read opposite Hand count +0xC; return exact equality with 4. |
| `09EDF6AC` | `73EAC` | 56 | `IsOpponentRecordWord1CNonzero` | Read opposite record word +0x1C; return nonzero predicate. |
| `09EE08F4` | `750F4` | 52 | `IsOwnerHandEmpty` | Read owner Hand count +0xC; return equality with zero. |
| `09EE2364` | `76B64` | 60 | `IsOpponentRecordWord18AtLeastTwo` | Read opposite record word +0x18; return unsigned >=2. |

Read-only predicates with no native calls. Player records begin at +10E4EC, stride 0xFAC; owner derives from source byte +2 bit0. Preserve signed thresholds on word +0, unsigned count thresholds, and distinct 0/1/2 callback return conventions. Word +0, +18 and +1C are left numeric in the public contract.

## Claim 104: event and turn predicates

Source: `event_turn_predicates.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09ED466C` | `68E6C` | 56 | `IsEventSixOrSeven` | Return 1 for event 6 or 7, else 0. |
| `09ED6180` | `6A980` | 60 | `IsEvent29PayloadOwner` | Return 1 for event 29 and payload byte +21 bit1 equal to owner, else 0. |
| `09EDC104` | `70904` | 64 | `MapEvent22DifferentPayloadOwnerToTwo` | Return 2 for event 22 and payload byte +21 bit1 different from owner, else 0. |
| `09EDADFC` | `6F5FC` | 52 | `IsOpponentTurnPhaseOne` | Return 1 if turn-player word differs from owner and phase is 1. |
| `09EDAE30` | `6F630` | 48 | `IsOwnerTurnPhaseBelowFour` | Return 1 if turn-player word equals owner and unsigned phase &lt;4. |
| `09EDE340` | `72B40` | 60 | `IsOpponentTurnPhaseTwo` | Return 1 if turn-player word equals 1 minus owner and phase is 2. |
| `09EDF610` | `73E10` | 56 | `IsOpponentTurnPhaseBelowFour` | Return 1 if turn-player word equals 1 minus owner and unsigned phase &lt;4. |
| `09EE2CDC` | `774DC` | 52 | `IsOpponentTurnPhaseThree` | Return 1 if turn-player word differs from owner and phase is 3. |
| `09E7AF54` | `F754` | 44 | `HaveDifferentContextOwnersAtF754` | If second context pointer is zero return 0; otherwise test distinct owner bits. |
| `09E7B004` | `F804` | 44 | `HaveDifferentContextOwnersAtF804` | Same owner comparison and null handling as +F754, separately registered entry. |

Event is bits6–11 of context halfword +2. Owner is source byte +2 bit0. The turn player and phase are relocated full words. +72B40 and +73E10 compare against the exact opposite side, unlike +6F5FC and +774DC, which compare for inequality. A noncanonical turn-player fixture exposed this distinction during the initial run. The two-context predicates guard null a1 before reading it. These are read-only predicates.

## Claim 105: coordinate and opponent query callbacks

Source: `coordinate_opponent_queries.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E81998` | `16198` | 44 | `IsOpponentE270CMode1Nonzero` | Call +E270C(opponent,1,residual a2,a3); test nonzero. |
| `09E82B54` | `17354` | 48 | `IsOpponentE2580Mode1Positive` | Call +E2580(opponent,1,0,residual a3); test signed positive. |
| `09E86C70` | `1B470` | 44 | `IsContextOpponent6B2CMode1Nonzero` | Call +6B2C(context,opponent,1,residual a3); test nonzero. |
| `09E87308` | `1BB08` | 48 | `IsSourceCoordinateDF1D4AtLeastTwo` | Call +DF1D4(owner,zone,residual a2,a3); test signed >=2. |
| `09ED3010` | `67810` | 52 | `IsSourceCoordinateEffectFB6Zero` | Call +DADC0(owner,zone,0xFB6,residual a3); test zero. |
| `09ED3440` | `67C40` | 56 | `IsSourcePackedCoordinateE345CPositive` | Call +E345C(owner,owner OR (zone shifted left eight),residual a2,a3); test signed positive. |
| `09ED377C` | `67F7C` | 52 | `IsOpponentE0988Criterion1102Nonnegative` | Call +E0988(opponent,0x1102,residual a2,a3); test signed >=0. |
| `09ED5CA8` | `6A4A8` | 48 | `IsOwnerIdB8C28AtLeastFive` | Call +B8C28(owner,context ID,0,residual a3); test signed >=5. |
| `09ED829C` | `6CA9C` | 48 | `IsOwnerIdB8C28AtLeastTwo` | Call +B8C28(owner,context ID,0,residual a3); test signed >=2. |
| `09EDBDCC` | `705CC` | 48 | `IsOwnerIdB8C28AtLeastTwoAt705CC` | Same call and signed threshold as +6CA9C, separately registered entry. |

All calls use a 16-byte guest frame. Source owner and zone retain their bit widths; context ID is a full halfword. Native r2 holds masked owner for the first three calls, source byte shifted left 26 for +1BB08 and +67810, packed coordinate for +67C40, 1 for +67F7C, and raw source byte for the final three calls. The underlying callee determines rule semantics.

## Claim 106: additional query result callbacks

Source: `additional_query_callbacks.cpp`. All offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09ED6698` | `6AE98` | 48 | `IsOpponentEA174Nonnegative` | Call +EA174 with opposite owner in a0; test signed >=0. |
| `09ED9410` | `6DC10` | 44 | `IsOpponentE2354Nonzero` | Call +E2354 with opposite owner in a0; test nonzero. |
| `09EE08C8` | `750C8` | 44 | `IsContextOpponent6779CNonzero` | Call +6779C with opposite owner in a1; test nonzero. |
| `09ED37B0` | `67FB0` | 44 | `Map49118AtLeastTwoToTwo` | Call +49118 with original arguments; return 2 if signed result >=2, else 0. |
| `09ED7C2C` | `6C42C` | 56 | `MapSerialListCountToOneOrTwo` | Call +DB238(serial,context ID,residual a2,a3); return 1 if signed result >=3, else 2. |
| `09EDBF4C` | `7074C` | 60 | `IsOwnerHandSerialQueryZero` | Call +DAF0C(owner,11,context ID,serial); test zero. |
| `09EE10A4` | `758A4` | 56 | `IsOwnerHandSerialQueryNonzero` | Call +DAF0C(owner,11,context ID,serial); test nonzero. |
| `09EE3108` | `77908` | 52 | `IsSourceCoordinateDA350Sentinel` | Call +DA350(owner,zone,residual a2,a3); test low16(result) == 0xFFFF. |
| `09ED8AAC` | `6D2AC` | 60 | `IsSelectedCoordinateE2F08Nonzero` | Call +E2F08(owner XOR source byte +3 bit6,owner,zone,residual a3); test nonzero. |
| `09ED59F0` | `6A1F0` | 60 | `IsOwnerSerialMode5Nonzero` | Call +675CC(owner,5,serial,0,0,residual a5–a7); test nonzero. |

All calls use a 16-byte guest frame. Native r2 is 1 for the first three calls, incoming r2 for +67FB0, packed serial halfword shifted left 17 for +6C42C/+7074C/+758A4/+6A1F0, and source byte shifted left 26 for +77908/+6D2AC. Preserve the low16 sentinel comparison, numeric return modes and exact side selection. Do not equate return 2 with a normalized Boolean.

## Validation and reproduction

The final C++17 host test-double build using `-Wall -Wextra -Werror -O2` passed. Each entry passed 576 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), totaling 5,760 per claim and 34,560 across the six groups. All 791 original instructions were reached. The initial comparison exposed an exact-opponent vs inequality difference for a noncanonical turn-player word. After correcting that distinction, all six groups passed. The record-threshold group was rerun separately after an internal neutral-name cleanup (5,760 additional comparisons, not added to the main total). The harness verifies the original PRX SHA-256, applies selected original HI16/LO16 relocations, compares return r2, restored SP, ordered native targets and a0–a7/r2/SP at calls, and CRC32 of the duel-state/scratch fixture before calls and at return. Fixtures vary source and payload bits, serials, signed and unsigned result thresholds, both player records, noncanonical turn-player values, phase values and null/non-null secondary contexts. Source and test Git blob hashes match the locally tested files.

```sh
python3 tools/test/tf1effects/extended_context_callbacks/compare.py /path/to/libduel_eng.prx --group 101
python3 tools/test/tf1effects/extended_context_callbacks/compare.py /path/to/libduel_eng.prx --group all
```

Use a specific claim number 101–106 or auto mode for groups already present. Requires Python 3, g++, zlib development headers and the contributor's original EU PRX. The fixture header is a host test double, not the real duel_data.h. Native callees have controlled return values without arbitrary register clobbering or side effects. Instruction reach is not complete path or input-domain coverage. No full guest-memory, all-register, full composition, runtime, plugin or complete relocation equivalence is asserted. Full Recomp build, real-header verification, official full-tree registration scan and vanilla/plugin replay remain pending. No automatic runtime verification flags are set. No proprietary game data, generated game code or US implementation code is included.

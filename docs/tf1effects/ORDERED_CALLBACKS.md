# EU ordered callback and state helpers (claims 107–111)

Independent ULES-00600 EU original-instruction review. Original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. This shared reference covers five independent contributions. Each branch contains only its ten swaps plus common test files and this reference.

| Claim | Group | Functions | Native bytes | Instructions | Historical registration cells | Distinct entries in registration cells |
|---|---|---:|---:|---:|---:|---:|
| [#107](https://github.com/SLADJANDROO/tagforce-decomp/issues/107) | conditional callback dispatch | 10 | 588 | 147 | 10 | 9 |
| [#108](https://github.com/SLADJANDROO/tagforce-decomp/issues/108) | ordered action callbacks | 10 | 564 | 141 | 21 | 10 |
| [#109](https://github.com/SLADJANDROO/tagforce-decomp/issues/109) | chained query callbacks | 10 | 588 | 147 | 49 | 10 |
| [#110](https://github.com/SLADJANDROO/tagforce-decomp/issues/110) | native forwarding and context mutation | 10 | 496 | 124 | 63 | 6 |
| [#111](https://github.com/SLADJANDROO/tagforce-decomp/issues/111) | state and lookup helpers | 10 | 552 | 138 | 14 | 7 |
| Total | | 50 | 2788 | 697 | 157 | 42 |

All fifty offsets were selected from the existing historical function inventory. Reopening `research/registration_records_tf1_eu.csv` in the independent private archive gives 157 matching slot0–slot4 or secondary-handler cells for 42 distinct entries; the eight remaining entries are inventory associations but have no direct cell match in that registration file. These are provenance associations, not independent proofs of card-specific or underlying callee semantics.

## Claim 107: conditional callback dispatch

Source: `conditional_dispatch.cpp`. Offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E6CC3C` | `143C` | 60 | `DispatchByNativeWord10C384` | Read full word at +10C384; call +12D8 if equal to original a0, otherwise +1348; r2 at call is that word. |
| `09EC17BC` | `55FBC` | 56 | `DispatchByContextByte7` | Read byte at context+7; dispatch to +50A34 if nonzero, else +51340; r2 at call is byte. |
| `09EC2218` | `56A18` | 56 | `DispatchByContextHalfword10` | Read halfword at context+10; dispatch to +52888 if nonzero, else +53C10; r2 at call is halfword. |
| `09EC5DE0` | `5A5E0` | 60 | `DispatchByContextOwner` | Compare original a1 against owner bit0 of context+2; dispatch to +5AC88 if equal, else +5A61C; r2 is owner. |
| `09EC6BF0` | `5B3F0` | 64 | `DispatchBySourceFlag7` | Dispatch to +52BA8 when context byte +3 bit7 is set, otherwise +54AF4; r2 is flag. |
| `09EDA9B4` | `6F1B4` | 60 | `Call68884UnlessEvent15` | For event 15 return 1; otherwise call +68884 with r2=15. |
| `09EDAF5C` | `6F75C` | 60 | `Call678B8OutsideOwnerTurn` | Return 0 if full turn-player word equals context owner; otherwise call +678B8 with r2=owner. |
| `09EDF48C` | `73C8C` | 60 | `Call687F0UnlessEvent2` | For event 2 return 2; otherwise call +687F0 with r2=2. |
| `09EEE2D0` | `82AD0` | 60 | `Call83BE8ForGroupTwo` | Call +83BE8 only if group bits4–5 of context byte +3 equal 2, else return 0; r2=2 at call. |
| `09EF873C` | `8CF3C` | 52 | `Call85CD8ForEvent13` | Call +85CD8 only for event 13, else return 0; r2=13 at call. |

Each dispatch uses a 16-byte guest frame, forwards original argument registers and forwards the selected callee result. Event is bits6–11 of context halfword +2. The skipped return constants are distinct and must not be normalized.

## Claim 108: ordered action callbacks

Source: `ordered_action_callbacks.cpp`. Offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09EC7F28` | `5C728` | 44 | `RequestGlobalPlayerMode17` | Read +111CDC word; call +C0AF4(word,17,1,residual a3); r2 is rounded relocated HI16 of the word address; return 1. |
| `09ECB458` | `5FC58` | 64 | `RequestSourceWithNegatedQuery` | Call +5BEB4 with original arguments; then read source byte and call +C4F70(owner,zone,negated result,residual a3); return 1. |
| `09ECB75C` | `5FF5C` | 64 | `Run5C3F8Then5C4A0` | Call +5C3F8 then +5C4A0, restoring original context and a1 for the second call; return 1. |
| `09ECB7F0` | `5FFF0` | 64 | `RunSourceThen2DD64` | Call +5C4A0 then read source byte and call +2DD64(owner,1,0,1); return 1. |
| `09ECE57C` | `62D7C` | 64 | `RunSourceThenC51A0` | Call +5C4A0 then read source byte and call +C51A0(owner,zone,0xFFFFFFFF,residual a3); return 1. |
| `09EEFF48` | `84748` | 48 | `RequestOpponentModeZero` | Call +C0AF4(opposite owner,0,1,residual a3); r2=owner; return 0. |
| `09EF0070` | `84870` | 52 | `RequestOpponentThenCommand60` | Call +C0528(opposite owner,1,residual a2,a3) with r2=owner; then +C08B0(60,residual a1,a2,a3); return 0. |
| `09EF5128` | `89928` | 60 | `Run780D8ThenOwnerModeZero` | Call +780D8 with original arguments; reload source byte and call +C0AF4(owner,0,1,residual a3); return 0. |
| `09EFA7FC` | `8EFFC` | 56 | `RequestOpponentMonsterMask` | Call +CA5FC(context,31 shifted left by 16 times opposite owner,residual a2,a3) with r2=31; return 0. |
| `09EFD3EC` | `91BEC` | 48 | `RequestOpponentBEFECModeOne` | Call +BEFEC(opposite owner,1,1,residual a3) with r2=owner; return 0. |

All entries use 16-byte guest frames. Owner and zone come from source byte +2 bits0 and1–5. For +5FC58 and +62D7C the second call sees source byte shifted left 26 in r2; +5FFF0 and +89928 carry the raw source byte. Negation uses unsigned 32-bit modular arithmetic. Preserve call ordering and reread the context after the first native call where observed; callback returns do not prove action completion.

## Claim 109: chained query callbacks

Source: `chained_query_callbacks.cpp`. Offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E777E8` | `BFE8` | 64 | `QueryOpponentAfterB6DCGate` | Call +B6DC; return 0 on zero, otherwise call +E99DC(opposite owner,residual a1–a3) with r2=1; forward result. |
| `09E78190` | `C990` | 60 | `QueryOwnerNegativeAfterC8D0Gate` | Call +C8D0; return 0 on zero, otherwise call +5DEC(owner,residual a1–a3) with raw source byte in r2; test signed negative. |
| `09E813E0` | `15BE0` | 60 | `IsContextIdModeCountPositive` | Call +A4394, then +B8C28(owner,context ID,first result,residual a3); test signed positive. |
| `09E85580` | `19D80` | 64 | `IsContextIdModeCountAtLeastTwo` | Same call chain as +15BE0; test signed >=2. |
| `09ED3250` | `67A50` | 60 | `IsContextIdModeCountNonzero` | Same call chain as +15BE0; test nonzero. |
| `09EDD8F4` | `720F4` | 60 | `QueryOwnerE38C4ForEventFive` | Return 1 unless event 5; for event 5 call +E38C4(owner,residual a1–a3) with source byte in r2; test signed positive. |
| `09EDF304` | `73B04` | 60 | `StoreCoordinateQueryHalfword12` | Call +DF2F8(owner,zone,residual a2,a3) with source byte shifted left 26 in r2; store low16(result) at context+12; test signed full result positive. |
| `09EE1D2C` | `7652C` | 60 | `Query49118AtLeastTwoAfter71284` | Call +71284; return 0 on zero, otherwise call +49118 with original context and residual args; test signed >=2. |
| `09EE2A3C` | `7723C` | 60 | `Call72BB8ForEventFive` | Return 1 unless event 5; call +72BB8 with original args and r2=5 for event 5; forward result. |
| `09EF9E08` | `8E608` | 40 | `Call810C4ForNonzeroMode` | Read context halfword +12; return 0 if zero, otherwise call +810C4 with original args and r2=halfword; forward result. |

Use a 16-byte guest frame in each entry. Context ID is the full halfword at +0, not a low13 descriptor. For the three +B8C28 chains r2 at the second call is the first result. Gate predicates intentionally short-circuit. Signed tests and raw nonzero tests are not interchangeable. The stored halfword at +73B04 must not truncate the value used by the full-width signed return test.

## Claim 110: native forwarding and context mutation

Source: `native_context_mutations.cpp`. Offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E8D744` | `21F44` | 48 | `ClassifyThreeFixedIds` | Return 3 for full ID 0x1A65 or 0x19A5, 2 for 0x17C6, otherwise 1. |
| `09E8EDE8` | `235E8` | 12 | `Forward235F4ModeOne` | Tail-call +235F4 with original a0,a1, a2=1, a3=0; forward result. |
| `09E995DC` | `2DDDC` | 56 | `Forward2DC04PackedFlags` | Construct flags 0x30 OR (original a2 nonzero ? 1 : 0) OR (original a3 nonzero ? 8 : 0); tail-call +2DC04(original a0,2,low16(original a1),flags) with r2=flags. |
| `09EB109C` | `4589C` | 64 | `RequestHost49ForZeroSideMode` | Read word +10C088+4*original a0; only if zero call +F7588(49,0,original a1,0); otherwise preserve incoming r2. |
| `09EC4AB0` | `592B0` | 52 | `ResolvePreviousContextIdThen183E` | Copy halfword at context-24 into context+0; call +48F1C with original args and r2=copied ID; set context+0 to fixed 0x183E afterwards; retain callee result. |
| `09EE3B7C` | `7837C` | 52 | `RequestDestructionFromQuery4901C` | Call +4901C then +CA0C0(original context,first result,residual a2,a3); return 0. |
| `09EED6B0` | `81EB0` | 52 | `RequestCA5FCFromQuery4901C` | Call +4901C then +CA5FC(original context,first result,residual a2,a3); return 0. |
| `09EF9E30` | `8E630` | 56 | `RequestCA528ModeTwoFromQuery` | Call +4901C then +CA528(original context,first result,2,residual a3); return 0. |
| `09F077D8` | `9BFD8` | 52 | `ResolveSecondContextIdThen183E` | Copy first halfword from original a1 context into a0 context+0; call +49744 with original args and r2=copied ID; set first context+0 to 0x183E afterwards; retain callee result. |
| `09F6048C` | `F4C8C` | 52 | `RequestCAA34FromQuery4901C` | Call +4901C then +CAA34(original context,first result,residual a2,a3); return 0. |

Tail calls retain the native stack depth. Other calls use a 16-byte frame. The two ID mutation wrappers end with fixed 0x183E, not restoration of the previous ID. The side-mode lookup assumes a valid caller-supplied index. Full native helper semantics remain at their original call boundaries.

## Claim 111: state and lookup helpers

Source: `state_lookup_helpers.cpp`. Offsets are EU module-relative.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09E78AD0` | `D2D0` | 64 | `IsIndexedDescriptorQueryAtLeast1200` | Read index from context+20 low9; read descriptor halfword +110458+4*index; call +FC120(low13 descriptor,residual a1–a3) with raw descriptor in r2; test signed >=1200. |
| `09E9C6FC` | `30EFC` | 56 | `InitializeNativeStateSeven` | Write 7 at +111CC0, original a0 at +111CF0, zero +111CCC and +111CC8, then copy +10C084 to +111CD8; preserve r2. |
| `09ED328C` | `67A8C` | 52 | `HasEitherNativeOutputWord` | Allocate 32-byte guest frame; call +786FC(original a0,SP+24,residual a2,a3); return whether either output word at SP+24 or +28 is nonzero. |
| `09EE1070` | `75870` | 52 | `IsBattleSideDifferentFromOwnerAndOther` | Test full +10C5A0 word differs from owner and from full +10C5A4 word. |
| `09EE2B80` | `77380` | 56 | `IsPlayerWordDifferenceAtLeast8000` | Test whether either modular 32-bit difference between words +10E4EC and +10F498 is signed >=8000. |
| `09EEB470` | `7FC70` | 52 | `ToggleContextHalfword8ForClearBit2` | If context byte +4 bit2 clear, write Boolean negation of halfword at a1+8 back to that halfword; return 0 on either path. |
| `09EEBE48` | `80648` | 56 | `QueryOtherContextHandMask` | Read context pointer at +10CE6C; return 0x800 if full a0 differs from its source owner and full a1 equals 11, otherwise 0. |
| `09EFA72C` | `8EF2C` | 64 | `RequestBattleCoordinateWhenClear` | If word +10C5B4 is zero call +CA170(original a0,word +10C5A4,word +10C5C0,residual a3), with r2 rounded relocated HI16 of +10C5C0; return 0. |
| `09F04090` | `98890` | 36 | `ConsumeCountAndRewindContextPointer` | Consume caller-owned word at a0+20; rewind original a1 by 24 times old count modulo 2^32; store 0xFFFFFFFF in count and r2; tail-call +9C394 with original a0,rewound a1,residual a2,a3; forward result. |
| `09F0BC54` | `A0454` | 64 | `FindIdInNativeTable94` | Search 94 eight-byte records beginning at +10ACB4 for first halfword equal to full original a0; return relocated record address on first match or zero. |

Unknown state words remain numeric. The +98890 arithmetic is equivalent at the following call boundary under the native single-threaded, caller-owned-memory assumption; intermediate decrement writes are not separately observed. The +67A8C fixture preinitializes stack output words to exercise the wrapper without simulating the actual producer. Initial tests detected a bit2-vs-low-two-bit error at +7FC70 and a Boolean-vs-pointer result at +A0454; both were corrected. The +80648 fixture was also adjusted to independently exercise a1!=11.

## Validation and reproduction

The final combined C++17 host test-double run with `-Wall -Wextra -Werror -O2` passed 28,800 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), 576 per entry and 5,760 per claim, reaching all 697 instructions. Initial test failures at +7FC70 and +A0454 were corrected; the +80648 fixture was adjusted for branch coverage. The final complete run passed with zero observed mismatches. The harness verifies the original PRX SHA-256 and applies selected original HI16/LO16 relocations. It compares return r2, restored SP, ordered native targets and a0–a7/r2/SP at calls, and CRC32 of the duel-state/scratch fixture before calls and at return. Fixtures include event/group/source flags, signed result thresholds, both player sides, repeated calls, fixed ID mutations, stack output words, count consumption and successful/missing lookup. The existing effect-context and callback query helpers are reused. Published source and test Git blob hashes match the locally tested versions.

```sh
python3 tools/test/tf1effects/ordered_callbacks/compare.py /path/to/libduel_eng.prx --group 107
python3 tools/test/tf1effects/ordered_callbacks/compare.py /path/to/libduel_eng.prx --group all
```

Use a specific claim number 107–111 or auto mode for groups already present. Requires Python 3, g++, zlib development headers and the contributor's original EU PRX. The fixture header is a host test double, not the real duel_data.h. Native callees have controlled return values without arbitrary register clobbering or side effects. Instruction reach is not complete path or input-domain coverage. No full guest-memory, all-register, full composition, runtime, plugin or complete relocation equivalence is asserted. Full Recomp build, real-header verification, official full-tree registration scan and vanilla/plugin replay remain pending. No automatic runtime verification flags are set. No proprietary game data, generated game code or US implementation code is included.

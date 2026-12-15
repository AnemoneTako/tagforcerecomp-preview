# EU extended callback dispatch — 50 entry contracts

Scope: independently rewritten EU `libduel_eng` entries, claims 115–119; no original game bytes or other regional implementation in this contribution. EU absolute address = 0x09E6B800 + offset. Historical callback registration cells are evidence of associations, not proof of gameplay semantics. No secondary entry was recorded in the historical registry for these selected entries. Opaque native callees have provisional offset-based labels until their semantics are established.

Input a0 is a valid 24-byte effect context; a1 is the incoming secondary argument where applicable. Result is r2. Context +2 packed source: owner bit 0, zone bits 1–5, event bits 6–11. Context +4 packed serial flags; +20 payload. Slot stride 20 bytes, player record stride 0xFAC; record gate/count words remain provisional field names. Guest addresses relocate via the module base. Calls preserve native argument order, r2 at the call boundary, and residual a0–a7 except explicitly modified registers. Non-leaf functions use a 16-byte guest stack frame; pure predicates make no native calls. None explicitly writes guest memory outside the native stack; effects of native callees are not modeled here.

## Per-entry contracts and historical registration evidence

### Group 1 — claim #115

#### `libduel_eng:09ec7bf8` — `RequestRelativeOwnerFromContextQuery`

Offset `0x5C3F8`; 72 bytes. Call context query 5B564, reread source owner and bit 14, call BD2E8 with owner XOR bit14 and query result; return 1.

Historical registrations (46): 4798/main/0/87/slot3; 4803/main/0/90/slot3; 4830/main/0/108/slot3; 4861/main/0/136/slot3; 4863/main/0/138/slot3; 4900/main/0/165/slot3; 4901/main/0/166/slot3; 4966/main/0/206/slot3; 5011/main/0/223/slot3; 5189/main/0/268/slot3; 5360/main/0/331/slot3; 5535/main/0/378/slot3; 5557/main/0/391/slot3; 5606/main/0/398/slot3; 5631/main/0/414/slot3; 5675/main/0/421/slot3; 5740/main/0/448/slot3; 5788/main/0/462/slot3; 5796/main/0/469/slot3; 5906/main/0/495/slot3; 6055/main/0/535/slot3; 6078/main/0/548/slot3; 6132/main/0/553/slot3; 6221/main/0/585/slot3; 6272/main/0/596/slot3; 6273/main/0/597/slot3; 6348/main/0/614/slot3; 6434/main/0/639/slot3; 6450/main/0/655/slot3; 6517/main/0/672/slot3; 6519/main/0/674/slot3; 6625/main/0/710/slot3; 6626/main/0/711/slot3; 4967/main/1/66/slot3; 5845/main/1/243/slot3; 6005/main/2/99/slot3; 4408/main/3/6/slot3; 4426/main/3/7/slot3; 4512/main/3/9/slot3; 5302/main/3/40/slot3; 5319/main/3/45/slot3; 5657/main/3/93/slot3; 5860/main/3/111/slot3; 5953/main/3/118/slot3; 6076/main/3/127/slot3; 6613/main/3/191/slot3.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 89, CSV 92, CSV 110, CSV 138, CSV 140, CSV 167, CSV 168, CSV 208, CSV 225, CSV 270, CSV 333, CSV 380, CSV 393, CSV 400, CSV 416, CSV 423, CSV 450, CSV 464, CSV 471, CSV 497, CSV 537, CSV 550, CSV 555, CSV 587, CSV 598, CSV 599, CSV 616, CSV 641, CSV 657, CSV 674, CSV 676, CSV 712, CSV 713, CSV 833, CSV 1010, CSV 1321, CSV 1404, CSV 1405, CSV 1407, CSV 1438, CSV 1443, CSV 1491, CSV 1509, CSV 1516, CSV 1525, CSV 1589.

#### `libduel_eng:09ec8110` — `DispatchWhenContextQueryEqualsOne`

Offset `0x5C910`; 72 bytes. Call 5C4D8; if result is exactly 1 call 5DB80 with original context and argument; otherwise propagate first result.

Historical registrations (1): 4423/main/1/14/slot3.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 781.

#### `libduel_eng:09ec92f4` — `RequestPackedPayloadOwner`

Offset `0x5DAF4`; 72 bytes. Pack context byte +21 bits 2–5 into request bits 8–11 and bit 1 into bit 0; request 2DF0C(owner, packed, 1, residual a3); return 1.

Historical registrations (1): 4864/main/0/139/slot3.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 141.

#### `libduel_eng:09ec9560` — `RequestUnlessEvent35`

Offset `0x5DD60`; 72 bytes. Unless event 35, request 2DD64(owner,1,1,0); always return 1.

Historical registrations (1): 5109/main/0/232/slot3.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 234.

#### `libduel_eng:09ec9848` — `RequestIfOwnerQueryAtLeastTwo`

Offset `0x5E048`; 80 bytes. Query 677A4(context,owner); signed result below 2 yields UINT32_MAX; otherwise reread owner and request 2DEC4(owner,2); return 1.

Historical registrations (1): 5199/main/1/97/slot3.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 864.

#### `libduel_eng:09ecb714` — `RequestPositiveContextQueryCount`

Offset `0x5FF14`; 72 bytes. Call 5BE3C(context,...); if signed count positive request 2DDDC(owner,count,0,0); always return 1.

Historical registrations (3): 5727/main/0/438/slot3; 5729/main/0/440/slot3; 6540/main/3/185/slot3.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 440, CSV 442, CSV 1583.

#### `libduel_eng:09ecb8d8` — `DispatchWithOptionalPreflight`

Offset `0x600D8`; 76 bytes. Read global +10CF94; if zero call 5C4A0 as preflight; always invoke 62AC8 with original context and argument; propagate result.

Historical registrations (1): 5824/main/3/107/slot3.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1505.

#### `libduel_eng:09ecca68` — `DispatchForEventsTwoOrFive`

Offset `0x61268`; 72 bytes. For event 2 or 5 call 610BC and return its result; for any other event return 1.

Historical registrations (3): 6101/main/1/304/slot3; 6103/main/1/305/slot3; 6104/main/1/306/slot3.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1071, CSV 1072, CSV 1073.

#### `libduel_eng:09ecdc64` — `QuerySelectionThenNormalize`

Offset `0x62464`; 76 bytes. Call 5C4A0; if nonzero call 5C440 with saved context/argument and normalize result to boolean; otherwise return 0.

Historical registrations (5): 5340/main/3/48/slot3; 6345/main/3/165/slot3; 6665/main/3/198/slot3; 6766/main/3/208/slot3; 6768/main/3/209/slot3.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1446, CSV 1563, CSV 1596, CSV 1606, CSV 1607.

#### `libduel_eng:09ed3734` — `AcceptEventTwoOrOpponentQuery`

Offset `0x67F34`; 72 bytes. Event 2 returns 1; otherwise query 6779C(context, opposing owner) and normalize nonzero.

Historical registrations (1): 4559/main/1/27/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 794.

### Group 2 — claim #116

#### `libduel_eng:09ed4708` — `QueryContextWhenFixedCardCountNonpositive`

Offset `0x68F08`; 76 bytes. Query E0F04 with first argument card 4859; if signed result positive return 0; otherwise invoke 67910 with saved context and argument.

Historical registrations (1): 4842/main/0/117/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 119.

#### `libduel_eng:09ed5870` — `IsEvent18WithPayloadAndOtherSide`

Offset `0x6A070`; 76 bytes. True only for event 18 with nonzero context payload and battle-side word different from source owner.

Historical registrations (7): 4692/main/0/76/slot2; 4887/main/0/154/slot2; 5493/main/0/370/slot2; 5737/main/0/445/slot2; 5799/main/0/472/slot2; 5858/main/0/490/slot2; 6448/main/0/653/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 78, CSV 156, CSV 372, CSV 447, CSV 474, CSV 492, CSV 655.

#### `libduel_eng:09ed6134` — `IsEvent25WithOpposingPayloadAndPhase`

Offset `0x6A934`; 76 bytes. True only for event 25 with context byte +21 bit 1 different from source owner and nonzero phase.

Historical registrations (2): 4947/main/0/191/slot2; 4947/main/1/63/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 193, CSV 830.

#### `libduel_eng:09ed66c8` — `HasEitherPlayerQuerySum`

Offset `0x6AEC8`; 72 bytes. Call E2580 for players 0 and 1, second arg 1 and third arg 0; return whether wrapping 32-bit sum is nonzero.

Historical registrations (1): 4991/main/0/215/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 217.

#### `libduel_eng:09ed7968` — `IsOwnerCardQueryPositiveExceptEvent35`

Offset `0x6C168`; 80 bytes. Event 35 returns 0; otherwise E1AB0(owner,4041) must be signed-positive.

Historical registrations (2): 5166/main/0/254/slot2; 6057/main/0/537/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 256, CSV 539.

#### `libduel_eng:09ed7dd4` — `IsSourceSlotIdZero`

Offset `0x6C5D4`; 76 bytes. Read source player's zone slot halfword at +10E522 + player*FAC + zone*20; return whether zero.

Historical registrations (3): 5200/main/1/98/slot2; 6738/main/1/435/slot2; 6776/main/1/444/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 865, CSV 1202, CSV 1211.

#### `libduel_eng:09ed7e20` — `IsSourceSlotIdNonzero`

Offset `0x6C620`; 72 bytes. Read same source slot halfword; return whether nonzero.

Historical registrations (3): 5201/main/1/99/slot2; 6392/main/1/370/slot2; 6755/main/1/438/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 866, CSV 1137, CSV 1205.

#### `libduel_eng:09ed7fc8` — `QueryOwnerThenSourceZone`

Offset `0x6C7C8`; 80 bytes. Query D8574(owner); on nonzero reread source and query E8644(owner,zone); normalize to boolean.

Historical registrations (1): 5231/main/3/33/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1431.

#### `libduel_eng:09ed81a4` — `QueryOwnerThenContextCard`

Offset `0x6C9A4`; 80 bytes. Query D8574(owner); on nonzero reread source/card and query B8C28(owner,card,0); normalize to boolean.

Historical registrations (2): 6439/main/0/644/slot2; 5249/main/1/105/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 646, CSV 872.

#### `libduel_eng:09ed8690` — `QueryContextThenPredicate67844`

Offset `0x6CE90`; 76 bytes. Call 67910; on nonzero call 67844 with saved context/argument; normalize result.

Historical registrations (4): 5190/main/0/269/slot2; 5287/main/0/305/slot2; 6722/main/0/736/slot2; 6811/main/0/755/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 271, CSV 307, CSV 738, CSV 757.

### Group 3 — claim #117

#### `libduel_eng:09ed99f4` — `QueryContextAfterOwnerSecondGate`

Offset `0x6E1F4`; 76 bytes. Call 677A4(context,owner); on nonzero call 6A070 with saved context/argument; propagate result.

Historical registrations (2): 5439/main/0/357/slot2; 5439/main/1/160/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 359, CSV 927.

#### `libduel_eng:09ed9a40` — `IsBothPlayerQuerySumAtLeastFour`

Offset `0x6E240`; 80 bytes. Call E2354 for opponent then owner; signed wrapping sum must be at least 4.

Historical registrations (1): 5442/main/0/359/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 361.

#### `libduel_eng:09eda014` — `QueryContextThenPredicate6799C`

Offset `0x6E814`; 76 bytes. Call 6A070; on nonzero call 6799C with saved context/argument; normalize result.

Historical registrations (1): 5497/main/0/371/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 373.

#### `libduel_eng:09eda060` — `Query678B8WhenOwnerRecordGateSet`

Offset `0x6E860`; 76 bytes. Read owner record gate at +10E4FC + owner*FAC; if nonzero call 678B8 with owner in a2, otherwise return 0.

Historical registrations (4): 5498/main/0/372/slot2; 6520/main/0/675/slot2; 6567/main/1/395/slot2; 5306/main/2/54/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 374, CSV 677, CSV 1162, CSV 1276.

#### `libduel_eng:09edb190` — `CompareSourceZoneAndContextQueries`

Offset `0x6F990`; 72 bytes. Query DF2F8(owner,zone), then 5BEB4(context); compare signed first result >= signed second result.

Historical registrations (4): 4750/main/3/15/slot2; 5653/main/3/91/slot2; 5655/main/3/92/slot2; 5781/main/3/102/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1413, CSV 1489, CSV 1490, CSV 1500.

#### `libduel_eng:09edb4e8` — `IsBothPlayerQuerySumPositive`

Offset `0x6FCE8`; 76 bytes. Call E8818 for owner then opponent; signed wrapping sum must be positive.

Historical registrations (1): 5679/main/0/424/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 426.

#### `libduel_eng:09edb534` — `QueryCardOnOwnersTurn`

Offset `0x6FD34`; 72 bytes. Require turn-player global equal source owner; B8C28(turn,card,0) must return signed value >=2.

Historical registrations (1): 5680/main/0/425/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 427.

#### `libduel_eng:09edb5e4` — `QueryOwnerAfterNonnegativeQuery`

Offset `0x6FDE4`; 72 bytes. Query E2D00(owner); if signed nonnegative reread source and query D8574(owner); normalize nonzero; else return 0.

Historical registrations (3): 5686/main/0/430/slot2; 5935/main/0/508/slot2; 6153/main/0/567/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 432, CSV 510, CSV 569.

#### `libduel_eng:09edb62c` — `QueryCardAfterContextGate`

Offset `0x6FE2C`; 72 bytes. Call 67844; on nonzero query B8C28(owner,context.cardId,0); normalize result.

Historical registrations (3): 5688/main/0/431/slot2; 6213/main/0/578/slot2; 6266/main/0/592/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 433, CSV 580, CSV 594.

#### `libduel_eng:09edba60` — `QueryEitherFixedCard`

Offset `0x70260`; 80 bytes. Query E950C(owner,5754); return 1 if nonzero; otherwise reread owner and query E950C(owner,5755), normalize.

Historical registrations (1): 5753/main/0/452/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 454.

### Group 4 — claim #118

#### `libduel_eng:09edca84` — `QueryContext6FB8CAfterOwnerGate`

Offset `0x71284`; 76 bytes. Query D8574(owner); if nonzero invoke 6FB8C with saved context/argument, otherwise return 0.

Historical registrations (4): 5757/main/0/455/slot2; 5907/main/0/496/slot2; 6270/main/0/594/slot2; 6581/main/0/697/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 457, CSV 498, CSV 596, CSV 699.

#### `libduel_eng:09edd8a4` — `TwoForEvent35OrOwnerQueryFive`

Offset `0x720A4`; 80 bytes. Event 35 yields 2; otherwise 49480(context,owner) must equal 5 to yield 2; else 0.

Historical registrations (1): 6056/main/0/536/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 538.

#### `libduel_eng:09ede294` — `OpposingRecordCountOneThroughThree`

Offset `0x72A94`; 80 bytes. Return whether opposing player record count word is in inclusive range 1–3.

Historical registrations (1): 6131/main/0/552/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 554.

#### `libduel_eng:09ede9f0` — `QuerySerialAfterContextGate`

Offset `0x731F0`; 80 bytes. Call 678B8; on nonzero extract serial bits 6–14 and query DEFA0(owner,serial); return signed nonnegative predicate.

Historical registrations (5): 6198/main/2/116/slot2; 6647/main/2/152/slot2; 6648/main/2/153/slot2; 6754/main/2/164/slot2; 6815/main/2/172/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1338, CSV 1374, CSV 1375, CSV 1386, CSV 1394.

#### `libduel_eng:09edf804` — `QueryOpponentCardAbsentInPhaseTwo`

Offset `0x74004`; 76 bytes. Require phase 2; query DA28C(opponent,4888); return true if zero.

Historical registrations (1): 6291/main/0/611/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 613.

#### `libduel_eng:09edfdc8` — `QueryContextAfterMatchingOwnerGate`

Offset `0x745C8`; 80 bytes. Query D8914(owner,owner); on nonzero call 67A50 with saved context/argument, otherwise return 0.

Historical registrations (3): 6818/main/0/759/slot2; 6368/main/1/367/slot2; 6341/main/2/127/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 761, CSV 1134, CSV 1349.

#### `libduel_eng:09edfe18` — `QueryContext705FCAfterOwnerGate`

Offset `0x74618`; 76 bytes. Query E2BB0(owner); on nonzero call 705FC with saved context/argument, otherwise return 0.

Historical registrations (1): 6342/main/3/164/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1562.

#### `libduel_eng:09edfe64` — `QueryContext67810ThenPredicate67844`

Offset `0x74664`; 76 bytes. Call 67810; on nonzero call 67844 with saved context/argument; normalize result.

Historical registrations (2): 6345/main/3/165/slot2; 6665/main/3/198/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1563, CSV 1596.

#### `libduel_eng:09edff14` — `TwoWhenContextAndCountAtLeastTwo`

Offset `0x74714`; 80 bytes. Call 67810; on nonzero call 49118 with saved context; return 2 if signed result >=2, else 0.

Historical registrations (1): 6354/main/3/166/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1564.

#### `libduel_eng:09ee0658` — `QueryContextAfterOwnerCardGate`

Offset `0x74E58`; 80 bytes. Query EA298(owner,context.cardId); on nonzero invoke 678B8 with saved context/argument; propagate result.

Historical registrations (1): 6410/main/2/132/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1354.

### Group 5 — claim #119

#### `libduel_eng:09ee06a8` — `AcceptUnlessEventFiveWithEmptyRecord`

Offset `0x74EA8`; 76 bytes. Return true unless event 5 with owner record count word equal to zero.

Historical registrations (1): 6417/main/1/374/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1141.

#### `libduel_eng:09ee0858` — `AcceptEvent35OrOwnerCardQueryThree`

Offset `0x75058`; 72 bytes. Event 35 returns 1; otherwise E1AB0(owner,6424) must equal 3.

Historical registrations (1): 6435/main/0/640/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 642.

#### `libduel_eng:09ee24dc` — `Query67810WhenOwnerRecordGateSet`

Offset `0x76CDC`; 76 bytes. Read owner record gate; if nonzero call 67810 with owner in a2, otherwise return 0.

Historical registrations (2): 5789/main/3/104/slot2; 6660/main/3/196/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1502, CSV 1594.

#### `libduel_eng:09ee2b38` — `IsSourceSlotWordNonzero`

Offset `0x77338`; 72 bytes. Read source slot word at +10E528 + owner*FAC + zone*20; normalize nonzero.

Historical registrations (2): 6685/main/1/419/slot2; 6704/main/1/429/slot2.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1186, CSV 1196.

#### `libduel_eng:09eecf30` — `RequestFixedWhenSerialBitClear`

Offset `0x81730`; 68 bytes. If serialFlags bit 2 clear, request C0AF4(owner,23,1); return 0.

Historical registrations (1): 4886/main/0/153/slot0.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 155.

#### `libduel_eng:09ef1130` — `RequestPayloadWhenSerialBitClear`

Offset `0x85930`; 68 bytes. If serialFlags bit 2 clear, request BE1CC(owner,payload low16); return 0.

Historical registrations (1): 5007/main/0/220/slot0.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 222.

#### `libduel_eng:09efd764` — `DispatchEvent15OrDefault`

Offset `0x91F64`; 68 bytes. Dispatch 7B33C for event 15, otherwise 7A2DC; propagate result.

Historical registrations (1): 5584/main/1/188/slot0.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 955.

#### `libduel_eng:09f06234` — `DispatchEventTwoOrDefault`

Offset `0x9AA34`; 68 bytes. Dispatch 7B748 for event 2, otherwise 79EA0; propagate result.

Historical registrations (1): 6101/main/1/304/slot0.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1071.

#### `libduel_eng:09f06278` — `DispatchEventFiveOrDefault`

Offset `0x9AA78`; 68 bytes. Dispatch 7B748 for event 5, otherwise 8EF2C; propagate result.

Historical registrations (2): 6103/main/1/305/slot0; 6104/main/1/306/slot0.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1072, CSV 1073.

#### `libduel_eng:09f06cc8` — `DispatchEvent25OrDefault`

Offset `0x9B4C8`; 68 bytes. Dispatch 93090 for event 25, otherwise 7B748; propagate result.

Historical registrations (1): 6167/main/1/323/slot0.

Registration evidence: historical `research/registration_records_tf1_eu.csv` CSV 1090.

## Validation and limitations

Run with your own EU ULES-00600 PRX (SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`):

```sh
python3 tools/test/tf1effects/extended_dispatch/compare.py /path/to/libduel_eng.prx --group all
```

Use `--group 1` through `--group 5` for an individual PR. Each group has ten registrations. Host C++17 builds with `-Wall -Wextra -Werror -O2`. Final combined run: 153,600 deterministic cases, all 935 instructions reached, no differences in final r2, SP or ordered native call traces (target, pre-call r2, SP, a0–a7). The harness executes original instructions with selected HI16 relocation at three 64 KiB-aligned modeled bases, including branch-likely and delay-slot behavior. It scripts native return values and alternates preserved arguments with deterministic caller-clobbering. Initial 600D8 dispatch mismatch corrected; test generation changed to cover event 18 with zero payload.

Not full equivalence: native callees, full relocation, all-register parity, native stack writes, actual Recomp integration, runtime replay, and composed swaps have not been verified. In particular a controlled-callee comparison is not proof of whole-engine correctness. Unknown native callee names and global meanings are readability debt, not gameplay assertions. The actual build/scanner and replay remain required before merge.

# EU player record and callback gates

Claims #123–125. EU ULES-00600, module base 0x09E6B800. Original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. Independent review of original instructions and historical function inventory, not US implementation. No game binary or generated game code included.

## Layout and ABI

The 24-byte activation context begins with raw card ID (+0, halfword), packed source (+2, halfword; owner bit 0, zone bits 1–5, event bits 6–11, group bits 12–13) and serial/flags (+4, halfword; serial bits 6–14). Byte +21 belongs to payload; only observed bits are named. Player record prefix at module+0x10E4EC, stride 0xFAC; life points +0, hand +0xC, deck +0x10, graveyard +0x14, unknown +0x1C. Turn/phase words at +0x111C60/+0x111C6C. This matches the upstream `duel_data.h` record definitions. All native helper offsets are module-relative and provisional caller-side labels. All non-leaves use a 16-byte guest stack frame; the wrapper preserves residual registers a4–a7 and explicitly restores original arguments where required. r2 at call entry is compared, not merely final result. No explicit guest writes outside stack save area; opaque callees may write. Pure leaves return only the observed r2 contract, not all caller-saved registers.

## Contracts and registration evidence

Historical registration tuples: `(card ID, registry family, group, index, field, CSV line)` from historical callback registry (`11_callback_registrations.csv`, derived from research/registration_records_tf1_eu.csv). Membership is structural, not proof of card rules. No internal function entry was present in the historical inventory for these catalog ranges.

### Group 1 — claim #123

**09ecb498 / +0x5FC98 — `RequestWhenGroupClear` (92 bytes)**

Call 5D938 with incoming registers; return 0 if zero. If source group bits 12–13 are clear, request C4F70(owner,zone,3,residual a3). Return 1 after successful gate even if no request.

Historical registrations: (5668, main, 0, 416, slot3, 418); (5668, main, 3, 97, slot3, 1495).

**09ed6c14 / +0x6B414 — `AcceptEventUnlessListedCard` (92 bytes)**

Return 1 outside event 35. For event 35 return 0 only for raw card IDs 6346,5792,5350.

Historical registrations: (5350, main, 0, 325, slot2, 327); (5792, main, 0, 465, slot2, 467); (6346, main, 0, 612, slot2, 614); (5032, main, 3, 22, slot2, 1420); (5707, main, 3, 99, slot2, 1497); (6113, main, 3, 134, slot2, 1532); (6487, main, 3, 183, slot2, 1581).

**09ed7e68 / +0x6C668 — `AcceptEventOrOpponentLifePoints` (92 bytes)**

Return 1 for event 35; otherwise check signed opponent LP >=3001.

Historical registrations: (5216, main, 0, 275, slot2, 277).

**09ed814c / +0x6C94C — `QueryOwnerWithHand` (88 bytes)**

If owner hand count is nonzero, call D8878(owner,1,residual a2,a3) and normalize nonzero; otherwise return 0. Call-entry r2 is hand count.

Historical registrations: (5247, main, 3, 35, slot2, 1433).

**09ed863c / +0x6CE3C — `DispatchAfterOwnerCriterion` (84 bytes)**

Call E243C(owner,relocated FC1A0,residual a2,a3). On nonzero restore original a0/a1, dispatch 6A070 and return its result; otherwise 0.

Historical registrations: (5286, main, 0, 304, slot2, 306).

**09ed94c4 / +0x6DCC4 — `IsOpponentTurnEvent25ClearPayload` (88 bytes)**

Return 1 only when turn player equals opponent, event is 25 and payload byte +21 bit 2 is clear.

Historical registrations: (5404, main, 0, 348, slot2, 350).

**09ed951c / +0x6DD1C — `QueryOpponentGraveyard` (96 bytes)**

If opponent graveyard count is nonzero, call D8914(owner,opponent,residual a2,a3) and normalize nonzero. Call-entry r2 is the graveyard count.

Historical registrations: (5405, main, 0, 349, slot2, 351).

**09ed957c / +0x6DD7C — `LowLifePointsOutsideOwnerTurn` (88 bytes)**

Return 2 if signed owner LP <=1000 and turn player differs from owner; otherwise 0.

Historical registrations: (5406, main, 0, 350, slot2, 352).

**09edb1d8 / +0x6F9D8 — `DispatchWithNonemptyOwnerDeck` (84 bytes)**

If owner deck count >=1, dispatch 6F990 with original a0/a1, owner as a2, residual a3; r2 is deck count. Otherwise return 0.

Historical registrations: (5658, main, 3, 94, slot2, 1492).

**09edb330 / +0x6FB30 — `QueryMissingCardWhenDeckNonempty` (92 bytes)**

If owner deck count is nonzero, query DADC0(owner,11,raw card ID,owner); return 1 if zero, else 0. Empty deck returns 0.

Historical registrations: (5670, main, 0, 418, slot2, 420).

### Group 2 — claim #124

**09edbc50 / +0x70450 — `OpponentLifePointsLead2000` (84 bytes)**

Return 1 if signed opponent LP >= signed(owner LP +2000 modulo 2^32).

Historical registrations: (5793, main, 0, 466, slot2, 468).

**09edc364 / +0x70B64 — `AcceptEventOrRecordCount` (84 bytes)**

Return 1 for event 35 or unsigned owner record +1C >=7. Field meaning provisional.

Historical registrations: (5841, main, 0, 477, slot2, 479).

**09edc63c / +0x70E3C — `GraveyardMeetsCardThreshold` (92 bytes)**

Compare unsigned owner graveyard count to 30 for ID 5852, 15 for ID 5360, otherwise 1.

Historical registrations: (5360, main, 0, 331, slot2, 333); (5852, main, 0, 485, slot2, 487).

**09edcde8 / +0x715E8 — `OpponentLifePointsLead7000` (84 bytes)**

Return 1 if signed opponent LP >= signed(owner LP +7000 modulo 2^32).

Historical registrations: (5916, main, 0, 505, slot2, 507).

**09edcfc8 / +0x717C8 — `DispatchWithThreeOwnerDeckCards` (88 bytes)**

If owner deck count >=3, dispatch 71864 with owner as a2 and count as r2; preserve other args and return result. Otherwise 0.

Historical registrations: (5960, main, 3, 119, slot2, 1517).

**09edd84c / +0x7204C — `DispatchWithFourOwnerDeckCards` (88 bytes)**

If owner deck count >=4, dispatch 678B8 with owner as a2 and count as r2; preserve other args and return result. Otherwise 0.

Historical registrations: (6055, main, 0, 535, slot2, 537).

**09ede2e4 / +0x72AE4 — `OpponentHasHandOrDeck` (92 bytes)**

Return 1 if opponent hand or deck count is nonzero.

Historical registrations: (6132, main, 0, 553, slot2, 555).

**09ee04c8 / +0x74CC8 — `QueryOpponentBattleCoordinate` (88 bytes)**

If turn player differs from owner and phase=3, call E2F08(owner,owner,zone,residual a3), with r2=source byte <<26. Return result; otherwise 0.

Historical registrations: (6406, main, 3, 171, slot2, 1569).

**09ee079c / +0x74F9C — `DispatchAfterNonnegativeOwnerQuery` (84 bytes)**

Call E93F0(owner,4837,residual a2,a3); if signed result >=0 restore original a0/a1, dispatch 67A50 and return result. Otherwise 0.

Historical registrations: (6431, main, 0, 636, slot2, 638).

**09ee0a2c / +0x7522C — `QueryOwnerWithOpponentDeck` (96 bytes)**

If opponent deck count nonzero, query D8574(owner,residual a1..a3) and normalize nonzero; r2 is deck count. Otherwise 0.

Historical registrations: (6447, main, 0, 652, slot2, 654).

### Group 3 — claim #125

**09ee0fe8 / +0x757E8 — `DispatchWithTwoOpponentDeckCards` (96 bytes)**

If opponent deck count >=2, dispatch 67910 with owner (not opponent) as a2, count as r2; preserve other args and return result. Otherwise 0.

Historical registrations: (6468, main, 0, 657, slot2, 659).

**09ee29e0 / +0x771E0 — `DispatchAfterCriterionAtLeastThree` (92 bytes)**

Call E243C(owner,relocated FC328,residual a2,a3); if signed result >=3 restore original a0/a1, dispatch 67810 and return result. Otherwise 0.

Historical registrations: (6686, main, 3, 199, slot2, 1597).

**09ee2d10 / +0x77510 — `DispatchAfterSerialQuery` (92 bytes)**

Query DEFA0(owner,serial bits 6–14,residual a2,a3); if signed result >=0 restore original a0/a1, dispatch 67910 and return result. Otherwise 0.

Historical registrations: (6756, main, 2, 165, slot2, 1387).

**09ee33b0 / +0x77BB0 — `DispatchWhenCoordinateCardPresent` (88 bytes)**

Query DADC0(owner,zone,raw card ID,residual a3); on nonzero dispatch 709BC with restored a0/a1 and residual a2..a7. Otherwise 0.

Historical registrations: (6803, main, 1, 449, slot2, 1216).

**09ee34c8 / +0x77CC8 — `QueryBothCriteria` (76 bytes)**

Call 491C8(context,relocated 54AF4,residual a2,a3); on nonzero call 491C8(context,relocated 52BA8,residual a2,a3). Normalize second result. Otherwise 0.

Historical registrations: (6810, main, 0, 754, slot2, 756).

**09ee3514 / +0x77D14 — `DispatchWhenCoordinateCardAbsent` (92 bytes)**

Query DADC0(owner,zone,raw card ID,residual a3); on zero dispatch 67810 with restored a0/a1 and residual a2..a7. Otherwise 0.

Historical registrations: (6816, main, 3, 213, slot2, 1611).

**09ee3570 / +0x77D70 — `DispatchEvent8OpposingPayload` (88 bytes)**

Only if event 8 and payload byte +21 bit 1 differs from owner, call 6799C with incoming args and owner in r2, return result. Otherwise 0.

Historical registrations: (6817, main, 0, 758, slot2, 760).

**09ee35c8 / +0x77DC8 — `QueryOwnerEndPhase` (88 bytes)**

Only if owner is turn player and phase=5, query E1B00(owner,6823,residual a2,a3) with r2=5; return 1 for signed positive result. Otherwise 0.

Historical registrations: (6824, main, 0, 763, slot2, 765).

**09ef74a0 / +0x8BCA0 — `RequestCardWithOptionalSerial` (80 bytes)**

Call C04EC(owner,raw card ID,1,serial bits 6–14 if ID 5346 else 0); always return 0.

Historical registrations: (5280, main, 0, 303, slot0, 305); (5346, main, 0, 323, slot0, 325); (5394, main, 0, 340, slot0, 342); (5575, main, 0, 394, slot0, 396); (5618, main, 0, 408, slot0, 410); (5797, main, 0, 470, slot0, 472); (6149, main, 0, 566, slot0, 568); (6224, main, 0, 587, slot0, 589); (6538, main, 0, 682, slot0, 684); (6584, main, 0, 700, slot0, 702); (5524, main, 2, 73, slot0, 1295); (6314, main, 2, 124, slot0, 1346); (6662, main, 3, 197, slot0, 1595).

**09f06b18 / +0x9B318 — `DispatchThenRequestCoordinateCard` (68 bytes)**

Call 79CE4 with incoming args; then request C16C8(owner,zone,raw card ID,1) from saved context with residual a4..a7. Return 0.

Historical registrations: (6146, main, 1, 317, slot0, 1084).

## Reproduction and scope

`python3 tools/test/tf1effects/player_gates/compare.py /path/to/libduel_eng.prx --group 1` (or 2, 3, all). Build: C++17 `-Wall -Wextra -Werror -O2`. 3 modeled module bases, 1024 cases per function/base, all 64 events, both owners, independent record fields, edge signed values, selected card IDs and deterministic argument clobbering. Original MIPS instructions are read from the locally owned PRX. Selected HI16 relocation entries and delay slots modeled; native callees are controlled doubles. Compared final r2, SP and ordered call trace (target, r2, SP, a0–a7).

Final run: 92,160 comparisons, 659/659 distinct instructions reached, zero observed differences. First run caught two incorrect criterion offsets (FC1A0 and FC328, corrected) and missing branch-delay coverage on a card-ID exclusion; test cases expanded. A further run independently varied every relevant player record count. See validation log.

Limitations: not exhaustive proof, no full register or stack-memory parity, real callee composition, arbitrary guest memory mutations, complete relocation, full-tree scanner, real-header/full build or game/plugin replay. Do not mark runtime verified.

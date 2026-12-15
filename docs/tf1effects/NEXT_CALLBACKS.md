# EU effect callback contracts — next batch

Claims #120–122; 30 functions on ULES-00600 EU, module base 0x09E6B800. The functions were selected from the private historical registry and the live upstream index, not from a US implementation. Original PRX SHA-256: `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original binary or translated game code is included.

## Shared ABI and evidence

`a0` is a guest context pointer for these callbacks; `a1` and other registers may have independent meanings. Context +0 is a raw 16-bit card ID; +2 is the packed source halfword (owner bit 0, zone bits 1–5, event bits 6–11), +4 is the halfword containing the 9-bit serial at bits 6–14. The meaning of the additional source and payload bits remains provisional. Byte views preserve original access widths for +2, +3, +21 and +22. All non-leaves use a 16-byte guest stack frame and explicitly preserve the relevant original `r2` at native call entry. When a contract says a call sets only selected arguments, all others remain the residual register values, not zero. The test doubles deliberately clobber a0–a7 in half the cases. No explicit guest writes outside the native stack frame occur in these swaps; opaque callees can have their own effects. Named helper offsets describe caller-side use; they are not claims of complete callee semantics. `owner` and `opponent` are 0/1 and 1-owner. All comparisons are 32-bit signed unless stated otherwise; normalization gives 0/1. All callee addresses below are relative to the module base.

## Per-function contracts and historical registrations

Each registration tuple is `(card ID, registry family, group, index, field, CSV line)`, from `research/registration_records_tf1_eu.csv` in the historical research. Registry attribution is structural, not a proof of card rules. The indexed inventory is `01_master_function_inventory.csv`. No secondary entry inside the selected catalog ranges was found in that inventory; uncatalogued entries are not excluded by this check alone.

### Group 1 — claim #120

**09ec33c0 / +0x57BC0 — `CheckGateThenQueryWithZeroFourth`**

Call 5A540 with incoming args. If zero return zero; otherwise restore original a0–a2, set a3=0, query E8290 and normalize nonzero.

Historical registrations (2): (5895, main, 3, 114, slot1, 1512); (6376, main, 3, 167, slot1, 1565).

**09ec4028 / +0x58828 — `CheckGateThenRestoreThreeArguments`**

Call E80AC. If zero return zero. Otherwise restore a0–a2, retain residual a3–a7, dispatch 5887C and return its result.

Historical registrations (1): (6106, main, 3, 131, slot1, 1529).

**09ec7c40 / +0x5C440 — `RequestPositiveOwnerCountUnlessEvent35`**

Unless event 35, call 5BAB8; if signed count >0 call 2DD64(owner,count,0,0). Always return 1.

Historical registrations (38): (4856, main, 0, 131, slot3, 133); (4862, main, 0, 137, slot3, 139); (4897, main, 0, 162, slot3, 164); (4902, main, 0, 167, slot3, 169); (5217, main, 0, 276, slot3, 278); (5232, main, 0, 281, slot3, 283); (5542, main, 0, 383, slot3, 385); (5544, main, 0, 385, slot3, 387); (5549, main, 0, 389, slot3, 391); (5575, main, 0, 394, slot3, 396); (5609, main, 0, 401, slot3, 403); (5688, main, 0, 431, slot3, 433); (5798, main, 0, 471, slot3, 473); (6046, main, 0, 530, slot3, 532); (6149, main, 0, 566, slot3, 568); (6212, main, 0, 577, slot3, 579); (6213, main, 0, 578, slot3, 580); (6216, main, 0, 580, slot3, 582); (6217, main, 0, 581, slot3, 583); (6225, main, 0, 588, slot3, 590); (6266, main, 0, 592, slot3, 594); (6279, main, 0, 602, slot3, 604); (6286, main, 0, 609, slot3, 611); (6445, main, 0, 650, slot3, 652); (6574, main, 0, 692, slot3, 694); (6582, main, 0, 698, slot3, 700); (6619, main, 0, 704, slot3, 706); (6722, main, 0, 736, slot3, 738); (6811, main, 0, 755, slot3, 757); (5553, main, 3, 70, slot3, 1468); (5556, main, 3, 72, slot3, 1470); (5625, main, 3, 86, slot3, 1484); (5626, main, 3, 87, slot3, 1485); (5628, main, 3, 88, slot3, 1486); (5660, main, 3, 95, slot3, 1493); (6414, main, 3, 173, slot3, 1571); (6483, main, 3, 181, slot3, 1579); (6643, main, 3, 194, slot3, 1592).

**09ec7ed4 / +0x5C6D4 — `DispatchResolvedSerialToC388C`**

Resolve context serial bits 6–14 via DF088(owner,serial). On signed nonnegative index call C388C(owner,index). Always return 1.

Historical registrations (5): (4064, main, 2, 1, slot3, 1223); (4431, main, 2, 8, slot3, 1230); (5524, main, 2, 73, slot3, 1295); (6044, main, 2, 105, slot3, 1327); (6752, main, 2, 162, slot3, 1384).

**09ec82dc / +0x5CADC — `RequestCardWhenGateIsNegative`**

Call 5C4D8; if signed negative invoke C04EC(owner,cardId,1,0). Return original gate result, including negative values.

Historical registrations (2): (4481, main, 2, 11, slot3, 1233); (6603, main, 2, 150, slot3, 1372).

**09ec93ac / +0x5DBAC — `RequestCoordinateCardThenDispatch`**

Call C14B4(owner,zone,cardId,4,0), then 5C3F8 with original a0/a1 and residual args. Return second result.

Historical registrations (1): (5031, main, 3, 21, slot3, 1419).

**09ec9790 / +0x5DF90 — `RequestCoordinateOrHandCard`**

If source byte +3 bits 4–5 equal 2 call C16C8(owner,11,cardId,0); otherwise CA7A4(owner,zone). Always return 1.

Historical registrations (8): (5193, main, 2, 46, slot3, 1268); (5196, main, 2, 47, slot3, 1269); (5202, main, 2, 48, slot3, 1270); (5207, main, 2, 49, slot3, 1271); (5193, main, 3, 27, slot3, 1425); (5196, main, 3, 29, slot3, 1427); (5202, main, 3, 30, slot3, 1428); (5207, main, 3, 32, slot3, 1430).

**09eca744 / +0x5EF44 — `RequestPositiveOwnerCountUnlessEvent35FlagOne`**

Unless event 35, call 5BE3C; if signed count >0 call 2DDDC(owner,count,0,1). Always return 1.

Historical registrations (1): (5354, main, 0, 327, slot3, 329).

**09ecb79c / +0x5FF9C — `DispatchResolvedSerialToC3B18`**

Resolve serial via DF088(owner,serial); on signed nonnegative index call C3B18(owner,index). Always return 1.

Historical registrations (3): (5514, main, 2, 71, slot3, 1293); (5775, main, 2, 86, slot3, 1308); (6004, main, 2, 98, slot3, 1320).

**09ecbaa4 / +0x602A4 — `RequestFixedCardOnExactGateOne`**

Call 5C4D8; only exact result 1 calls C14B4(owner,zone,5835,2,0). Return gate result unchanged.

Historical registrations (6): (5835, main, 1, 240, slot3, 1007); (6115, main, 1, 312, slot3, 1079); (6182, main, 1, 326, slot3, 1093); (6241, main, 1, 338, slot3, 1105); (6612, main, 1, 408, slot3, 1175); (6803, main, 1, 449, slot3, 1216).

### Group 2 — claim #121

**09ed30b8 / +0x678B8 — `QueryOwnerAdjustedBySourceBit`**

XOR owner with source byte +3 bit 6. Query 6779C(context,adjustedOwner); if nonzero query D8574(adjustedOwner), normalize nonzero; else return zero.

Historical registrations (9): (5632, main, 0, 415, slot2, 417); (6443, main, 0, 648, slot2, 650); (5509, main, 1, 172, slot2, 939); (5525, main, 1, 182, slot2, 949); (5589, main, 1, 191, slot2, 958); (6565, main, 1, 393, slot2, 1160); (6711, main, 1, 430, slot2, 1197); (6089, main, 2, 109, slot2, 1331); (6092, main, 2, 110, slot2, 1332).

**09ed3f64 / +0x68764 — `QueryCoordinateCardOnEventTwo`**

Event 2 calls DAFF0(owner,zone,cardId); other events call 6C8C0 with incoming args. Return selected callee result.

Historical registrations (2): (4742, main, 1, 39, slot2, 806); (6589, main, 1, 396, slot2, 1163).

**09ed47b8 / +0x68FB8 — `CheckBothOwnersThenPositiveCardQuery`**

Query D8914(owner,opponent); on nonzero call B8C28(owner,cardId,0), return signed result >0; else zero.

Historical registrations (6): (4845, main, 0, 120, slot2, 122); (5397, main, 0, 343, slot2, 345); (5248, main, 1, 104, slot2, 871); (5826, main, 1, 237, slot2, 1004); (6204, main, 1, 333, slot2, 1100); (6550, main, 1, 391, slot2, 1158).

**09ed62b4 / +0x6AAB4 — `CheckOwnerCountThenCardQuery`**

Query E98CC(owner). If signed count >=5 call B8C28(owner,cardId,0) and normalize nonzero; else zero.

Historical registrations (2): (4953, main, 0, 197, slot2, 199); (6511, main, 0, 667, slot2, 669).

**09ed74b0 / +0x6BCB0 — `CheckFixedCardNonpositiveUnlessEvent35`**

Event 35 returns zero; otherwise query E0F04(5106), and if signed result <=0 query D8574(owner) and normalize nonzero.

Historical registrations (2): (5131, main, 0, 246, slot2, 248); (5539, main, 0, 380, slot2, 382).

**09ed79b8 / +0x6C1B8 — `QueryOpponentThenOwnerForDoubleResult`**

Query 49480(context,opponent) then, if nonzero, 49480(context,owner). Return 2 iff both nonzero, else zero.

Historical registrations (4): (5162, main, 0, 253, slot2, 255); (5168, main, 0, 255, slot2, 257); (5296, main, 0, 307, slot2, 309); (5736, main, 0, 444, slot2, 446).

**09ed8950 / +0x6D150 — `QueryOwnerThenContextForDoubleResult`**

Query D8574(owner); on nonzero query 67A50 with saved a0/a1. Return 2 iff both nonzero, else zero.

Historical registrations (1): (5313, main, 0, 311, slot2, 313).

**09ed96c4 / +0x6DEC4 — `QueryCoordinateCountAtLeastTwoThenDispatch`**

Query DF1D4(owner,zone); if signed result >=2 dispatch 6F2FC with saved a0/a1 and return result; else zero.

Historical registrations (1): (5417, main, 3, 55, slot2, 1453).

**09eda250 / +0x6EA50 — `CheckPayloadBitsAfterContextQuery`**

Query 6E984; return 1 iff nonzero and context byte +22 bit 1 set and byte +21 bit 6 clear; otherwise zero.

Historical registrations (1): (5522, main, 1, 180, slot2, 947).

**09eda5c0 / +0x6EDC0 — `QueryOwnerDuringStandby`**

Only if turn-player equals owner and phase equals 1, call 67844 and return result; otherwise zero.

Historical registrations (1): (5549, main, 0, 389, slot2, 391).

### Group 3 — claim #122

**09eda8e0 / +0x6F0E0 — `QueryOpposingPayloadOwnerOnEventSixOrSeven`**

Only events 6/7 and payload byte +21 bit 1 different from owner call 678B8; return its result or zero.

Historical registrations (1): (5574, main, 0, 393, slot2, 395).

**09edaa58 / +0x6F258 — `CheckCoordinateSentinelThenNonnegativeOwnerQuery`**

Query DA7EC(owner,zone,0); only low 16 bits equal 0xFFFF permit E381C(owner); return signed result >=0; else zero.

Historical registrations (1): (5592, main, 3, 81, slot2, 1479).

**09edb48c / +0x6FC8C — `CompareOwnerAndContextQueriesUnlessEvent35`**

Event 35 returns 1. Otherwise compare signed E8818(owner) >= signed 5BEB4(context).

Historical registrations (1): (5677, main, 0, 423, slot2, 425).

**09edb71c / +0x6FF1C — `CheckOwnerHandCardThenDispatch`**

Query DADC0(owner,11,cardId); if nonzero dispatch 678B8 with original a0/a1; else zero.

Historical registrations (1): (5722, main, 0, 433, slot2, 435).

**09edb958 / +0x70158 — `CheckOwnerThenOpponentContextCount`**

Query D8574(owner); if nonzero query 6779C(context,opponent), return signed result >=3; else zero.

Historical registrations (1): (5738, main, 0, 446, slot2, 448).

**09edc698 / +0x70E98 — `CheckOpponentCountThenOwnerCountBelowSix`**

Query E2290(opponent); only signed result <6 permits E2290(owner), return signed result <6; else zero.

Historical registrations (1): (5855, main, 0, 487, slot2, 489).

**09edd628 / +0x71E28 — `CheckOwnerCardResultThreeThenContextCount`**

Query E1AB0(owner,cardId); only exact 3 permits 49118(context), return signed result >=2; else zero.

Historical registrations (1): (6032, main, 3, 125, slot2, 1523).

**09eddd6c / +0x7256C — `CheckFixedCoordinateCardThenDispatch`**

Query DADC0(owner,zone,6098); if nonzero dispatch 7263C with original a0/a1; else zero.

Historical registrations (3): (6098, main, 1, 302, slot2, 1069); (6099, main, 1, 303, slot2, 1070); (6106, main, 1, 308, slot2, 1075).

**09ede62c / +0x72E2C — `CheckFixedCoordinateCardThenDispatchAlternate`**

Query DAFF0(owner,zone,6164); if nonzero dispatch 7263C with original a0/a1; else zero.

Historical registrations (1): (6164, main, 1, 322, slot2, 1089).

**09edf24c / +0x73A4C — `CheckOwnerThenQueryOwnCoordinate`**

Query D8574(owner); on nonzero query E2F08(owner,owner,zone), normalize nonzero; else zero.

Historical registrations (1): (6237, main, 3, 145, slot2, 1543).

Total: 108 registration cells.

## Reproduction and limits

From a checkout containing all three groups, run:

    python3 tools/test/tf1effects/next_callbacks/compare.py /path/to/libduel_eng.prx --group all

For a single PR use `--group 1`, `--group 2`, or `--group 3`, respectively. The original-instruction model uses selected HI16 relocations at bases 0, 0x10000, 0x30000 and explicit branch-delay execution. The C++ harness uses controlled native callees and compares final r2, SP, and the ordered callee/entry r2/SP/a0–a7 traces. All 30 functions were tested on 3,072 deterministic cases each; 92,160 comparisons, 670/670 native instruction addresses reached, zero observed differences. The initial run identified 34 mismatches due to extracting payload byte +21 bit 0 instead of bit 1 in 0x6F0E0. Corrected and rerun. The final rerun also uses byte-width reads in the C++ views. See `next_callbacks_validation.txt`.

This is not whole-game equivalence: full relocation, real callee side effects, arbitrary registers and memory, composition, full-tree scanner, actual Recomp compilation and vanilla/plugin replay remain unverified. Address-derived helper names remain a documented readability debt until the relevant native contracts are established.

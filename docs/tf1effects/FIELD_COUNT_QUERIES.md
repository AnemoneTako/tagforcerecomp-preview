# EU field counts and predicates

Coordination claim [#72](https://github.com/SLADJANDROO/tagforce-decomp/issues/72). Independent EU ULES-00600 original PRX review, SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original binary, generated code or US implementation code is included.

| EU address | Offset | Size | Contract |
|---|---|---:|---|
| `09F4CBE4` | `E13E4` | 64 | CountActiveAcrossPlayers(criterion): call +E1220 for players 0 and 1, in order, and return the sum with word wrap. |
| `09F4D0D4` | `E18D4` | 104 | MinimumNonzeroAcrossPlayers(criterion): call +E1718 twice, even if the first result is zero. Zero is missing; otherwise return the signed minimum. |
| `09F4D2B8` | `E1AB8` | 72 | CountCriterionAcrossPlayers(criterion): sum +E193C for both players, passing a2=0xFFFFFFFF (no exclusion) to each call. |
| `09F4D840` | `E2040` | 116 | CountFieldImportedProperty(player,property): count nonzero +DF5F4 responses over positions 0..10 inclusive. Pass original player and full property. |
| `09F4D8B4` | `E20B4` | 136 | CountUnprotectedFieldImportedProperty: same iteration; invoke +E415C only after a nonzero property result, count when secondary gate returns zero. |
| `09F4DA6C` | `E226C` | 36 | HasFieldCard12BE(player): search through +E0988 for card ID 0x12BE and return 1 exactly when the result is signed nonnegative. |
| `09F4DE28` | `E2628` | 120 | CountMonsterSlotFields(player,field08,field06): count nonempty slots 0..4, require equality of both raw halfwords at +8 and +6, compared against full requested words. |
| `09F4DEA0` | `E26A0` | 108 | CountMonsterSlotField08(player,value): same slots, require only +8 equality. |
| `09F4DF0C` | `E270C` | 108 | CountMonsterSlotField06(player,value): same slots, require only +6 equality. |
| `09F4F450` | `E3C50` | 108 | CountFaceDownSpellTrapSlots(player): count occupied slots 5..9 whose +8 halfword is zero. Field Spell position 10 is excluded. |

Storage access masks player to bit zero; wrapper calls that use the player's original argument do not. Occupied means low13 descriptor ID is nonzero. The raw +6/+8 halfwords are deliberately not normalized to Boolean; their wider meaning is not claimed beyond the documented field predicates. Counts by imported property preserve the helper's policy and hook boundary, rather than substituting an ID comparison. No memory writes were observed in the direct readers; calls in the other wrappers may have effects not represented by this harness. No new runtime verification flags are asserted.

## Validation

3,840 isolated original-instruction/C++ comparisons at two modeled guest bases, zero differences in compared r2, stack balance, ordered a0–a3 native calls and CRC32 of the duel-state/scratch fixture. All 243 instructions were reached. C++17 host test-double compilation passed `-Wall -Wextra -Werror -O2`. Fixtures cover both players, high player bits, zero/negative/minimum criteria, word overflow, mixed predicate outcomes, zero IDs, raw slot values and empty/nonempty zones. The shared harness extends the prior zone-storage decoder with XORI and uses the existing descriptor fixture layout. Native callees have controlled results; full PRX relocation, register side effects, arbitrary callee mutations and runtime/plugin equivalence are not established. The full Recomp build, official full-tree registration scan and vanilla/TF3Cards replay remain pending.

```sh
python3 tools/test/tf1effects/query_counts/compare.py /path/to/libduel_eng.prx --group field
```

Historical independent research references: `NATIVE_STATE_QUERY_HELPERS.md` and `NATIVE_STAT_OUTPUT.md` (including +E3C50). They are provenance in the private archive, not additional files claimed to exist here. This batch's evidence is the newly executed original EU instruction comparisons.

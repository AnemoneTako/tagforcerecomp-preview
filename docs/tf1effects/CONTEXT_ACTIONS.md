# EU context mutation and choice dispatch (claim #127)

Ten registered EU entries (880 bytes), independently rewritten from the original ULES-00600 module. Absolute addresses use module base `0x09E6B800`; all called routines below are relative offsets. Names for called routines are provisional caller-side contracts, not claims about their complete gameplay semantics. No game binary or generated code is included.

## Layout and ABI

`ActionContext` is a 24-byte view of the shared `EffectContext`. The source low byte at +2 supplies owner bit 0 and zone bits 1–5. Card ID is a halfword at +0; +8, +10 and +12 are halfword fields, and +20 is a word (read as a halfword in the opponent resolver). The exact semantic identity of the +8/+10 values remains unresolved; names describe observed use. Each callback maintains a 16-byte guest stack frame across calls. `contextCall` forwards residual a4–a7. The code preserves the observed r2 at the native call boundary and re-reads context fields after calls rather than assuming they are immutable. The host comparison verifies the order and width of observed context writes, not arbitrary guest memory or stack-save contents.

## Entry contracts and historical registration

Historical registration source: `11_callback_registrations.csv` from the private contribution inventory. Each tuple below is (card ID, main table group, index, field, CSV line). Associations are discovery evidence, not proof of card rules. The inventory contains no secondary entry inside any selected function.

| EU address / offset | Registration | Observed behavior |
|---|---|---|
| 09ecb404 / 5FC04 | 5614, 3, 85, slot3, 1483 | Call DF1D4(owner, zone); store low 16 bits of result at +10. Re-read source; call CA9D0(context, owner, zone). Return 1. |
| 09ecce0c / 6160C | 6160, 3, 135, slot3, 1533 | Call CA7A4(owner, zone); re-read source, call DF1D4(owner, zone), write low 16 bits at +8. Return 1. |
| 09ece190 / 62990 | 6410, 1, 373, slot3, 1140 | Call DB098(owner, 11, card ID); store full return at +20. Re-read source and ID, call C16C8(owner, 11, card ID, 0). Return 1. |
| 09ecf3e4 / 63BE4 | 6797, 3, 211, slot3, 1609 | Like 6160C, but second callee is DF368. Return 1. |
| 09ed8e40 / 6D640 | 5343, 0, 320, slot2, 322 | Set +10 to 1; call 49118. If zero return 0 leaving that write intact. Otherwise set +10 to 0; call 49118 again with saved context; return 2 iff nonzero. |
| 09ee1a4c / 7624C | 6543, 0, 686, slot2, 688 | If a1 is null return 0; otherwise call FC0F0 with secondary card ID. Only if return is 23, call DCC04 with saved secondary context and normalize its result to 0/1. |
| 09efa150 / 8E950 | 5404, 0, 348, slot0, 350 | Read low halfword at +20; call DF088(opponent, payload & 511). Only if signed return >=0, call C37E8(opponent, result, 1). Return 0. |
| 09efe9e4 / 931E4 | 5662, 1, 205, slot0, 972 | If +12 is 1 call 780D8 with context and a1=2. If 2 call BEFEC(opponent, 2, 1). Otherwise no call. Return 0 in all cases. |
| 09f006e8 / 94EE8 | 5765, 1, 222, slot0, 989 | If +12 is 1 call 9D4FC with incoming arguments and propagate its return. If 2 call BEFEC(opponent, 1, 1), then return 0. Otherwise return 0. |
| 09f078b4 / 9C0B4 | 6209, 2, 118, slot0, 1340 | If +12 is 1 call BEBFC(owner, 1). If 2 call 2DE4C(opponent, 1, 1). Return 0. |

## Validation and reproduction

Run from the repository root with a locally owned EU PRX whose SHA-256 is `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`:

```
python3 tools/test/tf1effects/context_actions/compare.py /path/to/libduel_eng.prx
```

The deterministic bounded reference interpreter decodes the original MIPS instructions, including branch-likely and delay-slot behavior. A C++17 host harness uses controlled callees with scripted results and optional deterministic argument-register clobbering. It compares final r2, SP, ordered callee targets and incoming r2/SP/a0–a7, plus snapshots of context fields +8/+10/+20 at each native call and final return. Cases vary both owners, all event codes, randomized zones, signed edge returns, nullable secondary context and choice values. Three modeled bases: 0, 0x10000, 0x30000.

30,720 comparisons, 220/220 distinct instructions reached, zero observed differences; see `context_actions_validation.txt`. Host compilation: C++17, `-Wall -Wextra -Werror -O2`. First run caught 456 mismatches at 94EE8 (choice one propagates callee result), corrected and rerun. The warning-as-error build also caught misleading indentation, corrected.

Limitations: controlled callees do not execute gameplay; arbitrary memory effects and caller-clobbered non-argument registers are not modeled. Only the listed context fields are compared; this is not full-memory equivalence. Real-header/full Recomp build, upstream scanner and vanilla/plugin gameplay replays remain pending. No broader semantic claim is made for the opaque callees.

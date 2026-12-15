# EU serial and owner dispatch callbacks

Claim: SLADJANDROO/tagforce-decomp#126. Ten functions, 844 bytes of original EU text. Module base 0x09E6B800; all callee offsets below are module-relative. Evidence: historical `research/registration_records_tf1_eu.csv`, `01_master_function_inventory.csv` and original EU instruction review. Historical registrations establish associations, not complete card-effect semantics. No additional entry within these ten catalog extents was found in the historical inventory.

## Shared calling contract

`DispatchContext` exposes the packed source halfword at +2 (owner bit 0 and event bits 6–11), serial/flags at +4 (serial bits 6–14), and two observed selectors at +10 and +12. The unknown bytes are deliberately unnamed. The selectors' meanings are not generalized beyond their observed comparisons. All callbacks have a 16-byte guest stack frame while calling native helpers. The original callees remain policy boundaries. For chained queries, a0/a1 are restored only as indicated; residual argument registers are forwarded, and the incoming r2 at each callee is preserved. These implementations assume valid context objects; where native code reads a byte for owner/flag extraction, the C++ typed view reads the containing halfword, so fault behavior on invalid/truncated objects is not claimed equivalent. No explicit guest data writes occur in these callbacks outside native stack save slots; callees can have their own effects.

| EU address | Offset | Recovered behavior | Historical registry tuple (card ID, group, index, slot; CSV line) |
|---|---|---|---|
| 09ec3420 | 57C20 | Context halfword +10 equal to 5897 selects 52BA8, 5894 selects 508A8, otherwise 51340. r2 on call is 5897 for the first case, 5894 otherwise; propagate callee result. | 5896,3,115,slot1;1513 |
| 09ef89bc | 8D1BC | Halfword +12: 1 selects 79CE4, 2 selects 7835C, any other value returns zero; r2 carries selector for the call. | 5344,0,321,slot0;323 |
| 09ef50cc | 898CC | Query DEFA0 with owner and nine-bit serial from +4. r2 holds serialFlags shifted left 17. On signed negative result return zero; otherwise dispatch 79CE4 with saved context and secondary argument. | 5209,2,50,slot0;1272 |
| 09efb8b8 | 900B8 | Same serial query and signed gate as 898CC, but dispatch 7B33C. | 5489,2,70,slot0;1292 |
| 09ef16d8 | 85ED8 | C04EC receives opposing owner, context card ID, mode 0x21 if opponent owns current turn else 0x11, and zero. r2 carries mode at call; return zero. | 5041,1,79,slot0;846 / 5933,1,264,slot0;1031 |
| 09f0962c | 9DE2C | C04EC receives opposing owner, context card ID, mode 0x31 if source owner owns current turn else 0x21, and zero. r2 carries mode at call; return zero. | 6357,0,622,slot0;624 |
| 09f02634 | 96E34 | If serial/flags bit 2 is set, return zero. Otherwise call 4901C with incoming arguments and r2=0, then CA528 with saved context, first result, zero, residual a3..a7. Return zero. | 5858,0,490,slot0;492 |
| 09f02fa8 | 977A8 | Call BD2B0 twice with source owner then opposing owner, a1=0 both times. Read source again after first call. First call r2 is raw source low byte; second r2=1. Return zero. | 5916,0,505,slot0;507 |
| 09f5d890 | F2090 | E366C receives owner and other incoming arguments, r2=raw source low byte. If nonzero return zero; if zero dispatch 93D38 with saved context and secondary argument. | 6603,2,150,slot0;1372 |
| 09f5fc1c | F441C | Event 5 dispatches F4460, other events dispatch 79EA0; both receive original arguments and r2=5. Return callee result. | 6687,1,420,slot0;1187 |

## Reproduction

Run from the root with a locally owned EU ULES-00600 module:

```
python3 tools/test/tf1effects/serial_dispatch/compare.py /path/to/libduel_eng.prx
```

The script checks SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. It interprets original instructions, including branch-likely and delay slots, and applies selected HI16 relocations at three 64 KiB-aligned modeled bases. It compiles the replacement with C++17 `-Wall -Wextra -Werror -O2` against a host test double. Each entry is exercised over 3,072 deterministic inputs including all 64 events, both owners and turns, arbitrary flags, selector 5894/5897/other and choices 0/1/2/other, signed and unsigned callee returns, and controlled a0–a7 clobbering. It compares final r2, SP and ordered native traces (target, r2, SP, a0–a7). The first run exposed an inverted bit-2 branch at 96E34; corrected and rerun. Final run: 30,720 comparisons, 211/211 instruction addresses reached, zero differences. See `serial_dispatch_validation.txt`.

Limits: native callees are test doubles, not original implementations; composed swaps, arbitrary register/memory effects, exact access-width/fault parity, stack scratch bytes, other relocation types and non-aligned bases are not proven. The test only observes the stated outputs, not all final registers. Full Recomp build, upstream scanner and vanilla/plugin replay remain pending. No proprietary PRX or generated native code is included.

# EU admission, operands and target resolution

This batch adds eight independent EU native swaps. They preserve the original call boundaries and do not replace the admission policy, target authentication or stat calculator themselves.

| Offset | Contract and observed boundaries |
|---|---|
| 65AE0 | BuildAdmissionContextAndCheck: zero 24 bytes at SP+0x18 in a 0x30-byte frame. Copy low16 request ID; map request bit31 to source bit0, bits16–20 to 1–5, bits25–30 to 6–11, bits21–22 to 12–13, bit24 to 14. Bit23 is omitted. Put low nine serial bits at context +4 bits6–14, payload at +20. Call +654B0 with context, zero and native residual a2/a3 values; forward r2. |
| A2E18 | AppendPackedCardRef: pack owner low1, zone low4, physical key low9 into a halfword (bits 0,1–4,5–13). Top bits cleared. Append at context+8+2*old byte7; increment byte7 modulo 256. No independent capacity check, no native r2 assignment. |
| A3118 | ReadPersistedOperandIdentity: signed index <5 reads inline; otherwise use signed remainder of (u16 at +0x12 + index - 5) modulo 128, in ring +0x10CE78. Extract bits5–13, not the entire operand. No count check. |
| C45C8 | EnqueueSelectedOperandCommand: tail-call +CD700 with command 0x29 and bit15 set for any nonzero owner. Zone/key truncated to u16, ordinal incremented before u16 truncation. Preserve return. Not a consumer/completion receipt. |
| 780D8 | ResolveRevalidatedFieldTarget: call +A3174(context,0,stack output), then +48F78(context,player,position), then +CA1AC with same coordinates. Player and position from low two output bytes. Stop at first zero, normalize final result to Boolean. |
| 7835C | ResolveThroughSharedTargetHelper: call +780D8 and return zero regardless of helper result. The callback completes even when target validation fails. |
| EEA04 | ReadCalculatedAttack: call +EB5A8 with a 0x40-byte frame and output at frame+0x14, return output+0x14 as a word. |
| EEA44 | ReadCalculatedDefense: same calculator and output frame, return output+0x18. |

## Validation and provenance

Original PRX SHA-256: 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Independent instruction review of the eight functions. A new host C++17 differential run compared 2,048 cases (256 per function, two modeled guest bases), with zero differences in r2, modeled call trace (a0–a3), stack balance and the 544-byte context fixture. The admission callee additionally observes the entire 24-byte constructed context. Callees are controlled; this does not establish their behavior or all memory/register equivalence. The real runtime build, official scanner and replacement-only replay remain pending.

Run from repository root with Python 3 and g++:

```sh
python3 tools/test/tf1effects/admission_operands/compare.py /path/to/libduel_eng.prx
```

This limited interpreter reads the original instruction words from a locally supplied PRX, with a modeled module relocation for the ring getter; it does not redistribute game code. The C++ test double is copied to a temporary directory, never installed in decomp/. Do not use Python -O for this assertion-based harness.

Historical source references (private TF1Effects archive, not included files):
- NATIVE_EVENT_REQUEST_AUDIT.md lines 30–52: admission context. Full +654B0 policy still needs review.
- NATIVE_SELECTION_OPERANDS_AND_FIFO.md lines 27–51: packed operand and command FIFO. Historical tests test_native_g1_selection_operand_mips.py and test_native_g1_selection_stage3_mips.py.
- OFFFIELD_LUA_SELECTION.md lines 57–64: persisted operand access; new review clarifies signed remainder and nine-bit output.
- NATIVE_SAKURETSU_CALLBACKS.md lines 1–56: shared resolution callbacks; test_native_sakuretsu_callbacks_mips.py.
- NATIVE_STAT_OUTPUT.md lines 54–94: output layout and getters; test_native_g1_stat_entry_mips.py.

Related contracts awaiting implementation: +654B0 admission policy, +49E40 request admission/queue adapter, +49BB0 insertion, +4DE54 promotion, +A300C operand append/request, +A3174 target authentication, +CA1AC destruction request, +CD700 action packet enqueue, +EB5A8 full stat calculator. Do not equate any of these wrappers with a complete card rule implementation.

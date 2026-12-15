# EU effect admission and context scheduler

Coordination claim: [#69](https://github.com/SLADJANDROO/tagforce-decomp/issues/69).
Independent ULES-00600 EU review; original PRX SHA-256
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
No US implementation code, original PRX, generated game code or assets included.

## Contracts

| EU address | Offset | Size | Contract |
|---|---|---:|---|
| `09ED0CB0` | `654B0` | 852 | EvaluateEffectAdmission(context, optional previous context): block gate, signed class comparison, previous-card 6563 category gate, signed strict LP threshold, then feasibility. Hand path may add 500 per qualifying copy of card 4908. On insufficient LP, local-payer path writes failure code 23. |
| `09EB5640` | `49E40` | 140 | AdmitAndQueueEffectRequest(request, serial, payload): normalize serial if low16 is 0 or 1, check admission, insert in mode 0 only on nonzero result. Return 0/1, not a durable queue receipt. |
| `09EB53B0` | `49BB0` | 656 | InsertEffectContext(mode, request, serial, payload): repeat normalization if required; ignore zero low16 card ID. Deferred gate and selected controller value 2 send native command 0x14 with six halfwords. Otherwise clear and append a 24-byte record to pending (mode 0) or active (any nonzero mode), increment corresponding count, mark source when zone <11 and group 0. No new bounds checks. r2 is incidental, not a stable handle. |
| `09EB9654` | `4DE54` | 292 | PromotePendingEffectContexts(): clear active count, copy pending records, compact the retained tail, set scheduler cursor to 0 and active flag according to signed active count; return 1. |

## Native invariants

- `EffectContext` is a 24-byte guest structure: card ID at +0, packed source at +2, serial/flags at +4, opaque payload at +20. The source encodes owner, zone, event, group and flag. Request bit 23 is omitted; serial is truncated to nine bits. Unknown fields remain unknown. Context insertion preserves masked bits in the cleared record, including the native source bit 15 and the serial word's low six and top bits.
- Pending begins at +10C9E0; active begins at +10CCE0. Counts are separate (+10CE70 and +10CE60). At sixteen active records, the native promotion loop does not advance the consumed index. Index 15 is retained in pending even though it was copied to active. Do not silently repair this observed behavior. Compaction reloads pending count around the native copy calls.
- The deferred command payload is mode, request low/high, payload low/high, serial (all little-endian 16-bit). Native command submission remains a call to +EFA80; serialization is not an insertion receipt.
- Admission's payer is owner XOR the source flag at bit 14. Class and LP comparisons are signed, LP must exceed cost strictly. Group !=0, category predicate true, or subtype 2 bypass temporary field materialization and enter feasibility directly.
- Group-0 hand materialization chooses a temporary slot, marks its +8 halfword, copies the native descriptor word selected by serial, changes the context zone and calls the existing feasibility entry. It then resets zone to 11 and clears the slot, rather than restoring its previous contents. A field zone <10 uses a marker without copying a descriptor; cleanup rereads the context's source. Zone 10 and other non-hand zones >=10 use direct feasibility. No claims are made about the unknown categories or the caller's slot validity constraints.
- Preserve native call boundaries, including serial normalization, clear/copy helpers, command submission, classification, feasibility and slot marker. None of these four swaps is declared pure or eligible for automatic memory-region verification because callees may alter additional guest state.

## Evidence and reproduction

Historical private TF1Effects references: `NATIVE_G1_QUEUE_LIFETIME.md`, `NATIVE_EVENT_REQUEST_AUDIT.md`, `NATIVE_SERIAL_NORMALIZATION.md`, `test_native_watapon_queue_insertion_mips.py`, `native_g1_field_rules.py`, and REA ranges in `build/evidence/5g10_71` and `5g10_115`. Those files are provenance, not files claimed to exist in this repository. This batch independently reread the exact original EU words, including the previously incompletely described admission-policy tail.

From the repository root, with Python 3, g++ and zlib development headers:

```sh
python3 tools/test/tf1effects/context_scheduler/compare.py /path/to/libduel_eng.prx
```

| Offset | New comparisons | Original instructions reached |
|---|---:|---:|
| 49E40 | 768 | 35/35 |
| 49BB0 | 768 | 164/164 |
| 4DE54 | 768 | 73/73 |
| 654B0 | 1,848 | 213/213 |
| Total | 4,152 | 485/485 |

Zero observed differences. The host test double builds the submitted sources with C++17, `-Wall -Wextra -Werror -O2`. The limited MIPS interpreter verifies the original PRX hash, reads its executable section and runs at two modeled bases (0 and 0x10000). It compares r2, stack balance, ordered a0-a3 native call traces and CRC32 of the modeled duel-state/context fixture before each call and on return; deferred command bytes are included at submission. The admission stress matrix forces both temporary-field paths, both owners, slot and serial boundaries, optional previous context and multiple native return values. Promotion includes 0..32 pending records. Instruction coverage means each instruction was reached at least once, not every path or input is proved.

Limitations: leaf calls use controlled returns and modeled clear/copy effects; no arbitrary callee register clobbering, plugin hooks or asynchronous mutations are modeled. The compared memory regions are +10C000..+111CFF and the fixture context/descriptor page, not all guest RAM; stack scratch outside the deferred packet is not compared. Modeled relocation is not a full PRX loader. Real-header/full Recomp build, official registration scan, vanilla and TF3Cards replay with swaps enabled and verification disabled remain outstanding. Keep this patch draft until those gates are reviewed. No gameplay or runtime equivalence claim is made.

# EU physical descriptors and Deck storage

Coordination claim [#70](https://github.com/SLADJANDROO/tagforce-decomp/issues/70). This is independent review of the original ULES-00600 EU `libduel_eng.prx` (SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`). No original game bytes, generated game code or US implementation code are included.

## Layout and contracts

The shared `card_descriptor.h` builds on `duel_data.h` and its four-byte `DuelCardUidEntry`. The low 13 bits identify the printed card; bit 13 and bits 22–29 form the nine-bit physical key. The remaining descriptor bits are preserved, not re-encoded. Player records are 0xFAC bytes apart; selection masks player to bit 0 for storage access. Count/descriptor offsets relative to the record are Hand +0xC/+0x120, Deck +0x10/+0x3A0, Extra Deck +0x18/+0x620, Graveyard +0x14/+0x710 and banished +0x1C/+0xA80. The banished metadata sidecar starts at +0xDF0. These are native storage views, not safe arbitrary-length containers.

| EU address | Offset | Size | Contract |
|---|---|---:|---|
| `09F49E50` | `DE650` | 20 | `SwapDescriptorWords(a0,a1)`: load both four-byte words, exchange them; same address is a no-op. No floating-point arithmetic or meaningful r2 assignment. |
| `09F49E78` | `DE678` | 84 | `AdvancePlayerSerialCounter(player)`: return old +4 word; increment with 32-bit wrap; if new unsigned value >=256, replace it with +8 word plus two. No arbitrary-key uniqueness guarantee. |
| `09F4A958` | `DF158` | 60 | `FindDescriptorByPhysicalKey`: forward native locator arguments to +DEA14. Only result 0x1000 means miss; otherwise pass coordinate bytes 0 and 1 and high halfword to +D761C; return its result. |
| `09F4A994` | `DF194` | 64 | `CheckDescriptorCategoryFlag(pointer)`: call +FC1D8 with low13 ID; if zero, accept; otherwise return current descriptor bit14. Exact category meaning remains unresolved. |
| `09F4AE24` | `DF624` | 168 | `PushDeckDescriptorToFront(player,source)`: shift counted Deck from tail toward index zero using +DE644, increment count, copy supplied descriptor into index 0. No capacity check; source may alias an entry. |
| `09F4AECC` | `DF6CC` | 100 | `AppendDeckDescriptor(player,source)`: copy to index=count, then reload and increment count. |
| `09F4AF30` | `DF730` | 100 | `AppendExtraDeckDescriptor(player,source)`: same operation using the Extra Deck count and array. |
| `09F4AF94` | `DF794` | 136 | `PermuteDeckDescriptors(player)`: signed descending index from count−1 through **zero**, call native +478B8 with index+1 and +DE650 with selected descriptor addresses. Keep final RNG draw and self-swap; count unchanged. |
| `09F4B01C` | `DF81C` | 140 | `FindDeckImportedProperty(player,property)`: forward every counted low13 ID (including zero) and full 32-bit property to +FC148 until nonzero; return first index or 0xFFFFFFFF. |
| `09F4B0A8` | `DF8A8` | 140 | `FindExtraDeckImportedProperty(player,property)`: same native query on the Extra Deck. |

Do not infer a Boolean success receipt from the append/swap/shuffle return register. The native copy/swap leaves do not write r2, so the wrapper preserves the incidental native value computed at each copy boundary. Native calls are retained rather than inlining game policy or bypassing hooks. No new automatic verification flags are declared: dynamic writes, calls, and incomplete runtime coverage make such declarations premature.

## Validation

The original PRX hash was checked and 3,840 isolated original-instruction versus C++ comparisons (384 per function) passed across modeled bases 0 and 0x10000. All 253 instructions across the ten functions were reached at least once. The C++17 host test-double build used `-Wall -Wextra -Werror -O2`. The harness compares r2, stack balance, ordered a0–a3 call traces and CRC32 of the duel-state/scratch fixture before each call and on return. Cases cover empty/nonempty zones, aliasing, side-bit masking, high request bits, serial wrap, locator miss, flags, and bounded shuffling. The RNG, locator, coordinate resolver and imported classification/property results are controlled; the word copy, exchange and equality endpoints model the observed native operations. This is not a full PRX relocation model, all-register comparison or runtime/plugin equivalence claim. Real Recomp build, official full-tree registration scan and vanilla plus plugin replay are pending.

Run from the root (Python 3, g++, zlib development headers):

```sh
python3 tools/test/tf1effects/zone_storage/compare.py /path/to/libduel_eng.prx --group deck
```

The shared test harness extends the existing context-scheduler decoder; the group flag selects this claim. Historical independent TF1Effects references: `NATIVE_PENDING_MOVEMENT.md`, `NATIVE_EVENT_REQUEST_AUDIT.md`, `NATIVE_DRAW_TRANSFER_AND_SUBJECT.md`, and `NATIVE_COMMAND29_SOURCE_REORDER.md` in the private research archive. Those files are provenance, not files claimed to exist in this repository. Do not copy the host test-double header into `decomp/`.

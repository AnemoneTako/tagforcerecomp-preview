# EU field, Graveyard, banished and Hand storage

Coordination claim [#71](https://github.com/SLADJANDROO/tagforce-decomp/issues/71). Companion to [DECK_STORAGE.md](DECK_STORAGE.md) and its shared descriptor layout. Independent EU review using the same original SHA-256. No original binary, generated game code or US implementation code is included.

| EU address | Offset | Size | Contract |
|---|---|---:|---|
| `09F4C188` | `E0988` | 176 | `FindSpellTrapOrFieldIndex(player,id)`: scan indices 5 through 10; call effective-ID helper +DF3F0 with original player; require positive signed ID, nonzero eligibility halfword at slot+8 and exact requested ID. First index or 0xFFFFFFFF. Not a complete legality query. |
| `09F54878` | `E9078` | 160 | `DeleteGraveyardIndex(player,index)`: unsigned range check; on hit decrement count before shifting tail through +DE644; return 1, otherwise 0. Stale uncounted tail remains. |
| `09F54918` | `E9118` | 168 | `DeleteGraveyardDescriptor(player,source)`: search last-to-first with full 32-bit comparison +DE664; call +E9078 on the first reverse match and forward result. Missing returns zero. This is deletion, not a name or UID-only search. |
| `09F549C0` | `E91C0` | 244 | `RotateGraveyardReferenceToEnd(player,key)`: reverse search using full nine-bit physical key compared with requested low16; exchange matching entry with scratch index=count via +DE650; copy following entries left through the scratch entry. Count unchanged. |
| `09F54AB4` | `E92B4` | 316 | `RotateBanishedReferenceToEnd(player,key)`: analogous reverse physical search, but **copy** matching descriptor to scratch and preserve/shift the parallel halfword metadata (+0xDF0). Count unchanged. |
| `09F55974` | `EA174` | 144 | `FindFirstHandSpell(player)`: skip zero IDs and find first +FC0F0 result equal to 22; missing 0xFFFFFFFF. |
| `09F55A04` | `EA204` | 148 | `CountHandClassification(player,classification)`: include counted zero IDs, compare full classifier result with full requested value; return count. |
| `09F55A98` | `EA298` | 152 | `CountHandImportedProperty(player,property)`: compare low13 ID and **low16** requested property via +FC148, count nonzero results. |
| `09F55B30` | `EA330` | 140 | `FindHandImportedProperty(player,property)`: first index via +FC148 with **full** requested property, including high bits; missing 0xFFFFFFFF. |
| `09F55BBC` | `EA3BC` | 136 | `CountHandMonsters(player)`: count nonzero +FC150 responses, including calls for counted ID zero. |

Both rotation paths use index=count as native scratch; no capacity checks are added and neither operation deletes a card. Multiple matching physical keys choose the last counted match. Do not assume the previous contents of scratch are restored: the Graveyard swap and banished copy behave differently. All helper calls remain native/hook-aware; the shared search helper reloads count each iteration. Imported classification/property predicates are not reimplemented or generalized into printed-ID equality. Incidental r2 on rotations is preserved, not declared to be a success flag.

## Validation

3,840 isolated original-instruction/C++ comparisons at two modeled guest bases, zero observed differences and all 446 native instructions reached. Together with claim #70, 7,680 comparisons covering 699 instructions. C++17 host test-double build passed `-Wall -Wextra -Werror -O2`. Cases include both players, high player bits, empty zones, invalid removal indices, aliasing and duplicate words, nine-bit keys including 256/511, scratch descriptors, sidecar values, classification zero and signed-negative results, first/last and missing searches. Compared r2, stack balance, ordered native a0–a3 call traces and modeled guest memory CRC32. The deletion endpoint in the descriptor-removal test is modeled and separately checked as its own entry; imported classification/effective-ID providers remain controlled. No arbitrary callee register clobbering, full guest memory, FPU scratch registers, plugin hooks or runtime equivalence is established. The real runtime build, official full-tree registration scan and vanilla/TF3Cards replay remain pending.

```sh
python3 tools/test/tf1effects/zone_storage/compare.py /path/to/libduel_eng.prx --group zones
python3 tools/test/tf1effects/zone_storage/compare.py /path/to/libduel_eng.prx --group all
```

Historical TF1Effects provenance: `NATIVE_POST_MOVE_G1_AND_FIFO.md` (Graveyard removal), `NATIVE_COMMAND29_SOURCE_REORDER.md` (rotations and sidecar), `NATIVE_PENDING_MOVEMENT.md` (descriptor operations), `NATIVE_EVENT_REQUEST_AUDIT.md` and the historical proposal inventory. Those references are in the private archive, not included source files. The new isolated tests read the exact EU original; no historical test count is counted as a new comparison.

# EU off-field count and search queries

Coordination claim [#73](https://github.com/SLADJANDROO/tagforce-decomp/issues/73). Independent EU ULES-00600 original PRX review (SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`). This batch builds on the descriptor layout in [DECK_STORAGE.md](DECK_STORAGE.md). No original binary, generated game code or US implementation code is included.

| EU address | Offset | Size | Contract |
|---|---|---:|---|
| `09F4F4BC` | `E3CBC` | 148 | CountGraveyardClassification(player,classification): iterate counted descriptors, pass low13 ID to +FC0F0 and count equality with the full requested classification word. |
| `09F4F550` | `E3D50` | 148 | CountGraveyardKind(player,kind): same storage traversal with native +FC0F8; compare full requested kind. |
| `09F4F74C` | `E3F4C` | 148 | CountBanishedClassification(player,classification): use banished descriptor count/storage and +FC0F0. |
| `09F54BF0` | `E93F0` | 148 | FindLastGraveyardImportedProperty(player,property): start at initial count−1, scan backward, pass low13 ID and full property to +FC148. Return last matching zero-based index or 0xFFFFFFFF. |
| `09F54C84` | `E9484` | 136 | FindGraveyardDescriptorOrdinal(player,descriptor): forward scan through +DE664 full-word equality; return index+1 on first hit or zero. Distinct from a physical-key search. |
| `09F54D0C` | `E950C` | 92 | CountGraveyardId(player,id): snapshot count and count descriptors whose low13 ID equals the full requested word. |
| `09F54D68` | `E9568` | 112 | CountGraveyardIdWithoutFlag21(player,id): same direct reader, also require descriptor bit 21 clear. Gameplay meaning of bit 21 is unresolved. |
| `09F550CC` | `E98CC` | 136 | CountGraveyardMonsters(player): count nonzero +FC150 responses, including calls with ID zero. |
| `09F55154` | `E9954` | 136 | CountGraveyardImportedPredicate(player): count nonzero +FC2D0 responses; avoid assigning unproved semantics to the imported predicate. |
| `09F55C44` | `EA444` | 152 | CountHandLevelAtLeast(player,threshold): use +FC100 for each counted low13 ID and count signed results >= signed threshold. |

Native per-zone storage masks player to bit zero. Direct ID readers snapshot the count, whereas the forward classified scans and descriptor-ordinal search reload it after native calls. Reverse property search snapshots the initial last index. The scans include counted descriptors with ID zero and do not clamp native counts or truncate caller criteria. Preserve native callees as policy boundaries. Distinguish the zero-based reverse-search sentinel from the one-based descriptor ordinal. No arbitrary gameplay meaning is inferred for unknown flag 21 or the imported predicates.

## Validation

3,840 isolated original-instruction/C++ comparisons at two modeled guest bases, zero differences in compared r2, ordered a0–a3 native calls, stack balance and fixture memory CRC32. All 339 instructions reached. Together with claim #72: 7,680 comparisons, 582/582 instructions reached. Host C++17 -Wall -Wextra -Werror -O2 passed. Fixtures include both players, high player bits, empty zones, multiple identical IDs with independently encoded physical keys, exact descriptor matches and misses, flag 21, zero and negative criteria, signed thresholds and full-width property arguments. Imported callees are controlled and full-word equality is modeled; arbitrary callee mutations and all-register, full-memory, full-relocation or runtime equivalence are not established. Full Recomp build, official full-tree registration scan and vanilla/TF3Cards replay remain pending.

```sh
python3 tools/test/tf1effects/query_counts/compare.py /path/to/libduel_eng.prx --group offfield
```

The query-count harness is byte-identical to the one in PR #173. Both claims are independently reviewable against master; the identical test paths converge to one shared copy when both are integrated. Use `--group all` once both groups are present. Historical independent TF1Effects references include `NATIVE_STATE_QUERY_HELPERS.md` and `NATIVE_EVENT_CENSUS.md` (including +E93F0); these are provenance in the private archive, not files claimed to exist in this repository.

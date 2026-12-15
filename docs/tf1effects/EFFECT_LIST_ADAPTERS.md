# EU effect list query adapters

Coordination claim [#75](https://github.com/SLADJANDROO/tagforce-decomp/issues/75). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original binary, generated game code or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F45420` | `D9C20` | 64 | `CountSlotEffectSources` | Read field slot list-head halfword; forward player, head, original a2, mode 0, and zero a4/a5 to +D9A5C. |
| `09F454B8` | `D9CB8` | 64 | `QuerySlotEffectSourceMode1` | Same source query, with mode 1. |
| `09F46510` | `DAD10` | 56 | `CountFieldSlotEffectEntries` | Forward slot head, original a2 in both a1/a2 to +DAC0C; return result. |
| `09F46548` | `DAD48` | 60 | `CountFieldSlotEffectsByKind` | Forward head, original a2 and original a3 to +DAC5C. |
| `09F46584` | `DAD84` | 60 | `CountFieldSlotEffectsByValue` | Forward head, original a2 and original a3 to +DACB4. |
| `09F469A8` | `DB1A8` | 40 | `ReadCardEffectValue` | Read head at descriptor+10; call +DAAC8. Nonzero entry pointer yields unsigned halfword at entry+4, miss returns all ones. |
| `09F469D0` | `DB1D0` | 48 | `HasIndexedListEffect` | Read indexed list head and call +DAAC8; return whether pointer is nonzero. |
| `09F46A00` | `DB200` | 56 | `ReadIndexedListEffectValue` | Read indexed list head, search and return entry+4 halfword, or 0xFFFFFFFF on miss. |
| `09F46A38` | `DB238` | 24 | `CountIndexedListEffects` | Forward indexed head to +DAC0C, return native count. |
| `09F442B0` | `D8AB0` | 48 | `FindUnusedEffectEntry` | Scan from entry 1; first kind low nibble equal to zero is returned. No native bounds check. |

The field list-head halfword is at module +0x10E526 plus masked-player stride 0xFAC and slot stride 20. Indexed list heads begin at +0x11045A with stride four; entry kind byte is +0x110C5A plus index*8. Existing native list traversal functions remain the authority for filtering and counts. Keep pointer-vs-sentinel distinction and residual r2 at tail calls. The allocator-like scan assumes a free entry exists, so do not claim a general safe allocator. Fixtures include varying player bits and slot indices, null/non-null search results, randomized list heads and multiple occupied entries before the free one.

## Reproduction and limits

Host C++17 test-double build with `-Wall -Wextra -Werror -O2` and 2,880 original-instruction/C++ comparisons (288 per entry), at three modeled bases 0, 0x10000 and 0x1B800. All 130 native instructions reached; zero observed differences. Compare r2 on return, stack balance, ordered a0–a7, r2 and SP at native calls, CRC32 of modeled duel-state and scratch memory before calls/on return, and request payload bytes at command submission where applicable. Apply the original selected PSP HI16/LO16 relocation pairs; not a full PRX loader. All five groups were rerun together (14,400 comparisons) and source/test blob hashes matched local files.

```sh
python3 tools/test/tf1effects/native_adapters/compare.py /path/to/libduel_eng.prx --group lists
```

The identical shared harness is included with each independent PR, converging to one copy after merge. Requires Python 3, g++, zlib development headers and the previous query-count/zone-storage/context-scheduler test files. Native leaves have controlled behavior; no arbitrary callee register clobbering, plugin mutations, full guest memory or all-register equivalence is established. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending. Instruction coverage does not prove all paths or all input domains.

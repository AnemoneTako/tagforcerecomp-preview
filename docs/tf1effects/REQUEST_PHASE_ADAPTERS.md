# EU request phase and wait adapters

Coordination claim [#74](https://github.com/SLADJANDROO/tagforce-decomp/issues/74). Independent ULES-00600 EU instruction review using original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. No original binary, generated game code or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F412EC` | `D5AEC` | 8 | `RequestPhase0` | Tail forward to +D5A50; replace a0 with 0; preserve residual arguments and return. |
| `09F412F4` | `D5AF4` | 8 | `RequestPhase1` | Same entry, a0=1. |
| `09F412FC` | `D5AFC` | 8 | `RequestPhase2` | Same entry, a0=2. |
| `09F41304` | `D5B04` | 8 | `RequestPhase3` | Same entry, a0=3. |
| `09F4130C` | `D5B0C` | 8 | `RequestPhase4` | Same entry, a0=4. |
| `09F41314` | `D5B14` | 8 | `RequestPhase5` | Same entry, a0=5. |
| `09F4131C` | `D5B1C` | 56 | `WaitForRequestFlag5` | Call +F75D0 with flag 5. Nonzero leaves request state unchanged; zero calls +48574 with key 10 and value 0 before clearing state. |
| `09F41498` | `D5C98` | 52 | `AdvanceRequestWaitCounter` | Compare old unsigned counter to request halfword; increment modulo 2^32 on every call; clear state when old >= threshold. Leave r2 unchanged. |
| `09F41D80` | `D6580` | 52 | `ForwardHostRequest36` | Invoke +F7588 with operation 0x36, request halfword and two zeros; clear request state after call. Native r2 at the call is the rounded HI16 of the relocated parameter address. |
| `09F41DB4` | `D65B4` | 12 | `ClearRequestState` | Zero the request-state word, preserving incidental r2. |

The request-state word is +0x10D8CC, wait counter +0x10D8D0 and request parameter halfword +0x10D0C2. The six phase adapters are true entry wrappers, not phase transitions performed directly by the replacement. No new completion, timing, or host-operation semantics are inferred. Explicitly preserve the signed-low-half relocation rule for HI16 at +D6580. Tests cover clear/nonclear flag, old counter boundary and wrap, all six phase arguments, and the original argument registers at native call boundaries.

## Reproduction and limits

Host C++17 test-double build with `-Wall -Wextra -Werror -O2` and 2,880 original-instruction/C++ comparisons (288 per entry), at three modeled bases 0, 0x10000 and 0x1B800. All 55 native instructions reached; zero observed differences. Compare r2 on return, stack balance, ordered a0–a7, r2 and SP at native calls, CRC32 of modeled duel-state and scratch memory before calls/on return, and request payload bytes at command submission where applicable. Apply the original selected PSP HI16/LO16 relocation pairs; not a full PRX loader. All five groups were rerun together (14,400 comparisons) and source/test blob hashes matched local files.

```sh
python3 tools/test/tf1effects/native_adapters/compare.py /path/to/libduel_eng.prx --group request
```

The identical shared harness is included with each independent PR, converging to one copy after merge. Requires Python 3, g++, zlib development headers and the previous query-count/zone-storage/context-scheduler test files. Native leaves have controlled behavior; no arbitrary callee register clobbering, plugin mutations, full guest memory or all-register equivalence is established. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending. Instruction coverage does not prove all paths or all input domains.

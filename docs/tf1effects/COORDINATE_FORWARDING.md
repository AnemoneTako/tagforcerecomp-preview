# EU coordinate and selection forwarding adapters

Coordination claim [#88](https://github.com/SLADJANDROO/tagforce-decomp/issues/88). Original ULES-00600 EU `libduel_eng.prx` SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. Independent original-instruction review; no original game code/data or US implementation is included.

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F13C7C` | `A847C` | 48 | `AppendPayloadCoordinateAtA847C` | Read context+21; call +A2D1C with owner bit1 and coordinate bits2–5; return 1, r2=byte<<26 at call. |
| `09F10ED8` | `A56D8` | 56 | `ResetAndPersistPayloadCoordinate` | Zero context bytes +6 and +7 before reading +21; call +A2EAC with owner bit1 and coordinate bits2–5; return 1. |
| `09F12178` | `A6978` | 64 | `SelectFieldIfMode1` | Call +A4330 only for exact unsigned context+12 halfword 1; forward result. Otherwise return 1. |
| `09F21B2C` | `B632C` | 8 | `AppendHandCandidate` | Tail-call +B88B4 with a1=11 and original remaining arguments. |
| `09F2A3FC` | `BEBFC` | 8 | `ForwardBE2B8Flag1` | Tail-call +BE2B8 with a2=1. |
| `09F2A7EC` | `BEFEC` | 8 | `ForwardBEC04Mode0` | Tail-call +BEC04 with a3=0. |
| `09F2A7F4` | `BEFF4` | 8 | `ForwardBEC04Mode1` | Tail-call +BEC04 with a3=1. |
| `09F2D838` | `C2038` | 40 | `ForwardContextCardAndSide` | Read source owner bit0 of context+2 and ID halfword +0. Call +C2060(a1,a2,a3,id,Boolean(a1 XOR owner),residual a5–a7); r2=owner at call. |

A847C and A56D8 share the payload helper with A9B98, but only the reset-and-persist entry clears both counts and uses A2EAC. Preserve exact halfword equality and native nonzero XOR semantics, including noncanonical side words. Historical associations include registration_records_tf1_eu.csv, DECK_INSTANT_LUA.md, POSITION_COUNTER_LUA.md and PRIMITIVE_COVERAGE.md; these are private archive references, not shipped source.

## Validation and reproduction

Host C++17 test-double build using `-Wall -Wextra -Werror -O2` and 3072 deterministic original-instruction/C++ comparisons at three modeled bases (0, 0x10000, 0x1B800), all 60 native instructions reached, zero observed differences. Combined final run across the 38 entries: 14,592 comparisons, 413/413 instructions reached. The harness applies selected original HI16/LO16 relocations, compares r2 on return, stack balance, ordered native call offsets, a0–a7/r2/SP at calls, and CRC32 of the duel-state/scratch fixture before calls and on return. It uses the actual existing effect_context.h with a minimal test-double duel_data.h. Source, common helper and test blob hashes matched the locally tested files after refactoring.

```sh
python3 tools/test/tf1effects/native_packet_selection/compare.py /path/to/libduel_eng.prx --group forwarding
```

The identical shared helper and harness are included in each independent PR, converging to one copy after merge. Requires Python 3, g++, zlib development headers and the original PRX. Native leaves return controlled values without arbitrary register clobbering or side effects. This does not establish full composition, full memory, all registers, all paths, actual packet consumption, selection completion, full relocation or runtime/plugin equivalence. No automatic runtime verification flags are asserted. Official full-tree scanner, real-header/full Recomp build and vanilla/plugin replay remain pending.

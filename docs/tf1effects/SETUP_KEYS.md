# Native setup keys — batch 05

Independent EU ULES-00600 research, original libduel_eng SHA-256 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91. Catalog base 0x09E6B800. These are operational names, not original symbols.

| Module offset | Contract |
|---|---|
| 0x48508 | a0 key; return the full word or a Boolean packed bit. |
| 0x48574 | a0 key, a1 value; update one word or one bit. Preserve r2. |
| 0x48640 | a0 key, a1 signed minimum; read, conditionally write if signed current < minimum. |
| 0x48688 | a0 key, a1 delta; read, add modulo 2^32, write. |

Word storage begins at module+0x10C2AC. A signed key comparison against 53 selects word versus packed storage; packed storage begins at +0x10C380. The packed index is key minus 54. Key 53 therefore selects bit 31 of the first packed word, and key 54 selects bit zero of that same word. Native word division truncates toward zero. Packed writes test nonzero rather than storing an integer. The native routines do not validate arbitrary key addresses. No semantic meanings are assigned to individual keys here.

The composite operations preserve native getter/setter entry points and guest stack frames. The original setter does not define a new return value; the wrappers propagate the native call result, which in the tested unhooked case preserves the old value. The leaf getter is read-only and the leaf setter declares its exact four-byte write region. The composites are not marked pure or automatically verified because hooks can alter their effects.

## Isolated validation

The tested setup_keys.cpp Git blob is 6a809e0ae35bd0f51baee7bb234b8a1a0e60f3cd. C++17 host test double versus the original EU instructions: 16,128 comparisons per function, 64,512 total, zero mismatches in the recorded results. The cases include signed comparisons, 32-bit wraparound, packed bits, neighboring words, r2 preservation, and controlled getter/setter calls. These are isolated comparisons, not a full native runtime or plugin regression. The original binary and private harness are not included. Real-header build and replay remain pending.

## Progress reporting

The official scanner in the coordination repository (tools/scan_swaps.py, blob 8e5e4087178cd7fd175ac13adedd71ebc1103aad) recognizes MODULE or a literal module name in SwapReg declarations, but not kModule. Six existing translation units now use MODULE in place of kModule, with identical string values and otherwise unchanged source. A focused check of the scanner's module/offset parsing confirmed all 20 older names and offsets; the four new registrations follow the same convention. A full scanner run against a checkout is still required.

From this repository root, with the coordination repository cloned next to it:

```sh
python3 ../tagforce-decomp/tools/scan_swaps.py . /tmp/tf1-swaps.json
python3 docs/tf1effects/check_progress.py /tmp/tf1-swaps.json
```

The check verifies all 24 names, modules and offsets. The site's workflow generates the JSON consumed by index.html; do not hand-edit percentages or generated live data. After merge, check the public live API for each expected function. A static scanner pass is not proof of runtime equivalence.

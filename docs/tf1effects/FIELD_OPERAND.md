# Validating a persisted field operand

EU libduel_eng 09F0E974, module offset A3174, 364 bytes. This leaf has
129 direct call sites in the EU translation, no nested calls, no frame
and no secondary entry in its body. It consumes a context address in r4,
a signed index in r5 and an optional word destination in r6. It returns a
Boolean in r2. A nonzero destination must be writable and word aligned.

## Storage and ordering

The signed index selects the address **before validation**. Indices below
five select halfwords starting at context +8. Higher indices use the
unsigned halfword token at +18. Add the index and subtract five with
32-bit wrap, then take the signed remainder modulo 128. This counts
halfwords relative to module +10CE78. A negative index is not clamped.
The caller must supply valid storage even for an index that will fail.

The low byte holds the player in bit 0 and the field zone in bits 1–4.
If requested, the output receives a complete word with the player in
byte 0, zone in byte 1 and both high bytes cleared. This store precedes
the count check. It survives every rejection, including an out-of-range
index. Reads after the store observe any alias with the context. With
no output the failed count path never reads the selected operand.

The count bound is the larger of the unsigned bytes at +6 and +7.
The index must be strictly below that bound. The selected zone must
be 0–10. An empty field slot (low 13 bits zero) fails before any
physical identity check. A nonzero printed ID alone cannot authenticate
a saved target.

## Identity and metadata

The slot starts 48 bytes into the player record plus 20 bytes per zone.
Player records start at module +10E4EC and are 4012 bytes apart.
The saved nine-bit key in operand bits 5–13 must equal the slot's
physical key. Its low bit comes from slot byte 1 bit 5, and its upper
eight bits from the halfword at +2 bits 6–13. The low bit need not
equal the player selected by the coordinate.

Only a matching key reaches the four-byte serial table at module +110458.
Bits 5–6 of byte 1 must equal operand bits 14–15. This checks two bits
of metadata. It cannot detect replacement by an object that reuses both
the same physical key and the same two bits.

The output word is the sole guest write region. r7 retains the extracted
player when output was requested and validation ends before slot lookup.
Lookup replaces it with the player table base. HI/LO retain the player
stride product. On key mismatch r3 is the live key, r4 its parity and
r5 the saved key. The final comparison leaves table metadata in r3.

## Callers and test scope

At 09EB75F4 and 09EE7FA4 the calls use stack outputs at SP +92 and
SP +28 respectively. The former branches to a failure path on zero.
The latter consumes the coordinate only after acceptance. The call
returning to 09F61E48 supplies a null output. The shared address helper
also serves the existing identity reader at 09F0E918, which has no
count or field validation.

Run from the repository root with locally translated EU code. Seed 129
covers every packed halfword in twelve scenarios per base, including
inline and wrapped addressing, signed indices, null and overlapping
outputs, empty slots, wrong keys and changed metadata. Invalid pointer
faults are outside the fixture. The original runs on another memory image.
The test rebases residual player addresses for the second mapping and
compares GPRs, HI/LO, the context and output area, and the ring through
the serial table. Only r2 is compared for the existing identity reader.

```sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f0e9\(18\|74\)(CPU \*c) {/,/^}/p' gen/libduel_eng.c > "$tmp/field_operand_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/field_operand.cpp decomp/libduel_eng/effect_operands.cpp -o "$tmp/test"
"$tmp/test"
```

# EU source state gates

These nine registry slot-2 leaves return a boolean in r2, without calls,
stack frames or stores. Context is r4 and optional operand is r5 where used.
All offsets are module relative, with original EU base 09E6B800. Unknown
word names refer to verified offsets and imply no card-effect interpretation.

The shared source layout comes from next_callbacks.h. Owner is byte 2 bit 0,
zone is byte 2 bits 1–5 and event is halfword 2 bits 6–11. Player stride is
4012, field slot stride is 20. Source zones are not independently validated.
Native loads require mapped guest memory. Integer addresses wrap at 32 bits.
All multiplies here leave HI zero and LO equal to the selected player stride.
Early paths before multiplication preserve both registers.

| Offset | Cards | Ordered acceptance contract |
|---|---|---|
| 6C8C0 | 5238 | Event 20, words 10C5A0 and 10C5A4 differ, nonzero halfword at source-owner/zone address based at 10E522. |
| 6DC3C | 5403 | NULL operand is allowed. A provided operand must have the same complete 16-bit ID as context. Require event 14, payload22 bit 0 opposite owner, bit 5 equal owner, and unsigned payload20 halfword at least 2000. |
| 6DE44 | 5412, 5600, 6179 | Word 10C5A8 must be zero. Select zone from full word 10C5C0 and player from low bit of word 10C5A4. Require halfword at 10E524 plus strides zero, then halfword at 10E522 nonzero. |
| 70BB8 | 5842 | Source-owner count at 10E4FC must be at least 2 unsigned. Event 35 accepts immediately. Other events require word 10E508 at least 4 unsigned and word 10E500 zero. |
| 7108C | 5892 | Event 22. Compare low nine bits of payload20 halfword to the full word 10C610. Equality selects word 10C628, inequality selects 10C5F0. Accept exactly value 10. |
| 72200 | 6076 | Read source-owner/zone word based at 10E52C. Accept if bit 16 or bit 17 is set. |
| 72950 | 6111, 6387 | Same selection as 6DE44, require halfword 10E524 nonzero before testing halfword 10E522 nonzero. |
| 73354 | 6209 | Source-owner word 10E4FC nonzero accepts. Otherwise test other-owner word 10E4F8 for nonzero. |
| 76D28 | 6669 | Event 35 accepts before reading state. Otherwise require bit 18 clear in source-owner word based at 10E608. |

## Residual registers

Unlisted registers retain entry values. For 6C8C0, r3 first holds event,
then word 10C5A0, then zone after reaching the source lookup. That lookup
leaves r4=base+10E522+player stride, r5=player stride and r6=source byte.
6DC3C leaves r3=operand ID on operand mismatch or event on event mismatch.
After event acceptance r4=payload22, r5=owner, r6=context+20 and r3=payload
bit 0, including subsequent rejection paths. It leaves HI/LO unchanged.

6DE44 and 72950 retain r3/r4 on initial word rejection. After selection,
r3=player stride and r4=zone stride. 70BB8 always leaves r5=source-owner
stride and r1=(initial count < 2). r3=4012 on count rejection, otherwise
event. 7108C leaves r3=event on rejection or 56 times the equality boolean
on the selected-word path, with r4=equality boolean on that path.

72200 leaves r3=loaded state word, r4=base+10E52C+player stride,
r5=player stride and r6=source byte. 73354 leaves r4=4012, r5=owner,
r3=the stride of the last tested player, HI=0 and LO=that stride.
76D28 leaves r3=event on event-35 success. Otherwise r4=owner and
r3=player stride, with HI=0 and LO=stride.

## Reproduction

The host differential test uses independently generated local EU bodies,
seed 132, both owners, all 32 source zones, 1024 vectors per combination
and original/relocated bases. It randomizes payloads, slot words, selected
player and global words, and compares all GPRs, HI/LO and selected memory.
Selected zones include 0–31, UINT32_MAX and 40000000 hex to exercise
32-bit multiply wraparound while retaining mapped reached loads. NULL,
same-ID and different-ID operands are included. Events 14, 20, 22, 35, 0
and 63 are selected explicitly, with small count values around the thresholds.
Every branch is not established by these bounded tests.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for addr in 09ed80c0 09ed943c 09ed9644 09edc3b8 09edc88c 09edda00 09ede150 09edeb54 09ee2528; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done > "$tmp/source_state.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/source_state_gates.cpp decomp/libduel_eng/source_state_gates.cpp -o "$tmp/test"
"$tmp/test"
~~~

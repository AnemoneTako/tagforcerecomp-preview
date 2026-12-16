# EU remaining event and selected-slot leaves

These five complete functions have no calls, stores, stack frame or secondary
entrypoint. Addresses below are relative to libduel_eng, originally loaded
at 09E6B800. The existing source context views define owner at byte 2 bit 0,
event at halfword 2 bits 6–11 and payload at +20. Slot addresses mask player
to one bit, multiply it by 4012, then add zone×20 with 32-bit wrapping to
module+10E51C. Halfword flags test their complete unsigned width.

## +C8D0, owner match in a byte-coded scan

The context is r4. Read the full count word at module+10CFB0 into r14 and
set r13 to module+10C9E0. Set r7–r12 to 6, 7, 8, 31, 32, 33 respectively.
For each index below count, read a code byte at r13+1496+index. Only those
six code values reach a four-byte record at r13+1528+4×index. Read its byte
1 bit 1 into r5, context owner into r6, then XOR r5 with record byte 2 bit 0
into r3. If r3 equals r6 return zero immediately. Exhaustion returns one
with r3=0. Without a qualifying code, r5/r6 remain at their prior values.
The context pointer and HI/LO remain unchanged. No count bound is added.
Mapped reached code/record storage is required. The byte and record arrays
have different strides, preserving the original access pattern.

## +6B98C, events 18/19 with an occupied selected slot

The context and optional operand are r4/r5. If operand exists, read its full
16-bit ID into r3 and reject if equal to the context ID. Equality rejection
preserves r1. Otherwise leave r1=((event−18) < 2) with unsigned subtraction
and reject other events. Read selected player B (+10C5A4) into r7, source
owner, selected zone (+10C5C0) into r6, owner into r5, player A (+10C5A0)
into r4 and 1 minus owner into r3. Require A equal to that opposite owner,
then B equal to owner. Equality comparisons use the full selected words.

Leave r1=(signed zone < 5) and reject if false. Negative zones can reach
memory. Set HI=0, LO=(B&1)×4012, r5=LO, r4=B's player-record address and
r3=the selected slot's masked ID. Accept if occupied. The original retains
r2=1 after a nonzero ID. Empty and occupied slots are explicitly distinguished in the tests.

## +73908, events 13/20 and selected face-up state

Read event into r3 and require 13 or 20. Require selected-state word +10C5A8
zero before reading source owner into r3. Require selected A different from
owner, then selected B equal to owner. There is no zone bound. Set HI=0,
LO=owner×4012, r3=LO and r4=zone×20. Require selected slot occupied before
reading its face-up halfword at +8. Return boolean nonzero face-up. Earlier
failures return zero with only already reached register assignments visible.
The context pointer remains in r4 until zone-stride calculation.

## +7528C, event 18 and selected face-up defense

Read event into r3 and require 18. Require the complete payload word at +20
nonzero. Replace r4 with owner and r3 with selected A. Require A exactly
1 minus owner. Replace r3 with selected B and require equality to owner,
then require selected-state word zero. Read selected zone, set HI=0,
LO=(B&1)×4012, r3=LO and r4=zone×20. Require nonzero face-up halfword at
slot+8 before reading defense halfword at +6. Return whether defense is
nonzero. There is no occupancy or zone-bound check. An empty descriptor
can satisfy the flags. Preserve those original conditions.

## +75B14, event 22/27 payload bit checks

Read event into r3 and require 22 or 27. Set r5=payload21, r3=payload21
bit 1 and r6=context+20, even if the following equality fails. Require r3
equal to source owner. Extract payload21 bits 2–5 and set r1=(value < 5).
Reject high values. Replace r3 with payload22. Require its bit 7 clear,
bit 1 set and payload21 bit 7 set, in that order. Then replace r3 with
payload22 bits 3–6 and accept exactly value 14. HI/LO remain unchanged.
Other argument registers retain their original values.

## Reproduction and bounded evidence

The host oracle compares all GPRs, HI/LO and input context/slot memory over
81,920 cases at EU and 09000000 bases. It includes both owners, optional
operand equality/mismatch/NULL, events 13/18/19/20/22/27/0/63, bounded scan
counts 0–8 and qualifying codes, selected owner matches/mismatches, wrapped
zones, empty/occupied slots and zero/noncanonical flags. The optimized and
UBSan builds agree. The independent MIPS matrix adds explicit acceptance
cases and full selected-player words above one. Finite cases do not prove
behavior for every possible mapped memory state.

Run from the repository root with locally generated original EU source.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for addr in 09e780d0 09ed718c 09edf108 09ee0a8c 09ee1314; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done > "$tmp/remaining_leaf.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/remaining_leaf/driver.cpp decomp/libduel_eng/remaining_leaf_predicates.cpp -o "$tmp/test"
"$tmp/test"
~~~


The independent Unicorn matrix passed 4096 vectors per function per base,
totaling 40,960 original-instruction executions. All 255 instruction offsets
were visited, with no native stores. It includes explicit positive payload
cases and a zero payload word to exercise its rejection path.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/remaining_leaf/native_driver.cpp \
    decomp/libduel_eng/remaining_leaf_predicates.cpp -o /tmp/remaining_leaf.so
python3 tools/test/tf1effects/remaining_leaf/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/remaining_leaf.so
~~~

Tests require private local original EU inputs and validate the PRX hash.
No original game bytes or generated implementation are distributed. Runtime
coverage remains separate from the host and original-instruction comparisons.

Strict host/MinGW compilation and the official static scanner passed against
the upstream headers. A full Fedora MinGW game build from the updated source
tree passed with unrelated baseline workarounds isolated locally. Corrected
recorded-session runtime coverage remains pending. Earlier local replays
compiled before the occupied-slot correction do not verify this version.

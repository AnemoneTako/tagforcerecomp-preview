# EU field effect-list and card-table queries

These four complete leaves use module-relative addresses and have no calls,
stores, stack frame or secondary entrypoints. Original EU base is 09E6B800.
They reuse FieldCardSlot, CardEffectEntry and the existing module constants.
The names describe the verified lookup contracts without inferring broader
card-effect semantics from references.

## Shared layout and termination

A field slot is player record+48+20×zone, with player record stride 4012.
The address uses only player bit 0 and unsigned wrapping arithmetic for zone.
The effect-list head is a halfword at slot+10. CardEffectEntry has an unsigned
halfword code at +0, kind/flags byte at +2, value halfword at +4 and next-index
halfword at +6. Entries have stride eight and begin at module+110C58.
Zero next index ends a list. No bounds or cycle check exists in the original.
A terminating traversal requires mapped reached entries and either a zero
link or a qualifying match. Cycles can fail to terminate. The implementation
adds no truncation or arbitrary iteration bound.

The native multiplies set HI=0 and LO=(player&1)×4012. Lists without a
further source-address calculation retain that original multiplication.
Unlisted registers remain unchanged, except returned r2 and the residual
registers explicitly described below.

## +D9FC8, count occupied field sources

Arguments are origin player and zone. Read the origin list head regardless
of origin ID or face state. For every entry whose low kind nibble is at
least ten, interpret code's low byte as source player and high byte as source
zone. Address using source player bit 0 and the full zone byte, including
values above ten. Count the entry if the source slot's low-13-bit ID is
nonzero. The same source in multiple entries contributes multiple times.
Low kinds skip both code decoding and source-slot loads.

At entry setup r3=4012, r4=origin head address, r6=origin head base without
zone stride, r7=player-zero record address and r8=head index. Empty list
returns zero with those residuals. Every visited node replaces r5 with its
entry address, r8 with next and r4 with kind<10. Low kinds leave those
residuals. A qualifying kind replaces r6 with source zone, r5 with source
zone stride and r4 with masked source ID. Its source multiply overwrites
HI/LO. Return the number of counted entries, preserving last-node residuals.

## +DA1DC, find a source entry's kind

Arguments are origin player, zone, wanted source low byte and wanted source
zone. First require a nonzero origin low-13-bit ID. Only then read its list.
Skip kinds below six. For other entries compare the complete code low byte
to the full third argument and code high byte to the full fourth argument.
There is no owner-bit mask in these comparisons. Return the first matching
kind, a value from six through fifteen. Exhaustion or empty origin returns
zero. The return value directly identifies the matching kind.

Setup leaves r3=origin player stride, r4=zone stride and r5=player-zero
record address, with HI=0/LO=player stride. An empty origin preserves entry
r8. Reading the head replaces r8 even if zero. Each node sets r8=next,
r4=entry address, r3=(kind<6). For a kind at least six replace r3 with the
complete code low byte and r4 with high byte. Comparisons use those values
without further changes. Arguments r6/r7 remain unchanged throughout.

## +DAE78, find a code/value entry index

Arguments are origin player, zone, wanted code and wanted value. There is
no origin occupancy check. Follow its list and consider only kinds below
six. Compare the complete unsigned code halfword to the full third argument,
then value halfword to the full fourth argument. Return the first matching
index. Return zero on exhaustion. The return value directly identifies the matching entry index. High bits in wanted code/value can force a mismatch.

Setup leaves r3=origin head base without zone stride, r4=player stride and
r5=player-zero record address. Empty list leaves entry r1/r8 unchanged.
Each node sets r8=next, r4=entry address, r3=kind and r1=(kind<6). Low kinds
replace r3 with code, then with value only after code equality. Preserve
those last compared values on either success or miss. HI/LO remain from
the origin-player multiplication.

## +DF0FC, card ID with table bit 15

The sole argument is a full 32-bit card ID. Inspect entries one through 511
in the four-byte table at module+110458. Index zero is never inspected.
Compare the first halfword's low 13 bits to the full argument, then accept
if that same halfword has bit 15 set. Bits 13 and 14 do not affect either
condition. A requested ID above 8191 cannot match. A match with flag clear
continues searching, allowing a later flagged duplicate to accept.

r5=player-zero record address, r6=current index and r3=r5+4×index on every
visited entry. Success leaves those registers at the first qualifying index.
Failure leaves r6=512 and r3 at index 511. HI/LO and all other argument
registers retain entry values. Only r2 gives the boolean answer.

## Differential tests

The generated-EU oracle compares full GPRs, HI/LO and the complete 16 KiB
region containing both player records, the ID table and sampled effect
entries. Its fixed seed covers both original and 09000000 bases, players
0–3 and UINT_MAX, zones 0/1/4/10/UINT_MAX/40000000 hex, zero-to-six-node
terminating chains, kinds 0–15, source bytes above one, matching/mismatching
full code/value arguments, empty origins with live lists, table flags,
index-zero exclusion and flagged duplicate IDs. It passed 65,536 cases,
repeated under UBSan. Mapped finite chains define this test domain. No
claim is made for invalid pointers or termination on cycles.

Run from the repository root with locally generated original EU source.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for addr in 09f457c8 09f459dc 09f46678 09f4a8fc; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >"$tmp/field_effect_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/field_effect_queries/driver.cpp decomp/libduel_eng/field_effect_list_queries.cpp -o "$tmp/test"
"$tmp/test"
~~~

The independent Unicorn oracle passed 16,384 original-instruction executions
across two load bases, visiting all 148 instruction offsets and finding no
stores. It includes packed source zones up to 255, upper source-byte bits,
matching and mismatching kinds/codes/values and card-table cases. These are
finite matrices and do not establish equivalence for every possible chain.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/field_effect_queries/native_driver.cpp \
    decomp/libduel_eng/field_effect_list_queries.cpp -o /tmp/field_effect_queries.so
python3 tools/test/tf1effects/field_effect_queries/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/field_effect_queries.so
~~~

No game bytes or generated game implementation are distributed with these
sources. The native oracle requires the exact-hash original EU PRX locally.
Recorded-session runtime coverage remains separate from host and instruction
tests. The official command requires Windows MSYS2, unavailable locally.
A separate Fedora MinGW game build with private baseline workarounds is used
for isolated Wine replay compatibility and reached-swap verification.


The local replay sessao_20261214_232837 reached none of these four swaps.
All four were active with verification enabled. The replay completed with
reference-identical frame 11257 and unchanged original saves, so runtime
equivalence for these functions remains unverified.

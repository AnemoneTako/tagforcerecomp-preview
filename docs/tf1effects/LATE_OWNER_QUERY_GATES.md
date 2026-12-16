# EU late owner-query gates

These nine complete callbacks follow verified EU owner/zone query contracts.
Numeric card filters remain numeric until their broader effect meaning is
proved. No US implementation was used. Native registration associations only
supplied candidates. Each source field and helper boundary below comes from
the complete original body and actual local EU instruction stream.

## Shared layout and native ABI

Module base is 09E6B800. Source byte at context+2 contains owner in bit zero
and zone in bits one through five. Querying the new source after a call can
select a different owner or zone because the callee can mutate the context.
All dependent loads preserve that timing. Context+12 is an unsigned halfword
written by +1AD1C and is named unknown12; it is not assumed to be card id,
serial, owner, event or a target coordinate.

Every callback reserves sixteen guest bytes, saving ra at +12. Callbacks
saving only s0 use +8 and hold context in s0. +1AD1C saves s1 at +8 and s0
at +4, holding first context in s1 and original second argument in s0.
`CallbackFrame` preserves unused guest bytes and restores the saved guest
registers/stack by RAII. Unspecified r4-r11 remain live across native calls.
Native return sites, callee offsets and the filter address relocate with the
executing module copy. No host pointer is stored in a guest register.

## +19EFC, card queries 4481 or 6042

Load full source into r2 and call +EA298(owner,4481), return +19F1C. A nonzero
word accepts immediately, including signed negatives. Zero causes a source
reload and +EA298(newOwner,6042), return +19F34. Return unsigned nonzero of
the second result. The second query is skipped on first acceptance. Native
card filters are exact numeric constants, without a speculative effect name.

## +1A8FC, owner gate and zero opposite count

Call +31DDC(owner) with full source in r2, return +1A918. Zero rejects.
Otherwise reload masked owner into r3, leave r2=1 and call occupied counter
+E2354(oppositeOwner), return +1A938. Accept exactly zero. Nonzero negative
controlled counts reject, so this is not a signed nonpositive test. Final
callee integer/HI/LO residuals remain intact except the canonical boolean r2.

## +1A9D0, owner gate and owner-zone query

Call +31DDC(owner), return +1A9EC. Zero rejects. Reload one source byte and
derive owner and zone from that same value. Leave source<<26 modulo 2^32
in r2 and the preceding callee's residual r3 unchanged. Query
+E5020(newOwner,newZone,1,live r7), return +1AA10. Return unsigned nonzero.
The original shift/delay-slot argument extraction is represented as direct
owner/zone derivation while preserving the observable shifted r2 boundary.

## +1AAE0, opposite threshold then owner gate

Leave masked owner in r3 and one in r2. Call +E366C(oppositeOwner), return
+1AB04. Set r1=(signed result<2). A true comparison rejects. Otherwise reload
full source into r2 and call +31DDC(newOwner), return +1AB20. Return unsigned
nonzero. The r1 comparison remains visible to the second callee until that
callee itself changes scratch state.

## +1AD1C, owner-zone resolution and context mutation

Save the original argument pair in s1/s0. Derive owner and zone from the
original source byte, retaining source<<26 modulo 2^32 in r2. Call
+DF2F8(owner,zone), return +1AD48. Restore saved second argument in r5, store
the result's low halfword at context+12, and call +15B44(savedFirst,savedSecond),
return +1AD58. Return the complete raw delegate word, including negative and
noncanonical results. The context store persists even if the delegate rejects.
The native callee sees that store before it runs; tests compare call-time
memory as well as final context.

## +1AFB0, context gate and opposite mode 1/0/1 query

Call +15B44 with original arguments, return +1AFC4. Zero rejects. Reload
source, mask owner into r2 and call +E367C(otherOwner,1,0,1), return +1AFE8.
Accept a strictly positive signed result. This explicitly changes all four
first argument registers; later r8-r11 stay live. The final fourth argument
is one rather than a residual value from the first callee.

## +1B374, nonzero opposite count then owner gate

Leave masked owner in r3 and one in r2. Count +E2354(oppositeOwner), return
+1B398. Zero rejects. Every nonzero result proceeds through a source reload
and +31DDC(newOwner), return +1B3B0. Return unsigned nonzero. The first
nonzero test accepts signed negatives in the controlled caller contract.

## +1B41C, opposite query and owner/card positive query

Reload/mask source owner into r2 and query +E2580(otherOwner,1,0,live r7),
return +1B444. Zero rejects. Otherwise reload the full source byte into r2
and call +6EF0(newOwner,6542), return +1B45C. Accept a strictly positive
signed result. Full source and masked owner are deliberately different
residual r2 values at the two boundaries.

## +1B9F0, card 6653 and relocated filter

Call +EA298(owner,6653), return +1BA10, retaining full source in r2.
Zero rejects. Otherwise reload source and call +E243C(newOwner,module+FC368),
return +1BA2C. Accept signed positive only. The latter argument is the actual
relocated guest filter address, distinct from +FC170/+FC188 in earlier gates.
No host function-pointer conversion or copied filter implementation is used.

## Original evidence and input domain

Each context must be readable at its source field and +1AD1C requires a
writable halfword at +12. The guest stack and queried module allocations have
the original engine's bounds. No unsupported first-context null behavior is
introduced. Delegated second arguments remain opaque words in this caller
contract; unresolved native callees are not assigned broader semantics.
All complete bodies are real starts and have no secondary entrypoints.
Baseline master is 69e8f8238a18ddbef639320647192ebee91c2bbc.
PRX SHA-256 is 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Raw instruction file offset is 96 plus module offset. Local generated oracle
identities follow, with original game data and bodies kept private.

| EU function | Size | Original generated line | Body SHA-256 |
|---|---|---|---|
| 09E856FC | 84 | 37274 | 66d359f2b2cd6564db699e7e6f228d711d5584256293d9c972b46688a52bbec1 |
| 09E860FC | 84 | 38072 | cb9ca789dc403cc1e059cec1634f34af581174c017b03a0c52d86663627ddd69 |
| 09E861D0 | 84 | 38137 | 87f63951430bdd918e78703065fba03ebbd8083480b4cee2fd9c2b54d6ef539f |
| 09E862E0 | 84 | 38228 | 0a54c097c02544a1e62dcb4e3452fbc42991f0c7f22a0cb76e0d7cc2e76e19ce |
| 09E8651C | 80 | 38404 | 0fb8cf8445254bc0b78139255530a7dbf92c14a4403353660a72df1da27266fd |
| 09E867B0 | 76 | 38604 | c1e8abfe7c37b487be83d4b1aeda74aa70978ae6d2d121da51cd94a76925c892 |
| 09E86B74 | 80 | 38911 | 40475ec8e8a98ee146bc218bcd3ccc5ffebcb63d16757ae68c37a3fbb9af8a40 |
| 09E86C1C | 84 | 38965 | 6278d8f6bbb39b2952886158e2fddb39a20fea5a816fabe2a2d1299c67f6ac64 |
| 09E871F0 | 80 | 39419 | eafa3da5df3a8a08e72fedc1ac6b6e3a734860e21b52e953dab7e4c7ae8b7952 |

## Reproduction and bounded conclusions

Each host mode compares 36,864 complete original-body vectors. The controlled
mode varies results 0,1,2,3,UINT_MAX,INT_MIN,INT_MAX independently by call
ordinal, clobbers volatile registers and HI/LO and mutates card/source fields.
The second mode runs the complete original occupied counter for both owners
and all five monster slots, retaining controlled doubles for the other helpers.
Compare full GPRs, HI/LO, native calls/arguments, complete context and guest
frame bytes. Zero, negative and strictly positive branches remain distinct.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f4db54(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f4db54/originalOccupiedCount/' >"$tmp/late_owner_originals.inc"
for addr in 09e856fc 09e860fc 09e861d0 09e862e0 09e8651c 09e867b0 09e86b74 09e86c1c 09e871f0; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >>"$tmp/late_owner_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/late_owner_gates/driver.cpp decomp/libduel_eng/late_owner_query_gates.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -DTF_REAL_OCCUPIED_COUNT -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/late_owner_gates/driver.cpp decomp/libduel_eng/late_owner_query_gates.cpp -o "$tmp/real-test"
"$tmp/real-test"
~~~

Independent original-instruction comparison executes 2048 vectors per function
at both 09E6B800 and 09000000 bases. Complete instruction-offset coverage is
asserted. Compare call-time context and stack, all GPRs, HI/LO, native argument
and ordering traces, final context/stack and surrounding module data. The
script validates the user's local original PRX hash and the filter relocation.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/late_owner_gates/native_driver.cpp \
    decomp/libduel_eng/late_owner_query_gates.cpp -o /tmp/late_owner_gates.so
python3 tools/test/tf1effects/late_owner_gates/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/late_owner_gates.so
~~~

These are bounded caller contracts, including the real occupied-counter
variant, not proofs of every possible unresolved helper. No original bytes,
private archive or generated implementation are distributed. No purity or
writable regions are asserted, so the engine verifier skips these callbacks'
in-game differential comparison. Runtime execution coverage remains unverified.
The larger contribution remains draft when actual runtime checks are absent.

Validation completed for both 36,864-case host modes and their
undefined-behavior trap builds. Independent original-MIPS comparison passed
36,864 executions across both bases and visited all 184 instruction offsets.
Strict MinGW compilation, static registration and a full private-mirror game
build passed. That build uses the existing documented baseline compatibility
overlays on Linux. Runtime execution coverage remains unverified.

The test-only native caller bridge is shared with the six related harnesses.
After extracting that byte-identical bridge into one common header, all seven
libraries compiled with strict warnings and all 221,184 original-instruction
cases for their 54 functions passed again. The five earlier leaf callbacks use
a separate bridge and were unaffected. This does not add implemented functions
or increase unique test-vector counts in the batch inventory.

The combined 59-swap build completed plain-game Wine replay
`sessao_20261214_232837` through capture frame 11257. The final BMP was
byte-identical to the original-only reference and real save-file hashes were
unchanged. No newly registered callback was reached, so this is compatibility
evidence and provides no additional runtime callback verification. The official
session command stopped at the Windows MSYS2 path on Linux; the separate
MinGW/Wine build/replay is reported with that limitation.

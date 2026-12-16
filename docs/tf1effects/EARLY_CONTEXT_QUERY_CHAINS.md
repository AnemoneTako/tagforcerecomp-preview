# EU early context query chains

Six complete callbacks follow verified original EU call contracts. Names
represent measured queries and comparisons. Unresolved callee names retain
addresses; table registrations alone do not identify game rules. No US source
implementation was used. Module base is 09E6B800 and all guest pointers and
native return addresses relocate through the executing module copy.

## Shared ABI and fields

All callbacks reserve sixteen guest stack bytes and save ra at +12. The
one-saved-register callbacks save s0 at +8. +C440 and +D4B4 instead save s1
at +8 and s0 at +4. The shared `CallbackFrame` preserves that exact layout,
including unused bytes, restores guest saved values and releases the frame.
Callees retain the remaining live arguments, can clobber volatile integer
registers and HI/LO, and can mutate context ownership between queries. The
implementation reloads ownership at the original call boundaries.

Context owner is bit zero of the byte at +2. +D120 writes a byte at +7 and
a halfword at +8. The `QueryResultContext` typed view asserts these widths and
offsets and leaves their game meanings unknown. The complete callback and
its dependencies require valid readable contexts and a writable guest stack,
as in the native original. No new null-pointer behavior is imposed.

## +BCD0, owner query and context threshold

Load the full source byte into r2 and call +5DEC(owner), native return +BCEC.
Reject a negative signed result. Otherwise call +491C8(context,module+59BC0),
return address +BD08, retaining unspecified argument registers. Accept if the
result is at least two signed. +59BC0 is relocated guest data. It is not a
host pointer or a copied source table. Preserve final callee residuals.

## +BF04, opposite turn and phase zero

Retain context in s0, owner in r4 and full turn word from +111C60 in r3.
Require turn equal to one minus owner. A mismatch returns zero. Require phase
word +111C6C exactly zero. Then call +5DEC with owner and live arguments,
r2=0 and r3=turn, return +BF4C. Positive signed result rejects. Otherwise
reload source, mask owner into r2 and call +E2580(otherOwner,1,1,live r7),
return +BF74. Return unsigned nonzero. No later phase or count interpretation
is inferred for unresolved +E2580. Integer r1 remains untouched by caller.

## +C2B4, initial gate and source query

Call +B6DC with original arguments and return +C2C8. Zero rejects. Query
+E411C with card id 5791 in r4, return +C2E0. Nonzero rejects. Call +48FD8
with saved context in r4, return +C2F8. Retain its complete result in r5,
reload full source byte into r3, and call +11714(owner,value,module+1302C),
return +C310. Accept a nonnegative signed result. Both relocated data
pointers are derived independently from the EU instruction relocations.

## +C440, combined count and raw owner query

Call occupied counter +E2354(oppositeOwner), return +C468, with r2=1 and
r3=owner. Save the result in s1. Reload source into r2 and count the new own
side, return +C478. Add both results with 32-bit unsigned wraparound. Set
r1 to the signed comparison sum<3. If true, return zero. Otherwise reload
source and call +395C(owner), return +C494. Return its complete r2 unchanged,
including negative values and noncanonical booleans. Keep s0=context until
frame restoration. A large sum may wrap to a negative signed rejection.

## +D120, pair resolution and context mutation

Call +48FD8 with original context and arguments, return +D134. Copy its full
result into r6. Load full source into r3 and call +3480(owner,0,value), return
+D148. Negative signed result rejects with no stores. Otherwise put its low
byte in r4, one in r3, and its low halfword in r2. Store one at context+7
before calling +EEA04(lowByte,highByte), return +D16C. The high byte is bits
8 through 15 of the query result; higher result bits do not become arguments.
Store the resolved result's low halfword at context+8. Reload owner into r3,
set r2=1 and call +49480(context,oppositeOwner), return +D188. Accept strictly
positive signed result. Stores remain visible on final rejection. The native
EXT instruction at +D168 executes in the JAL delay slot; the full generated
body and Unicorn execution cover it despite basic Capstone decoding stopping
at that Allegrex instruction. Its instruction offset is included in coverage.

## +D4B4, context owner-query comparison

Load full source into r2, save context in s0 and call +6FF8(owner), return
+D4D4. Zero rejects. Otherwise reload masked owner into r3, set r2=1 and
call +49480(context,oppositeOwner), return +D4F8. Save that result in s1.
Reload source into r2 and call +49480(context,newOwner), return +D50C.
Return own result less than saved opposite result signed. s1 is restored
from the guest frame after evaluating the comparison. +49480 is not assumed
to count monsters merely because another callback compares occupied counts.

## Original evidence identity

Baseline master is 69e8f8238a18ddbef639320647192ebee91c2bbc. Original PRX
SHA-256 is 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Raw instruction file offset is 96 plus module offset. Local generated function
identities follow. Original bodies, tables and game bytes stay private.

| EU function | Size | Local generated line | Body SHA-256 |
|---|---|---|---|
| 09E774D0 | 80 | 19294 | f435d7653ea05faeb03e05d90f9092afeda2f26ea3f2808b1bdcff69fe399dd8 |
| 09E77704 | 144 | 19471 | bf0335d24c1f0cc9585d65ee40e98ed8b0690fd91c1c38ef04656bd93a0d3d00 |
| 09E77AB4 | 116 | 19769 | b4b819c6dfb2ab70aeed574b73bdbf57a4eed591dcf10ec9378a71103e68db25 |
| 09E77C40 | 104 | 19891 | dbe584dafcd1511e02bb90cd13be59862c63c692a979d9b953986f8c14e101ea |
| 09E78920 | 124 | 20938 | 2921fd48556404edfa4ed7058bb4765f929b6edb7403ffff8cf54ee4fe07436f |
| 09E78CB4 | 112 | 21220 | 927a2759d452ecb86a35ca47d421437e99535e674288b53d912d4ac5b13af29c |

## Reproducible tests and limits

Each host mode passed 24,576 complete-oracle cases with strict warnings.
The controlled mode varies call results independently by call ordinal over
0,1,2,3,UINT_MAX,INT_MIN,INT_MAX. The second mode executes the complete original
occupied counter over both players and all five slots. Remaining helpers are
controlled and mutate source/card fields and volatile integer registers plus
HI/LO. Both modes also passed undefined-behavior trap instrumentation. The
harness compares full GPRs, HI/LO, call trace, context and guest stack bytes.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f4db54(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f4db54/originalOccupiedCount/' >"$tmp/query_chains_originals.inc"
for addr in 09e774d0 09e77704 09e77ab4 09e77c40 09e78920 09e78cb4; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >>"$tmp/query_chains_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/early_query_chains/driver.cpp decomp/libduel_eng/early_context_query_chains.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -DTF_REAL_OCCUPIED_COUNT -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/early_query_chains/driver.cpp decomp/libduel_eng/early_context_query_chains.cpp -o "$tmp/real-test"
"$tmp/real-test"
~~~

Independent original-instruction comparison passed 24,576 executions at bases
09E6B800 and 09000000, visiting all 170 instruction offsets. Controlled native
callees vary source mutations, return boundaries and scratch clobbers. The
comparison includes context and saved frame at each call, full register and
call order traces, final context/stack and surrounding module data. Pointer
relocations are checked against the four observed data offsets. These are
bounded caller-contract tests, not proofs of every possible unresolved callee.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/early_query_chains/native_driver.cpp \
    decomp/libduel_eng/early_context_query_chains.cpp -o /tmp/query_chains.so
python3 tools/test/tf1effects/early_query_chains/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/query_chains.so
~~~

No purity or writable regions are asserted for these effectful query chains.
The engine verifier skips in-game differential comparison for them. Runtime
execution coverage remains unverified. Keep the larger contribution draft
unless the required actual runtime checks are available and observed. Build,
static validation and compatibility replay outcomes are audited separately.

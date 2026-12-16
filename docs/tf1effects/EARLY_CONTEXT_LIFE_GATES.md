# EU early context life and count gates

These five complete EU callbacks implement instruction-verified comparisons,
not card rules inferred from registration names. Original module base is
09E6B800. Known player-record fields reuse `player_gates::PlayerRecordPrefix`,
with LP at +0 and unsigned hand count at +12. Player stride is 4012 bytes.
Masked owners guarantee the multiplication result fits and HI=0. The native
LO and residual r3 offsets remain visible. All arithmetic sums and scaled
counts wrap as uint32_t before signed comparisons where specified.

## +BE7C, owner query, low life or payload threshold

Reserve 16 guest bytes, save ra/s1/s0 at +12/+8/+4, put context in s1 and
context+20 in s0. Load the full source byte into r2 and call +395C(owner),
return address +BEA0. A signed result at least two accepts immediately.
Otherwise reload owner into r4 and compute its record stride in HI/LO and
r3. LP below 1001 signed also accepts immediately. When LP is at least
1001, accept exactly when unsigned context halfword +20 is at least 1500.
The low-LP case deliberately returns one; no cost-payment interpretation is
imposed. Payload is a halfword distinct from the full context payload word.

## +C328, own life threshold and occupied count

Save ra only at +12 in a 16-byte guest frame. Set owner in r4, relocated
player-record base in r5 and stride in r6. Preserve own multiplication in
HI/LO. Set r1=(ownLP<1001) signed and reject when true. Otherwise leave r2=1,
compute the opposite multiplication and load its LP into r3. Set
r1=(oppositeLP<1001) signed. If true, accept without calling the counter.
Otherwise call occupied counter +E2354 with the original owner in r4 and
the computed residuals, return +C3A0. Accept its signed result at least three.
A deterministic counterexample ownLP=1001/oppositeLP=0 must return one
without a call; both independent oracles exercise it.

## +C3B4, opposite count cost or second count

Save ra/s0 in a 16-byte frame. Put opposite owner in s0, r2=1 and owner in
r3. Call +E2354(oppositeOwner), return +C3D8. Compute count*500 modulo 2^32
and leave it in r4. Compute the saved opposite side's record offset in HI/LO
and r3. Compare signed cost<signed opposite LP. If false, accept immediately.
If true, call +E2354 for the same saved opposite side again, return +C428,
and accept signed count>=2. Do not reload source ownership after the first
call; s0 fixes the queried side even when the callee changes context owner.
Shifts in the original cost calculation do not justify a widened product.

## +D388, doubled source query against hand count

Save ra/s0 in a 16-byte frame. Load full source into r2 and call
+EA3BC(owner), return +D3A4. Reload owner after the callee. Put twice the
returned word modulo 2^32 in r4. Compute the new owner's record offset in
HI/LO and r3. Return doubledValue>=unsigned handCount. Signed negatives and
high-bit values are interpreted as unsigned only for this comparison.

## +D434, adjusted opposite life from a guest-stack pair

This function reserves 32 guest bytes while saving ra at +12 and s0 at +8.
The two output words live at +24/+28. `PairQueryFrame` has asserted field
sizes/offsets and restores saved guest register values by RAII, leaving the
output and unused bytes intact. Set s0=context and call +786FC(context,sp+24),
return +D44C. This is a guest pointer, never a host stack buffer.

Reload owner and select the opposite output word. Leave otherOwner in r5,
sp+otherOwner*4 in r3, one in r2, adjustment in r4 and
r1=(signed adjustment<-999). A true comparison accepts immediately while
preserving callee HI/LO. Otherwise compute opposite record offset in HI/LO
and r3, add adjustment to LP modulo 2^32, and accept a signed sum at most
zero. Values -1000 and -999 take different paths. Return values are canonical
booleans, with residual register behavior preserved in either case.

## Input bounds and evidence identity

Contexts must be readable at the declared fields; guest stack and module data
must be writable/readable as the original requires. +786FC receives two
writable words. No caller assumes an out-of-contract null context, malformed
owner or invalid game allocation. No new null checks change original behavior.
All complete bodies have real function starts and no secondary entrypoints.
Baseline master is 69e8f8238a18ddbef639320647192ebee91c2bbc.
PRX SHA-256 is 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Raw instruction file offset is 96 plus module offset. The local generated
EU oracle bodies have these identities; no generated/game data is published.

| Function | Size | Original generated line | Body SHA-256 |
|---|---|---|---|
| 09E7767C | 136 | 19429 | 34306fadc3b06508fb53491d295b5c56ebfe97a01b963e68d12824f566139168 |
| 09E77B28 | 140 | 19805 | 097721d9677b9c3e6a6a1a195c5c3e174c4c7f41adb9914ce549a4a92eb0526c |
| 09E77BB4 | 140 | 19850 | 23ed92792f2b69ec4431f26680064e2087f8edbfaa92f1771c704af59ada8725 |
| 09E78B88 | 96 | 21129 | 6c3e27b0a8bf8a3007ea85b34e349d1105bd6caccf115a02a15da57de344b18c |
| 09E78C34 | 128 | 21181 | e5a353c495a653b740971b45d8c4e7209849599c20842d2f09a62f5995077443 |

## Independent tests

Each host mode passed 20,480 vectors. One uses controlled callees; the other
executes the complete original occupied counter for both owners/all five
slots while controlling the remaining helpers. Both modes also passed
undefined-behavior trap instrumentation, with strict warnings. Compare all
GPRs, HI/LO, native calls/arguments, 24-byte context and 48 surrounding stack
bytes. Deterministic values cover LP/hand-count zero, 999/1000/1001,
1499/1500, signed extrema and UINT_MAX, payload 1499/1500/1501, both owners,
post-call owner mutation and independently varying call results. Pair outputs
cover -1000/-999 and signed/wrapping-sum boundaries.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f4db54(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f4db54/originalOccupiedCount/' >"$tmp/life_gates_originals.inc"
for addr in 09e7767c 09e77b28 09e77bb4 09e78b88 09e78c34; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >>"$tmp/life_gates_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/early_life_gates/driver.cpp decomp/libduel_eng/early_context_life_gates.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -DTF_REAL_OCCUPIED_COUNT -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/early_life_gates/driver.cpp decomp/libduel_eng/early_context_life_gates.cpp -o "$tmp/real-test"
"$tmp/real-test"
~~~

Independent original-instruction comparison passed 20,480 executions across
09E6B800 and 09000000 bases. All 160 instruction offsets were visited. It
compares call-time context and stack memory, integer/HI/LO state, call order,
final context, stack and surrounding module data. Controlled +786FC writes
both guest output words through its actual guest argument before clobbering
volatile registers. Tests use the locally supplied hash-checked original PRX.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/early_life_gates/native_driver.cpp \
    decomp/libduel_eng/early_context_life_gates.cpp -o /tmp/life_gates.so
python3 tools/test/tf1effects/early_life_gates/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/life_gates.so
~~~

These are bounded caller-contract checks, including a real occupied-counter
callee mode, rather than proof of every unresolved helper. No purity or
writable regions are asserted for the callbacks, so the engine verifier skips
in-game differential comparison. Runtime execution coverage remains unverified.
Strict MinGW compilation and the official static scanner passed. The larger
contribution stays draft when runtime coverage cannot be established.

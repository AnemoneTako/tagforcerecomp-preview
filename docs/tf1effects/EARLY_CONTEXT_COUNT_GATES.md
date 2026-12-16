# EU early context count gates

These three complete callbacks use the verified 16-byte guest prologue with
ra at +12. CallbackFrame preserves that area, saves the specified contiguous
s-registers and restores from guest memory. Unused frame bytes stay untouched.
The helper applies only to the matching prologue, with no alternate stack
layout inferred. It cannot be copied. Original EU module base is 09E6B800.

## +BBD8, phase-dependent opposite-side positive count

The sole explicit argument is context in r4. Save ra only. Load the phase
word at module+111C6C into r3. If exactly three, read owner into r3, leave
r2=1 and call occupied-monster counter +E2354 with 1 minus owner in r4.
All remaining argument registers retain their original values. Set
ra=module+BC08. Return whether the result is strictly positive signed.

For every other phase, leave r3=phase and r2=owner. Call +E2580 with
opposite owner, one, zero and original r7 in r4–r7, retaining r8–r11.
Set ra=module+BC24. Return whether the result is strictly positive signed.
The latter helper's broader meaning remains unresolved. Preserve all callee
volatile residuals and HI/LO except the boolean r2. Restore guest ra/sp.

## +D3E8, source query and occupied-monster threshold

Save s0 and ra at guest frame +8/+12 and set s0=context. Read full source
byte into r2, then call unresolved helper +5DEC with owner in r4 and all
other live arguments retained. Set ra=module+D404. A negative signed result
returns zero immediately. Otherwise reload source byte from the saved
context pointer, even if the callee changed its owner, and leave that full
byte in r2. Call occupied-monster counter +E2354 with the reloaded owner,
ra=module+D41C and live remaining arguments. Accept if its result is at
least two signed. Preserve the last callee's other volatile registers and
HI/LO. Restore saved s0/ra and sp.

## +D524, source turn and early-phase negative query

Save ra only. Read full source byte into r3 and owner bit into r4. Compare
the full turn-player word at module+111C60 with owner. Mismatch returns
zero without changing r1. Otherwise read the phase word into r2 and set
r1=(phase < 2) unsigned. Only phase values zero and one reach helper +5DEC.
Other values return zero. The query retains current r4–r11, r2=phase,
r3=source byte and r1=1, with ra=module+D56C. Return whether its result
is negative signed. Preserve its other volatile residuals and HI/LO.
Restore guest ra/sp. No game-specific interpretation is assigned to +5DEC.

## Differential tests

The generated-EU oracle compares full integer registers at calls and return,
HI/LO, context mutation and the entire 16-byte guest frame. Controlled
callees vary source owner after calls and all volatile scratch registers,
with results 0, 1, 2, 3, UINT_MAX, INT_MIN and INT_MAX. Phase values 0–7,
turn words 0–3 and context byte variations cover acceptance and rejection.
Each mode has 12,288 cases. A second mode executes the complete original
occupied-monster counter over both players and all five monster slots.
Other callees remain controlled. Optimized and UBSan runs agree in both
modes. This establishes bounded caller contracts and does not prove every
possible callee behavior or memory state.

Run from the repository root with locally generated original EU source.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f4db54(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f4db54/originalOccupiedCount/' >"$tmp/count_gates_originals.inc"
for addr in 09e773d8 09e78be8 09e78d24; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >>"$tmp/count_gates_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/early_count_gates/driver.cpp decomp/libduel_eng/early_context_count_gates.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -DTF_REAL_OCCUPIED_COUNT -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/early_count_gates/driver.cpp decomp/libduel_eng/early_context_count_gates.cpp -o "$tmp/real-test"
"$tmp/real-test"
~~~

Independent Unicorn caller tests passed 2048 vectors per function at both
EU and 09000000 bases, totaling 12,288 original-instruction executions.
All 64 instruction offsets were visited. They compare full call/register
traces, HI/LO, frame and data with controlled callee mutations.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/early_count_gates/native_driver.cpp \
    decomp/libduel_eng/early_context_count_gates.cpp -o /tmp/early_count_gates.so
python3 tools/test/tf1effects/early_count_gates/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/early_count_gates.so
~~~

Tests require private local original EU inputs and validate the PRX hash.
No original bytes or generated implementation are distributed. These swaps
have neither pure nor regions declarations, so the engine verifier skips
in-game differential comparison. Runtime compatibility is reported separately.

# EU early context filter gates

These six complete callbacks are independent C++ implementations of the EU
instruction contracts. The original module base is 09E6B800. Offsets and names
describe observed behavior; unresolved helper addresses do not establish card
rules. Registration associations in the private inventory supplied candidates,
not the semantics. No US implementation was used.

Each callback saves ra and s0 at +12/+8 in a 16-byte guest stack frame, sets
s0 to the context pointer and restores both registers from guest memory. Other
frame bytes stay unchanged. `CallbackFrame<1>` implements that exact shared
layout. The source byte at context+2 supplies owner bit zero. Context+0 is an
unsigned card-id halfword. Neither is a physical-card serial.

## Per-function contracts

| EU function | Offset | Complete acceptance rule |
|---|---|---|
| 09E77520 | +BD20 | Opposite occupied count nonzero, +3440(owner,0) nonnegative signed, +EA444(owner,4) nonzero. |
| 09E77794 | +BF94 | +B6DC(initial arguments) nonzero, then own occupied count less than opposite count signed. |
| 09E7899C | +D19C | +6FF8(owner) nonzero, then +6B2C(context,opposite,1) nonzero or +5DEC(owner) negative signed. |
| 09E78A08 | +D208 | +6FF8(owner) nonzero, then +6B2C(context,opposite,0) nonzero or +5DEC(owner) negative signed. |
| 09E78A78 | +D278 | +DADC0(opposite,11,fullCardId) zero, then +5DEC(owner) negative signed. |
| 09E78B10 | +D310 | +6FF8(owner) nonzero, +6B2C(context,opposite,0) zero, then opposite occupied count below two signed. |

Every rule short-circuits in the table's call order. Each dependent owner load
is repeated after the preceding call, allowing callee context mutations. No
null check or alternate failure result is introduced. Inputs require a readable
context, writable guest stack and valid module/callee memory as in the original.
The occupied counter is +E2354. Other helper semantics remain unresolved.

For +BF94, the opposite count is saved in s0 only after loading the source byte
for the next query. This preserves the context access and s0 value observed by
the two different calls. Signed comparison accepts negative counts where the
native comparison does. No extra count bounds are imposed.

For +D19C, the second call sees owner in r2 and the first callee's residual r3.
For +D208 and +D310, it instead sees r2=1 and r3=owner. All three send context,
opposite owner and their mode in r4-r6. r7-r11 retain their live values. Final
+5DEC calls retain the complete source byte in r2 before owner masking into r4.
+D278 sends the original unsigned full card-id halfword in r6 and numeric zone
11 in r5. It does not interpret any serial or target bits as a card id.

+BD20's first call sees r2=1 and r3=owner. Each subsequent query sees the newly
loaded full source byte in r2. Its zero test differs from a positive signed
test; a negative first count can proceed. Its intermediate negative query
rejects and its final unsigned nonzero query produces a canonical boolean.
All functions preserve final callee residual integer registers and HI/LO except
the specified boolean r2, saved s0, ra and restored stack pointer. Source code
sets the relocated native return address before each call. There are no
secondary entrypoints in the reviewed complete function bodies.

## Evidence identity

Baseline master is 69e8f8238a18ddbef639320647192ebee91c2bbc. The original EU PRX
SHA-256 is 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Instruction ranges are module offset plus the complete size below, located at
file offset 96 plus module offset in that local original PRX. The locally
translated `gen/libduel_eng.c` function bodies have these identities. Game
inputs and generated bodies are deliberately absent from the contribution.

| Function | Size | Original generated line | Body SHA-256 |
|---|---|---|---|
| 09E77520 | 112 | 19320 | a209366f067155a73ad12068e59b21928277e3acde70e224fb11313233830cf8 |
| 09E77794 | 84 | 19516 | c271370005ff74d3c97e09a92f700ea43a96554cfa50f87b76ec522e40eeda63 |
| 09E7899C | 108 | 20973 | f19ab17f1b9532add16442071dd337b9f9ea7af90c85de4c4e3a63b89789543f |
| 09E78A08 | 112 | 21008 | fd753a7793217c19cf40b44ef42c66af69bfb398d6f6d3d4040565a4a6f88ac7 |
| 09E78A78 | 88 | 21044 | d59f934f2f7f0a7a51d54b792d1595193673b6d4d2f272b58f9ffc8a06efd190 |
| 09E78B10 | 120 | 21091 | 04294a1c45c45c4837841720d0af14ef25317050891144342686801633be2459 |

## Reproducible differential checks

The host harness compares complete integer registers, HI/LO, native call
arguments and ordering, changed context and guest stack against the complete
locally generated EU bodies. It varies result boundaries 0,1,2,3,UINT_MAX,
INT_MIN,INT_MAX, volatile clobbers and post-call context owner changes. A second
mode uses the complete original occupied-monster counter on both owners and
all five slots, with the other unresolved helpers controlled. Each mode passed
24,576 cases with strict host warnings. The same two modes passed with undefined-behavior trap instrumentation. These caller tests prove bounded
callee contracts; they do not prove all real helper behavior.

From the repository root, extract the local oracle and run both modes.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f4db54(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f4db54/originalOccupiedCount/' >"$tmp/filter_gates_originals.inc"
for addr in 09e77520 09e77794 09e7899c 09e78a08 09e78a78 09e78b10; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >>"$tmp/filter_gates_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/early_filter_gates/driver.cpp decomp/libduel_eng/early_context_filter_gates.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -DTF_REAL_OCCUPIED_COUNT -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/early_filter_gates/driver.cpp decomp/libduel_eng/early_context_filter_gates.cpp -o "$tmp/real-test"
"$tmp/real-test"
~~~

The independent instruction test passed 24,576 Unicorn executions at bases
09E6B800 and 09000000, with all 156 instruction offsets visited. It compares
full call traces, GPRs, HI/LO, context, surrounding module data and guest stack.
Callee results vary independently by call ordinal to cover all short-circuit
branches. It reads only the user's local original PRX and verifies its hash.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/early_filter_gates/native_driver.cpp \
    decomp/libduel_eng/early_context_filter_gates.cpp -o /tmp/filter_gates.so
python3 tools/test/tf1effects/early_filter_gates/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/filter_gates.so
~~~

These six registrations declare neither purity nor writable regions because
unresolved callees can have effects beyond this caller contract. Consequently
the engine verifier skips their in-game differential comparison. Compatibility
replays, compilation and static registration checks do not establish runtime
execution coverage. Runtime coverage remains unverified until individually
observed and reported. The contribution remains on the larger batch branch.

Strict MinGW compilation and the official static scanner passed for all six
real starts. A full Wine/MinGW game build succeeded in the private Linux mirror
with the previously documented baseline compatibility overlays. The official
session command stopped at missing Windows MSYS2 (`C:\msys64`) on Linux.
The separate Wine replay is a compatibility check with copied saves; its
coverage is recorded in the private audit and does not imply these callbacks
were compared by the runtime verifier.

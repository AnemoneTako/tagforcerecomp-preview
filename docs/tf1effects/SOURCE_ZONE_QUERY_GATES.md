# EU source-zone and query gates

These fifteen complete callbacks derive from reviewed EU instruction streams
and complete local generated bodies. Names describe proven caller contracts,
not card effects inferred from table registrations. No US implementation was
used. Native dependencies whose complete purpose is unresolved retain
address-derived labels. Module base is 09E6B800 and every native return address,
callee and data/function-pointer argument follows the executing module copy.

## Shared ABI and context access

Source byte at context+2 supplies owner bit zero and zone bits one through
five. Context+3 bits four and five supply the source group. Full unsigned
card-id halfword is at context+0. Masked owner, card id, source group, zone,
physical identity and callback event are not interchangeable. Every dependent
source/owner/zone access is repeated after the corresponding native call,
allowing context mutations and volatile-register clobbers.

Each callback reserves sixteen guest bytes with saved ra at +12. Callbacks
saving only s0 store it at +8. Those saving s0/s1 store them at +4/+8. The
shared `CallbackFrame` restores the saved guest values and stack pointer,
leaving all unused frame bytes unchanged. The source-group dispatcher saves
ra only. Complete bodies have real function starts and no secondary entries.
Remaining r4-r11 arguments are forwarded live unless the contract below
explicitly changes or saves them. Final integer and HI/LO callee residuals
remain intact except r2's specified result and restored callee-save state.

## Per-function acceptance and call boundaries

### +15B94, source-zone-adjusted count

Save context in s0, load full source byte into r2 and full card halfword into
r5. Query +E2040(owner,fullCardId), return +15BB4. Reload source zone after the
call. Leave r3=(zone<11), subtract that bit from the returned word modulo
2^32 and accept when the adjusted result is at most zero signed. A source
zone below 11 changes the threshold, including the INT_MIN-minus-one wrap to
INT_MAX. The implementation therefore uses wrapped subtraction before signed
comparison. This common gate is tested as a complete function and as the
actual new nested C++ callee in related callbacks.

### +15C40, owner gate and raw context delegate

Save first context in s1 and original second argument in s0. Load full source
into r2 and call +6FF8(owner), return +15C64. Zero rejects. Otherwise call
+15B44(savedFirst,savedSecond), return +15C78. Return its complete raw result,
including negative/noncanonical values. The saved pair survives argument
clobbers; no unproven second-argument interpretation is added.

### +168D0, source gate and opposite mode 0/1 query

Save context in s0 and call +15B94 with all original arguments, return +168E4.
Zero rejects. Otherwise reload source, mask owner into r2 and query
+E2580(otherOwner,0,1,live r7), return +16908. Return signed positive only.
This mode's r5/r6 values differ from the nearby opposite mode 1/0 callback.

### +16A10, relocated filter and context-owner threshold

Save context in s0 and full source in r2. Call +E243C(owner,module+FC170),
return +16A34. The second argument is a guest function/data address observed
in the original relocation, never a host function pointer. Zero rejects.
Otherwise reload source into r2 and call +677A4(context,newOwner), return
+16A4C. Accept a signed result at least two. Higher source flags remain in
r2 while the owner argument is masked.

### +16A88, source-group dispatcher

Save ra only. Decode context+3 bits four/five into r2. If zero, call +15B94
with original arguments and r2=0, return +16AAC, and retain its raw return
word. Otherwise load full source into r2 and query +3440(owner,0), return
+16AC0. Accept signed nonnegative. It does not canonicalize a nonzero raw
+15B94 result on the zero-group route.

### +16B7C, source gate and opposite zone-10 query

Save context in s0. Call +15B94 with original arguments, return +16B90.
Zero rejects. Otherwise reload masked owner into r3, leave r2=1 and call
+E1F58(otherOwner,10), return +16BB4. Return signed positive only. Zone 10
is the exact numeric argument; the unresolved helper's full semantics are
not assigned from that constant.

### +16E84, absence of source card 4284 and owner query

Save context in s0, load full source into r2 and call +E2040(owner,4284),
return +16EA4. Any nonzero result rejects, including negative values.
Zero proceeds to a source reload and +3440(newOwner,0), return +16EC0.
Accept signed nonnegative. Card id 4284 remains an explicit verified numeric
filter without a guessed card-effect name.

### +17384, owner gate and opposite mode 1/0 query

Save context in s0. Load full source into r2 and call +6FF8(owner), return
+173A0. Zero rejects. Otherwise reload source, mask owner into r2 and call
+E2580(otherOwner,1,0,live r7), return +173C0. Accept signed positive only.
This caller does not reuse the mode 0/1 argument setup of +168D0.

### +17BA4, own occupied count greater than opposite count

Save context in s0. Leave r2=1 and masked owner in r3, then call occupied
counter +E2354(oppositeOwner), return +17BC8. Reload the full source byte
into r3 before replacing s0 with the first count. Count the new own side,
return +17BD8. Return saved opposite count<own count signed. The order of
context read and s0 update matters to native call traces and is retained.

### +17BEC, nonpositive owner query and count threshold

Save context in s0, load full source into r2 and call +5DEC(owner), return
+17C08. Positive signed result rejects. Zero and negative results proceed
through a source reload and +E2354(newOwner), return +17C20. Accept signed
count at least two. This includes zero in the first accepted result set.

### +17D58, second relocated filter and raw context delegate

Save first context in s1 and original second argument in s0. Keep full
source byte in r2 and call +E243C(owner,module+FC188), return +17D84.
Zero rejects. Otherwise call +17C38(savedFirst,savedSecond), return +17D98.
Return raw delegate r2 unchanged. The +FC188 pointer is distinct from +FC170
and relocates independently; no host pointer enters guest registers.

### +190EC and +19CBC, source gate and boolean delegates

Save first context in s1 and original second argument in s0. Call +15B94
with original arguments, return +19108 or +19CD8 respectively. Convert the
result to unsigned nonzero. Zero rejects; the second call must observe r2=1
even if the controlled first callee returned a noncanonical word. Delegate
on the saved pair to +1905C or +190BC, return +19120 or +19CF0. Return unsigned
nonzero of the delegate result. A narrow template shares only these exact
contracts and differing callee/return constants.

### +192EC, owner gate and own mode 1/1 query

Save context in s0. Load full source into r2 and call +31DDC(owner), return
+19308. Zero rejects. Otherwise reload full source into r2 and call
+E2580(newOwner,1,1,live r7), return +19324. Accept signed positive only.
The queried side is own, unlike the nearby opposite-side wrappers.

### +19AE4, opposite occupied count and raw context delegate

Save first context in s1 and original second argument in s0. Put masked
owner in r3 and one in r2. Count +E2354(otherOwner), return +19B10. Zero
rejects and every nonzero word proceeds. Call +15BE0(savedFirst,savedSecond),
return +19B24, and return its complete raw word. Signed-negative controlled
counts are nonzero and must not be changed into positive-only rejection.

## Evidence identity and supported bounds

The complete original callbacks access readable engine contexts and writable
guest frames. Delegated second arguments remain opaque guest words whose
callee contracts are not expanded here. Owners/zones/groups are extracted
at their exact native widths. No artificial null-context behavior, range
validation or speculative failure handling changes the original callers.
Baseline master is 69e8f8238a18ddbef639320647192ebee91c2bbc.
PRX SHA-256 is 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Raw instruction file offset is 96 plus module offset. Local generated oracle
identities follow. No original bytes, generated bodies or private source
archives are included in the contribution.

| EU function | Size | Original generated line | Body SHA-256 |
|---|---|---|---|
| 09E81394 | 76 | 32015 | 1554946ed3487f2669e06af2a9488e58f644aca788007dfc37c72b6ba70e0203 |
| 09E81440 | 76 | 32066 | 446509a872484d6080a85d5dd4d524c02314923cbf58c65db690721609f7f773 |
| 09E820D0 | 76 | 33046 | aa35dc9f0632e48226473db9eb9b09ee19e96908d616bb7fce8255e611773712 |
| 09E82210 | 84 | 33146 | 7df346ba3f0797bd4e71f6982582364536c779c792bfc938508e2a99a1a9116c |
| 09E82288 | 76 | 33183 | 4365b162af3fbdc60adf96501f7c4d0ff35c84d034f8fd22db023728b5460e08 |
| 09E8237C | 76 | 33253 | 261abd5a5884828e2d55032696a18e5c20d764341d162e1f5ac78362abc467d6 |
| 09E82684 | 84 | 33497 | 0c8e9e6a9be6f77e3209c0839594cd1afb40efde394350212f96e72f12d5da2b |
| 09E82B84 | 80 | 33904 | 0f7d06ed10692b383718d1f14e1337bd5ad0a09176887e8a80efe340765896d2 |
| 09E833A4 | 72 | 34531 | ce552ca216d14d30d227ecfe4827325a5583f74d7b8ba0963302da9e1d0ac43e |
| 09E833EC | 76 | 34551 | 3b77506446e1e33a87554040ffda52cd5ff518dd4daf8a18113b2a0f23f64508 |
| 09E83558 | 84 | 34660 | 5f7c8af1c1c04c28a8a0591ef82216d2e38c655ce5840b4e58e8afd6fea7c5c8 |
| 09E848EC | 76 | 36181 | 1e9a2e73f575ec3f745a7179b5fb9a87ccf37fa6a21ac555daf7c2054e73b58c |
| 09E84AEC | 76 | 36330 | 9051d12edacdf85d098d5f155b164775ccf2fc9e6b73895f4b8553bac3c85f08 |
| 09E852E4 | 84 | 36949 | 2ab7b8c3f79299645c205b1cb4d6d6e7c91caad135d09e192579ff3567f6a44f |
| 09E854BC | 76 | 37096 | 9384601e21e332127bc5df3a7d0501207d12287a03efbfd5078174c0c99b30f8 |

## Reproducible differential tests

Both host modes passed 61,440 vectors each with strict warnings and again
under undefined-behavior trap instrumentation. The controlled mode varies
callee return words over 0,1,2,3,UINT_MAX,INT_MIN,INT_MAX independently by call
ordinal, clobbers volatile registers and HI/LO, and mutates context card/source.
It compares complete GPRs, HI/LO, native call/register traces, the complete
24-byte context and 48 surrounding guest stack bytes against whole original
EU functions. This tests short-circuiting, signed boundaries, raw/boolean
returns, wrapped subtraction and ownership reloads after calls.

The second mode runs the complete original occupied counter and, for nested
source-zone-gate calls, compares the complete original gate with the newly
registered C++ gate as an actual nested callee. Nested frame/call traces are
included. Other native helpers remain controlled, so the established contracts
remain bounded rather than complete proofs of all game/helper behavior.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f4db54(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f4db54/originalOccupiedCount/' >"$tmp/source_zone_originals.inc"
for addr in 09e81394 09e81440 09e820d0 09e82210 09e82288 09e8237c 09e82684 09e82b84 09e833a4 09e833ec 09e83558 09e848ec 09e84aec 09e852e4 09e854bc; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done | sed 's/^void libduel_eng_f_09e81394/void originalZoneGate/' >>"$tmp/source_zone_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/source_zone_gates/driver.cpp decomp/libduel_eng/source_zone_query_gates.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -DTF_REAL_CALLBACK_DEPENDENCIES -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/source_zone_gates/driver.cpp decomp/libduel_eng/source_zone_query_gates.cpp -o "$tmp/real-test"
"$tmp/real-test"
~~~

Independent original-instruction comparison passed 61,440 executions at
09E6B800 and 09000000 bases. All 293 instruction offsets were visited. It
compares call-time context and saved frame, all GPRs, HI/LO, argument/call
order traces, final context/stack and surrounding module data. The two
function-pointer relocations are checked against the observed offsets.
Only the locally supplied hash-checked original PRX is read.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/source_zone_gates/native_driver.cpp \
    decomp/libduel_eng/source_zone_query_gates.cpp -o /tmp/source_zone_gates.so
python3 tools/test/tf1effects/source_zone_gates/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/source_zone_gates.so
~~~

Strict MinGW compilation and the official static scanner passed for all
fifteen real starts. No purity or writable regions are asserted because
unresolved callees may have additional effects. The in-game verifier therefore
skips differential comparison of these registrations. Actual runtime coverage
remains unverified until individually observed and recorded. The larger
contribution remains draft if that required runtime coverage is unavailable.

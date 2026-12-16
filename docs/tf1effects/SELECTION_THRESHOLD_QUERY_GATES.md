# EU selection and owner threshold query gates

These 15 complete EU callbacks were written from independent review of
whole local original bodies and the actual EU instruction stream. Existing
registration associations supplied candidates; they do not prove card-effect
semantics. No US implementation or generated game code is included.

## Layout, calls and supported inputs

The EU module base is 09E6B800. Module data, callees and native return addresses
relocate with the running copy. Context+2 is the low source byte, owner is bit
zero, and context+0 is an unsigned full card-id halfword. Unknown fields retain
numeric names. Card ids, physical serials, zone, event and owner remain distinct.
Typed guest structures assert field offsets and widths. Valid contexts, guest
stack and engine allocations retain the original input domain; no unsupported
null checks or out-of-range pointer assumptions alter native behavior.

All unspecified native arguments r4-r11 remain live across calls. Arguments
saved by the original remain in C++ locals and corresponding saved guest
registers. Callee volatile integer/HI/LO clobbers and post-call context owner
mutations are allowed. Every dependent source load is repeated at its native
boundary. Raw delegate results and signed/unsigned boolean comparisons follow
the per-function contract; failure paths short-circuit in the documented order.

Sixteen-byte frames save ra at +12, s0 at +8 when alone, or s1/s0 at +8/+4
when paired. The shared `CallbackFrame` preserves unused bytes and restores
saved guest values. `PairQueryFrame` separately describes the verified 32-byte
layout with s0/ra at +8/+12 and two output words at +24/+28. No host stack
pointer replaces the guest output address. Layout sharing is restricted to
these measured matching prologues. Whole functions have no secondary entries.

## Function contracts and native boundaries

### 09E849E0, SelectedBelow1300ThenSourceGate

Select on context/owner with -1,0, rejecting negative. Resolve the saved
selection for the reloaded owner; only signed results below 1300 proceed
to source gate on the original pair. Final boolean lives in r2 and r3.

Native call-return sites are module+1920C, module+1922C, module+19244. The complete function spans 128 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E84B38, SourceGroupGateOrDeckBelowTwenty

Group zero returns raw source gate; other groups compare unsigned deck
count <20. Nonzero-group path retains owner and record-stride residues.

Native call-return sites are module+1935C. The complete function spans 96 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E84E9C, Card5134AbsentAndOwnerNonpositiveSourceGate

Require +E0C90(owner,5134,-1) zero and owner query signed <=0, then
return raw source gate on the saved pair. Ownership reloads after filter.

Native call-return sites are module+196C8, module+196E0, module+196F8. The complete function spans 112 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E84F0C, NegativeOwnerAndCardValueAtLeastContextValue

Require negative owner query, then compare signed +B8C28(owner,card,0)
against +49118(context). Save the first raw value in s0 before the latter
call. Accept first >= second, retaining context until the native save point.

Native call-return sites are module+19728, module+19748, module+19754. The complete function spans 96 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E84F6C, HandBelowThreeAndSourceQueryZero

Require unsigned hand count below three, then +EA3BC(owner) exactly
zero. The query sees owner in r4/r5, hand count in r2 and r1=1.

Native call-return sites are module+197B8. The complete function spans 96 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E84FCC, SelectedDescriptorQueryAtLeastFive

Nonnegative +5A18(owner,fullCardId,0) permits a native current-descriptor
lookup. Query its low 13-bit card id and require signed result >=5.

Native call-return sites are module+197E8, module+197F8, module+19804. The complete function spans 76 bytes. The private registration crosswalk has 2 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E85508, SerialQueryThenDelegateOrOtherCount

Query the physical serial bits 6..14 and full card halfword. Signed
result <3 routes to raw saved-pair delegate; otherwise require opposite
occupied count >=2. Preserve r1 and shifted serial word at call boundaries.

Native call-return sites are module+19D34, module+19D4C, module+19D64. The complete function spans 120 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E85A2C, OwnerGateOtherCountAndQuery1000

Require owner gate, nonzero opposite count and +6064(owner,owner,-1,1,0)
signed >=1000. The final explicit zero is r8; r9-r11 remain live.

Native call-return sites are module+1A248, module+1A268, module+1A290. The complete function spans 124 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E85E04, ContextValueCostAtLeastSavedOtherLife

Query +49118(context,owner) while s0 retains the original opposite
player's guest record. Accept wrapped result*500 >= that record's signed
LP after the call. Preserve native (result*31*4) r4 scratch and LP in r3.

Native call-return sites are module+1A640. The complete function spans 108 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E85EC0, LowOtherLifeOrThreeOwnOccupied

Opposite LP below 1201 accepts without counting and leaves r2=1.
Otherwise require own signed occupied count >=3. Keep r3=opposite LP,
r5=opposite record offset and r1 from the signed LP comparison.

Native call-return sites are module+1A714. The complete function spans 104 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E86150, OwnerGateOtherCountBelowTwoAndMode0Rejected

Require owner gate, opposite count below two signed, then rejection by
+6B2C(context,newOtherOwner,0). Each dependent source access reloads owner.

Native call-return sites are module+1A96C, module+1A98C, module+1A9B8. The complete function spans 128 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E863BC, OtherMode01AndContextOtherNonzero

Require +E2628(otherOwner,0,1) nonzero and then +49480(context,
newOtherOwner) nonzero. Preserve masked r2 first and r2=1/r3=owner second.

Native call-return sites are module+1ABE4, module+1AC08. The complete function spans 96 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E8687C, Card4837QueriesAndCombinedCountThree

Require +DF81C(owner,4837) nonnegative and +6EF0(newOwner,4837) zero,
then signed wrapped sum of own occupied count and +EA3BC(newOwner) >=3.
Save count in s0 only after the next source read, retaining native timing.

Native call-return sites are module+1B09C, module+1B0B8, module+1B0D0, module+1B0E0. The complete function spans 128 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E86A74, OwnerGatePositiveQueryAndThreeOtherOccupied

Require owner gate and signed-positive owner query, then opposite
occupied count >=3. First gate is unsigned nonzero; the middle is signed.

Native call-return sites are module+1B290, module+1B2A8, module+1B2C8. The complete function spans 108 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E86BC4, NegativeOwnerQueryOrMode0Accepted

Negative owner query accepts immediately; otherwise return nonzero
+6B2C(context,newOtherOwner,0), preserving r2=1/r3=owner at the final call.

Native call-return sites are module+1B3E0, module+1B408. The complete function spans 88 bytes. The private registration crosswalk has 3 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

## Original evidence identity

Baseline master is 69e8f8238a18ddbef639320647192ebee91c2bbc.
PRX SHA-256 is 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Raw instruction file offset is 96 plus module offset. Local generated oracle
body identities follow. Original bodies, tables and game bytes stay private.

| EU function | Size | Original generated line | Body SHA-256 |
|---|---|---|---|
| 09E849E0 | 128 | 36252 | 737eadda9ceefd873fc3816339dd3fabe06510c768a8016da35eb8596147279a |
| 09E84B38 | 96 | 36353 | cc66fbd51a7421ae0b68b4108b9cbadacbed80a839d81447f35f410d57bb1f9b |
| 09E84E9C | 112 | 36616 | 4c80d7d1faa64cb823b0c866d9b8f572912a01120cfb0589b573553b5b47c1f2 |
| 09E84F0C | 96 | 36652 | 2e864760be586ca2c7ae9429b430f75f2a44a2cb6877b757a727bc794720ca44 |
| 09E84F6C | 96 | 36681 | 972165bd2f28a212edbdea2954a52e1d170c0f88c2c8a411059247846eade872 |
| 09E84FCC | 76 | 36712 | c8ea21c26a69d688186676cd14b87f7249da400d1ef2289cc2dba9ae5ad79054 |
| 09E85508 | 120 | 37119 | 2b1f2c39b791102b6da01c9e79283fd1258041ca5bca288568a4493ef944c5c1 |
| 09E85A2C | 124 | 37541 | ee2d16badad49784747c874033014a4d0a42a1d3aa742c29120b9650eaa4db3d |
| 09E85E04 | 108 | 37842 | 2a60af8ae8d398c3847f69c59114ccb1136e7ca67747718b42c6edc2974e542f |
| 09E85EC0 | 104 | 37898 | b62fe8f89f646c46e35bca8eaa15a686ae67e70b136acea5c036ce0e57889dcd |
| 09E86150 | 128 | 38097 | 6d22f88b48735569941c0d368ae26f73ae8c235307737b02731fcffcf6008d0d |
| 09E863BC | 96 | 38297 | 106fec98862540c5443027346b71fe1835939c18cf312386735c963d5915d84a |
| 09E8687C | 128 | 38671 | 96eb9fcd540def9220bb15296593d6572926ef31717ca788d63c25748701e240 |
| 09E86A74 | 108 | 38830 | 4c6a1f36ec80326c5e3941bf4db91a22d7f0c56c0068935a12721c0732402457 |
| 09E86BC4 | 88 | 38937 | 413fa5b5d3319cfd6c18ce2cc42761c8197e71a21fb5dff3b5293b8bccf653a2 |

## Reproducible differential verification

Each host mode compares 61,440 complete-oracle cases with strict
warnings. Controlled callees vary zero, signed negatives/extrema, UINT_MAX,
comparison thresholds, independent call-ordinal results, volatile registers,
HI/LO and post-call context ownership. The additional mode executes the complete original occupied counter and source-zone gate with controlled remaining helpers.
Other helpers remain controlled. Both modes also run with undefined-behavior
trap instrumentation. Compare full GPRs/HI/LO, calls and arguments, context,
guest stack and exact-width fields. These prove the documented bounded caller
contracts, not every possible real unresolved callee or game state.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09e81394(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/^void libduel_eng_f_09e81394/void originalZoneGate/' >"$tmp/threshold_originals.inc"
sed -n '/^void libduel_eng_f_09f4db54(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/^void libduel_eng_f_09f4db54/void originalOccupiedCount/' >>"$tmp/threshold_originals.inc"
for addr in 09e849e0 09e84b38 09e84e9c 09e84f0c 09e84f6c 09e84fcc 09e85508 09e85a2c 09e85e04 09e85ec0 09e86150 09e863bc 09e8687c 09e86a74 09e86bc4; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >>"$tmp/threshold_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/selection_threshold_gates/driver.cpp decomp/libduel_eng/selection_threshold_query_gates.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -DTF_REAL_DEPENDENCIES -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/selection_threshold_gates/driver.cpp decomp/libduel_eng/selection_threshold_query_gates.cpp -o "$tmp/real-test"
"$tmp/real-test"
~~~

Independent original-instruction comparison executes 61,440 vectors
at bases 09E6B800 and 09000000, with complete instruction-offset coverage
required by assertion. It compares call-time memory, register/HI/LO and call
traces, plus final context, frame and surrounding module data. It validates
the locally supplied original PRX hash and each observed relocated address.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/selection_threshold_gates/native_driver.cpp \
    decomp/libduel_eng/selection_threshold_query_gates.cpp -o /tmp/selection_threshold_query_gates.so
python3 tools/test/tf1effects/selection_threshold_gates/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/selection_threshold_query_gates.so
~~~

No purity or writable regions are asserted for these effectful query chains.
The runtime verifier consequently skips their in-game differential comparison.
Actual game execution coverage remains unverified until individually observed.
Compilation, static registration and compatibility replay do not establish
callback runtime coverage. The larger contribution stays draft when required
runtime comparison is missing. Build/replay outcomes are reported separately.

The mutable-player-record extension additionally changes both players' LP,
hand/deck counts, unknownF8 and state flags inside controlled callees. It
compares those fields at each original-instruction call boundary and the
complete surrounding module region at return. Host tests snapshot/restore
that entire region before comparing original and C++ runs. This tests that
post-call player data is re-read rather than cached across callee effects.
The original-instruction oracle still uses the original game instructions;
only declared callee side effects are controlled.

Both host modes and their undefined-behavior trap builds passed after the mutable-data extension. Independent MIPS comparison passed 61,440 executions at both bases with all 402 instruction offsets visited. Strict MinGW compilation and the official static scanner passed. The combined 100-swap private-mirror executable built successfully; actual runtime coverage is reported in the batch validation summary.

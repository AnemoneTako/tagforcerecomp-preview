# EU context selection and player-query gates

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

### 09E7BE94, OwnQueryThenSavedPairDelegate

Null second context rejects. Require a nonzero +49480(first,ownOwner),
then delegate +103F4 on the saved pair, returning its complete raw result.

Native call-return sites are module+106C4, module+106D8. The complete function spans 96 bytes. The private registration crosswalk has 4 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E7BEF4, OtherQueryThenSavedPairDelegate

As above, query the opposite owner instead, retaining r2=1/r3=owner
at that boundary. The final delegate still receives the original pair.

Native call-return sites are module+1072C, module+10740. The complete function spans 104 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E7BF5C, ContextGateThenSavedPairDelegate

Null second context rejects. Require +15BE0 on original arguments,
then return raw +103F4(savedFirst,savedSecond), preserving saved s0/s1.

Native call-return sites are module+10788, module+1079C. The complete function spans 92 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E7C2DC, TargetPairOwnAdjustmentNegative

Null second context rejects. Fill a pair from that context into guest
frame+24, then select the new first-context owner's signed-negative word.
This function has a 32-byte frame, saved ra/s0 at +12/+8, and two outputs.

Native call-return sites are module+10B04. The complete function spans 80 bytes. The private registration crosswalk has 2 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E7C3C8, ContextGateOtherMode11Nonzero

Require +B6DC, then nonzero +E2628(otherOwner,1,1). The latter receives
masked owner in r2, unlike callbacks retaining the full source byte.

Native call-return sites are module+10BDC, module+10BFC. The complete function spans 88 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E821B0, SourceGateAndHandAtLeastSix

Require source gate, then unsigned hand count >=6 for the reloaded owner.
Preserve native owner*stride HI/LO and r3 residues even without a later call.

Native call-return sites are module+169C4. The complete function spans 96 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E82494, Zone11AbsentAndContextQuerySeven

Require +DADC0(owner,11,fullCardId) zero, then signed +677A4(context,
reloadedOwner) >=7. Both native calls see the full current source in r2.

Native call-return sites are module+16CB8, module+16CD4. The complete function spans 88 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E824EC, HandAtLeastThreeAndSourceQueryBelowThree

Require unsigned hand count >=3, then signed +EA3BC(owner) <3.
Keep owner in r4/r5, hand count in r2, r1=0 and native stride residues
at the query. A hand-count failure leaves r1=1 and returns zero.

Native call-return sites are module+16D38. The complete function spans 92 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E829C0, FilterAndPositiveOwnerThenSourceGate

Require relocated filter and signed-positive owner query, then return
raw source gate on the original saved pair. Ownership reloads after filter.

Native call-return sites are module+171EC, module+17204, module+1721C. The complete function spans 112 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E82AE4, OtherThresholdAndPlayerF8Empty

Require nonzero +E366C(oppositeOwner), then inspect the reloaded owner's
unsigned unknownF8 halfword. Accept when its low 13 bits are zero.

Native call-return sites are module+17308. The complete function spans 112 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E82CF4, OwnerGateOrNegativeQueryOrOtherThreshold

Accept a nonzero owner gate or negative signed owner query immediately.
Otherwise require signed +49480(context,newOppositeOwner) >=2, preserving
r2=1/r3=owner setup. Each dependent query reloads the changed source.

Native call-return sites are module+17510, module+17528, module+1754C. The complete function spans 112 bytes. The private registration crosswalk has 2 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E83764, SelectedDescriptorQueryAtLeast1801

Require +5A18(owner,fullCardId,0) nonnegative, resolve the native current
descriptor pointer, then query its low 13-bit card id. Accept signed result
>=1801, retaining that comparison in r1. No host pointer replaces the guest.

Native call-return sites are module+17F80, module+17F90, module+17F9C. The complete function spans 92 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E83B1C, LowLifeCardQueryPositive

Require signed own LP <4001, then +B8C28(owner,fullCardId,0,owner)
signed positive. Retain LP in r2, stride in r3/HI/LO, and r1=1 at the call.

Native call-return sites are module+1836C. The complete function spans 96 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E83CB4, PlayerFlag17ClearAndQuery

Reject player-state flag bit 17, otherwise return unsigned nonzero
+D82DC(owner,owner). Preserve r2=0 and native multiply residues at that call.

Native call-return sites are module+18500. The complete function spans 92 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E8485C, SelectedOwnerQueryAtLeast1300

Select +646C(context,owner,UINT_MAX,0). Negative rejects in both r2/r3.
Otherwise resolve +EEA04(newOwner,selection) and require signed >=1300,
returning the final boolean in both r2 and r3.

Native call-return sites are module+19080, module+190A0. The complete function spans 96 bytes. The private registration crosswalk has 51 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

## Original evidence identity

Baseline master is 69e8f8238a18ddbef639320647192ebee91c2bbc.
PRX SHA-256 is 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Raw instruction file offset is 96 plus module offset. Local generated oracle
body identities follow. Original bodies, tables and game bytes stay private.

| EU function | Size | Original generated line | Body SHA-256 |
|---|---|---|---|
| 09E7BE94 | 96 | 25337 | 732b19408884344c8cf5ac6a982120824c9f088fb2a2e8cba08c98711370f65d |
| 09E7BEF4 | 104 | 25369 | 7a8ac50624b83c78876496bbc08bd6374742afaec31166a00bdb60af7d5572d5 |
| 09E7BF5C | 92 | 25403 | 74134c5646b0d5c5222d9d934e099b6169f18c2b251ae77d38292eb7456aadbb |
| 09E7C2DC | 80 | 25687 | 17c36a2c59ab80eb8d066ea1fee9ec3e8caf1664e70f217bfa3d1cfb3d3948d9 |
| 09E7C3C8 | 88 | 25759 | 56eb9d894b4a9a838ab9d43f62b8b86e69f8c99eaf2f5aed6c6a16d52449becd |
| 09E821B0 | 96 | 33117 | d85542320a191d2925dec5c19d2ba6062adbaf753bcc4244339f9bc6f4a1fe62 |
| 09E82494 | 88 | 33339 | f2eecf894d4c1ed11f200bd4f46f40a9450c993c7d60c0c9b66f52199b0196e2 |
| 09E824EC | 92 | 33367 | c981be19c97e386f8b1d61d6356438a26729204e0b71e309d07d396b922f4187 |
| 09E829C0 | 112 | 33758 | 292cdd6451896c82f66675318722572e1f59abac82ba9aebc4ae3af303b9e614 |
| 09E82AE4 | 112 | 33856 | 4a6ce385663af7ff76b1f6a64b9d07e45ae27caa32b725d2d2c9e25128ebb25e |
| 09E82CF4 | 112 | 34019 | 3336b3bfc188cb579f4cec04f1bbd9e431b423358baaef79cc4c1c9936de8392 |
| 09E83764 | 92 | 34818 | 07230ca56a7f251005024bdc71bc1ba63402fcb4b6defb0da2714c3bc7e91801 |
| 09E83B1C | 96 | 35105 | c5e8857409d08771bde28c6d5ffde4aa89d71a934c06bde410f7ab95b9b4b0ab |
| 09E83CB4 | 92 | 35228 | 598960e92f95e62d4022854e8f507194b79d09a59dba114bded5febef124691d |
| 09E8485C | 96 | 36138 | 23e0b1bfa1d62b1308e2be6627586e3f80de4c37fdd240bbe1a1fa10b9668fd4 |

## Reproducible differential verification

Each host mode compares 61,440 complete-oracle cases with strict
warnings. Controlled callees vary zero, signed negatives/extrema, UINT_MAX,
comparison thresholds, independent call-ordinal results, volatile registers,
HI/LO and post-call context ownership. The additional mode executes the complete original source-zone gate with its native frame and callee boundary.
Other helpers remain controlled. Both modes also run with undefined-behavior
trap instrumentation. Compare full GPRs/HI/LO, calls and arguments, context,
guest stack and exact-width fields. These prove the documented bounded caller
contracts, not every possible real unresolved callee or game state.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09e81394(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/^void libduel_eng_f_09e81394/void originalZoneGate/' >"$tmp/selection_originals.inc"
for addr in 09e7be94 09e7bef4 09e7bf5c 09e7c2dc 09e7c3c8 09e821b0 09e82494 09e824ec 09e829c0 09e82ae4 09e82cf4 09e83764 09e83b1c 09e83cb4 09e8485c; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >>"$tmp/selection_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/context_selection_gates/driver.cpp decomp/libduel_eng/context_selection_query_gates.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -DTF_REAL_SOURCE_GATE -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/context_selection_gates/driver.cpp decomp/libduel_eng/context_selection_query_gates.cpp -o "$tmp/real-test"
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
    tools/test/tf1effects/context_selection_gates/native_driver.cpp \
    decomp/libduel_eng/context_selection_query_gates.cpp -o /tmp/context_selection_query_gates.so
python3 tools/test/tf1effects/context_selection_gates/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/context_selection_query_gates.so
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

Both host modes and their undefined-behavior trap builds passed after the mutable-data extension. Independent MIPS comparison passed 61,440 executions at both bases with all 362 instruction offsets visited. Strict MinGW compilation and the official static scanner passed. The combined 100-swap private-mirror executable built successfully; actual runtime coverage is reported in the batch validation summary.

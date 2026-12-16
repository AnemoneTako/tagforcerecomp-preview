# EU five-zone scans and related query gates

These 11 complete EU callbacks were written from independent review of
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

### 09E826D8, AnyZoneResolvedCardQueryNonzero

Scan five indices in order. Nonzero +48F1C(context,owner,index) permits
+EEA84(newOwner,index), then +B8C28(newOwner,fullCardId,resolvedIndex).
Return one on first nonzero final result; otherwise exhaust all five.
Reload source between calls and preserve index in s0, context in s1.

Native call-return sites are module+16F04, module+16F1C, module+16F30. The complete function spans 144 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E82840, SourceGroupGateOrOtherModeAndCountZero

Group zero returns raw source gate. Other groups require +E367C(other,
1,0,0) zero and opposite occupied count exactly zero, reloading owner
between queries. Signed negatives remain nonzero for both rejection tests.

Native call-return sites are module+1707C, module+1709C, module+170B0. The complete function spans 128 bytes. The private registration crosswalk has 2 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E835AC, Source5792OrOccupiedAndCard6346OrPositiveOwner

Accept nonzero source count for card 5792 immediately. Otherwise require
own occupied count nonzero, then accept card-6346 query nonzero or signed
owner query positive. Every dependent owner is reloaded after the callee.

Native call-return sites are module+17DCC, module+17DE4, module+17DFC, module+17E14. The complete function spans 140 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E83EAC, OwnerGateFiveZoneSumAtLeastTwo

Require owner gate, then query all five zones with +E4ED0(owner,index,1)
and sum complete results modulo 2^32, without early exit. Accept signed
sum >=2. s2 holds context, s0 holds sum and s1 holds the next zone index.
The final loop comparison leaves r1=0, including wraparound sum cases.

Native call-return sites are module+186D4, module+186F8. The complete function spans 124 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E84A60, NegativeOwnerAndOtherSelectionAtLeast1300

Require negative owner query, nonnegative opposite-side selection,
then signed opposite-owner resolution >=1300. The final boolean is in
both r2/r3; the resolution sees r2=current owner and r3=1.

Native call-return sites are module+1927C, module+192A8, module+192D0. The complete function spans 140 bytes. The private registration crosswalk has 6 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E85338, LowOtherLifeOrCard6292OrOtherPositive

Opposite LP below 2401 accepts immediately. Otherwise accept nonzero
own card-6292 query or signed-positive opposite threshold query. Preserve
r2=1 and multiply residues at the first card-query boundary.

Native call-return sites are module+19B94, module+19BB4. The complete function spans 144 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E86334, OtherCard5652And6082AbsentThenDelegate

Both opposite-owner +E0C90 filters, cards 5652 then 6082 with -1,
must return zero before raw +15C1C(savedPair). Each filter reloads owner;
nonzero negatives also reject and never reach the delegate.

Native call-return sites are module+1AB68, module+1AB90, module+1ABA8. The complete function spans 136 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E86C9C, Card6540AbsentAndMode1OrOtherThreshold

Require own card-6540 query zero, then accept mode-one gate or signed
opposite context-owner query >=2. Mode-one call retains previous r3 and
masked owner in r2; fallback call instead has r2=1/r3=new owner.

Native call-return sites are module+1B4BC, module+1B4E0, module+1B504. The complete function spans 128 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E86D1C, Mode1OrOtherContextThreshold

Accept mode-one gate or signed opposite-context query >=2, preserving
incoming r3 at the first call and reloading owner before the fallback.
A negative nonzero mode-gate result is acceptance.

Native call-return sites are module+1B540, module+1B564. The complete function spans 96 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E86EB4, ContextValueQueryNonnegativeThenDelegate

Derive a context value and require +12214(newOwner,value,1) nonnegative.
On success return raw +15BE0 on the saved original pair. r3 retains the
full reloaded source and r2 retains the context value at the middle call.

Native call-return sites are module+1B6D0, module+1B6E4, module+1B6FC. The complete function spans 92 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

### 09E87194, OwnerQuery2000ThenSavedPairDelegate

Require signed +1478(owner,-1,0) >=2000, setting r1 from that comparison,
then return raw +15C1C on the saved pair. Source stays full in initial r2.

Native call-return sites are module+1B9C0, module+1B9DC. The complete function spans 92 bytes. The private registration crosswalk has 1 exact association records; no additional effect behavior is inferred.

Boundary observables include all integer registers at each call and return, HI/LO, guest frame contents, source/context mutation and native call order. The short-circuit branches above preserve those observables.

## Original evidence identity

Baseline master is 69e8f8238a18ddbef639320647192ebee91c2bbc.
PRX SHA-256 is 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Raw instruction file offset is 96 plus module offset. Local generated oracle
body identities follow. Original bodies, tables and game bytes stay private.

| EU function | Size | Original generated line | Body SHA-256 |
|---|---|---|---|
| 09E826D8 | 144 | 33524 | 5689596fc05415cec44bccdada6badc9109c5b44da27a8c5e7d64bbc669cf272 |
| 09E82840 | 128 | 33638 | 1f86d9f494ef974284b6693ae7f97109f3e81bb6658931f97a2f3e77666cfe8c |
| 09E835AC | 140 | 34685 | df8cb06c65c52d8f4a4389d5a416c344fb1687ce8f5c1276a042f16d47671ae6 |
| 09E83EAC | 124 | 35384 | 53eba48abc9c04c9d13315fcd7a940510ff5cbef21348fc18c59064fd6471d68 |
| 09E84A60 | 140 | 36289 | 34e1c3d03cf0b5eb19c003c7f8a672ded06420d421356ae040b26b755d4a42a1 |
| 09E85338 | 144 | 36974 | 818eb8cf83169fe01b4733413ce8229876719e99b93c029abd85b166654f36ae |
| 09E86334 | 136 | 38255 | 6aa51a04e1f9220dd4549b145a8ebf372f35ace8964540b280f44abb09181dab |
| 09E86C9C | 128 | 39004 | b9f59d79a457f2a3dcfb77913fd8404f52fa2e46b8b7de960050ca42a6d21181 |
| 09E86D1C | 96 | 39044 | 5721696e67a0ee5e0901b1e316600231fffaad5f29eea23de4170efc56ab2dbd |
| 09E86EB4 | 92 | 39169 | b9363e0ad9aa39203ae3e6838e01066f886483017b472cf3e0b6e137731f0ce2 |
| 09E87194 | 92 | 39390 | 1082c83613d21b8c76256b6bd6f0f81eacd3af0ce95931dbe6b46d48b5a46884 |

## Reproducible differential verification

Each host mode compares 45,056 complete-oracle cases with strict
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
sed -n '/^void libduel_eng_f_09e81394(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/^void libduel_eng_f_09e81394/void originalZoneGate/' >"$tmp/scan_originals.inc"
sed -n '/^void libduel_eng_f_09f4db54(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/^void libduel_eng_f_09f4db54/void originalOccupiedCount/' >>"$tmp/scan_originals.inc"
for addr in 09e826d8 09e82840 09e835ac 09e83eac 09e84a60 09e85338 09e86334 09e86c9c 09e86d1c 09e86eb4 09e87194; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >>"$tmp/scan_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/zone_scan_gates/driver.cpp decomp/libduel_eng/zone_scan_query_gates.cpp -o "$tmp/test"
"$tmp/test"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -DTF_REAL_DEPENDENCIES -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/zone_scan_gates/driver.cpp decomp/libduel_eng/zone_scan_query_gates.cpp -o "$tmp/real-test"
"$tmp/real-test"
~~~

Independent original-instruction comparison executes 45,056 vectors
at bases 09E6B800 and 09000000, with complete instruction-offset coverage
required by assertion. It compares call-time memory, register/HI/LO and call
traces, plus final context, frame and surrounding module data. It validates
the locally supplied original PRX hash and each observed relocated address.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/zone_scan_gates/native_driver.cpp \
    decomp/libduel_eng/zone_scan_query_gates.cpp -o /tmp/zone_scan_query_gates.so
python3 tools/test/tf1effects/zone_scan_gates/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/zone_scan_query_gates.so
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

Both host modes and their undefined-behavior trap builds passed after the mutable-data extension. Independent MIPS comparison passed 45,056 executions at both bases with all 341 instruction offsets visited. Strict MinGW compilation and the official static scanner passed. The combined 100-swap private-mirror executable built successfully; actual runtime coverage is reported in the batch validation summary.

# EU enumeration of field requests for ID 4172

The complete function at libduel_eng+B97F4 (EU 09F24FF4) takes an excluded
player in r4 and excluded zone in r5. It visits two sides, each with zones
0–4 in ascending order, and submits eligible ID-4172 requests. Its name
describes the observed contract without assigning card-effect semantics.

## Selection and call order

At each outer iteration read the full turn-player word at module+111C60,
then XOR with outer index 0 or 1. Addressing uses only the resulting low
bit, multiplied by 4012. Equality with excluded player uses the full word.
Only the exact player/zone pair is skipped. Excluded zone has no bound
check and contributes no address calculation. Values outside 0–4 simply
exclude no zone. The second side can revisit the first physical player if
an earlier callee changes the turn word.

For every unexcluded coordinate call IsActiveFieldCardWithId (+E0A38) with
player, zone and expected ID 4172. A zero result skips admission. The
eligibility call may change guest memory. Read the slot physical key after
that call, using its current bytes. The field table is module+10E4EC,
slot offset 48, stride 20. Decode parity from descriptor byte 1 bit 5,
and the upper eight key bits from halfword 2 bits 6–13. No independent
occupancy or ID recheck is performed here.

Build a request with owner in bit 31, group 1 in bits 21–22, zone in
bits 16–20 and card ID 4172 in bits 0–15. Call AdmitAndQueueEffectRequest
(+49E40) with that request, the nine-bit physical key and zero payload.
The admission result does not stop enumeration. No rollback occurs if a
later admission fails. Both calls retain live r7–r11 values, including
changes from preceding calls. The original does not have a meaningful
aggregate return value. Preserve the final r2 supplied by the last callee.
If no calls occur, retain entry r2.

## Guest stack and registers

Allocate exactly 32 guest bytes. Store s0–s6 followed by ra as eight words,
then restore those words on exit. The saved area remains in guest memory.
Callees observe the lowered stack pointer and saved values. r3 is zero at
return. The last multiply leaves HI/LO unless a callee changes them. All
other volatile registers retain native residual values.

The original uses s0 as player-record address, s1 as outer index, s2 as
zone, s3 as full player, s4/s5 as excluded zone/player, s6 as request header.
These are exposed to callees before each call. Call-site ra is respectively
module+B9884 and module+B98DC. The implementation uses named module offsets
and a typed save area with size and return-address offset assertions.

## Reproduction and bounded evidence

The host oracle extracts the complete generated EU function locally.
Controlled callees record every integer register plus HI/LO, stack pointer
and turn word at each call, then vary all volatile registers, returned
eligibility, turn word and field descriptors. They preserve ABI-saved
registers. The matrix covers all 1024 eligibility masks, excluded player
and zone values 0–7, initial turn words 0–3 and fixed seeds. Compare final
GPRs, HI/LO, the saved frame, all recorded calls and the affected guest
memory. These doubles establish the caller contract under the modeled
callee behavior. They do not prove the actual eligibility/admission callees.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f24ff4(CPU .c) {/,/^}/p' gen/libduel_eng.c >"$tmp/enumeration.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/field_4172/driver.cpp decomp/libduel_eng/field_4172_requests.cpp -o "$tmp/test"
"$tmp/test"
~~~


## Independent native execution

A separate test executes the supplied EU PRX instructions with Unicorn.
It relocates the two verified absolute data references and the two direct
JAL targets for each load base. The C++ wrapper invokes the same controlled
callee behavior. Compare full call traces, final registers, HI/LO, player
memory and the guest frame. The fixed matrix covers 4096 vectors at each
of 09E6B800 and 09000000, with all 76 instruction offsets visited. Instruction
coverage is evidence of exercised paths and does not prove arbitrary callees.

Run from the repository root with Python Unicorn installed and the extracted
EU PRX available locally. The script checks the exact original file hash.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/field_4172/native_driver.cpp \
    decomp/libduel_eng/field_4172_requests.cpp -o /tmp/field4172.so
python3 tools/test/tf1effects/field_4172/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/field4172.so
~~~


The local Wine replay sessao_20261214_232837 reached this swap and completed
with reference-identical final frame 11257 and unchanged original save hashes.
The runtime's verifier skips swaps without pure or declared regions. This
side-effecting callback has neither, so the replay establishes compatibility
for that recording and does not provide in-game differential verification.
The official Windows MSYS2 recorded-session build was unavailable locally.

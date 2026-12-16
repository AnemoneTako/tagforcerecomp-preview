# EU early context descriptor-query contracts

These ten complete callbacks cover event predicates, indexed descriptor
queries, two-context delegation and a hand scan. They follow independently
reviewed EU instructions and complete locally generated bodies. No US source
implementation was used. Names express measured caller behavior; unresolved
helper roles retain address-derived names. Native table registration is a
candidate association, not proof of a card's effect semantics.

## Shared data and ABI

Module base is 09E6B800. All module data, return sites and callee offsets are
relative to the executing copy. Source ownership is bit zero of byte +2.
The event is bits 6 through 11 of the unsigned halfword at context+2.
Payload index is the low nine bits of the unsigned halfword at context+20.
Indexed entries are four bytes at module+110458, with low 13 bits of the
first halfword supplying card id. Index, card id and physical serial are
distinct concepts. No registration association changes those access widths.

The `PayloadIndex`, `CardListHalfwords` and `PendingCodeView` typed guest views
assert their relevant offsets and widths. The hand scan reuses existing
player-record, hand-storage and descriptor helpers. Only legitimate function
starts are registered. None of the reviewed complete bodies has a secondary
entrypoint. Every native frame is sixteen guest bytes with saved ra at +12;
callbacks saving s0 put it at +8, and those saving s0/s1 put them at +4/+8.
Unused stack bytes persist. Saved guest registers are restored by RAII.

Unspecified arguments retain live r4-r11 values at native call boundaries.
Results mentioned as raw preserve their full 32-bit value. Boolean wrappers
canonicalize r2 only, retaining the final callee's other volatile integer
registers and HI/LO. There is no assumption that callees preserve scratch
registers or context ownership between calls.

## +D750, event-three opposite query

Save ra only. Decode event into r3; any value except three returns zero and
makes no call. Otherwise mask source owner into r2 and call +E2628 with
(oppositeOwner,1,0,live r7), return +D78C. r3 still contains event three.
Accept a strictly positive signed result. Zero and signed negatives reject.
Other incoming argument registers retain their original values.

## +D8C4, event-22 indexed threshold

Save ra only. Decode event into r3; any value except 22 returns zero.
Resolve payload index in the shared four-byte card-id list. r3 becomes
index*4; r2 becomes the raw unsigned list halfword. Call imported query
+FC120 with the masked card id, return +D908, and accept a signed result
at least 1500. Exactly 1499 rejects and 1500 accepts. High flag bits in
the entry do not become card-id bits. The event-mismatch path performs
neither a payload-table lookup nor a query.

## +D91C, indexed gate or card 6588

Save ra and s0. Resolve the same payload-indexed raw halfword and leave
index*4 in r3 and the raw halfword in r2. Save its low 13-bit card id in s0.
Call imported +FC2C0(cardId), return +D950. A nonzero result accepts. A zero
result still accepts card id 6588 and rejects every other id. No event gate
applies here. The explicit card-id equality remains a numeric contract;
no card-effect name is inferred from that constant.

## +F9C0 and +FA1C, classified second-context delegates

Save ra/s1/s0, retain first context in s1 and second in s0. A null second
pointer returns zero without loading it. For nonnull second context, pass
its complete unsigned card halfword to imported classifier +FC0F0, return
+F9EC or +FA48 respectively. The input is not additionally masked.

For +F9C0 require returned classification exactly 22 and leave 22 in r3.
For +FA1C require exactly 23 and leave 23 in r3. Mismatches return zero.
Matches call +F804(firstContext,secondContext), native return +FA08 or
+FA64. Return the complete delegate result unchanged. A narrow template
shares only this verified contract and the differing classification/return
constants. It does not dispatch unrelated callbacks or emulate instructions.

## +FA78, low-life routing

Save ra only. Load masked owner into r6. Preserve owner*4012 in HI/LO and
r3, own LP in r2 and r1=(signed LP<2501). If false, return zero without
calling either helper. Otherwise nonzero argument one routes to +F830,
return +FACC; zero routes to +C8D0, return +FADC. Both receive the original
context and remaining live arguments, plus the stated residuals. Return
raw helper r2 unchanged. LP 2500 accepts routing, 2501 rejects routing;
high-bit LP words use the original signed comparison.

## +FB10, pending-code routing

Save ra only. Read pending count at +10CFB0. Zero returns zero without
altering caller r1/r3. Nonzero count reads the first unsigned code byte
at +10CFB8 into r3 and leaves r1=(code<6). Reject codes below six, 18 and
19. Every other code, including 255, calls +F830 with original arguments,
r2=18, r3=code and r1=0, return +FB78. Return raw r2 unchanged. The callback
does not consume or rewrite the notification queue.

## +FB84, opposite-owner pair delegation

Save ra/s0 and retain first context in s0. Null second context rejects.
Load second owner into r3 and first owner into r2; same-owner rejects.
Otherwise call +A30AC(secondContext,0), return +FBC8. Retain its low byte
in r5 and low halfword in r2. Call +48F1C(firstContext,lowByte,highByte),
return +FBDC. High byte is bits 8 through 15; higher result bits do not
become arguments. Return the raw final result. The EXT in the final JAL
delay slot is included in complete instruction coverage despite the basic
Capstone decoder stopping at this Allegrex opcode.

## +FBEC, opposite-owner descriptor query

Save ra only. Null second context returns zero. Otherwise load first
owner into r2 and second owner into r3; equal owners return zero. For
different owners, put second context in r4 and call +DBB5C, return +FC28.
Retain the original other arguments including the second context in r5.
Return unsigned nonzero, accepting negative signed results as nonzero.

## +FC38, hand-descriptor scan

Save ra/s1/s0, retain context in s1 and start s0/index at zero. At each
iteration reload owner into r4, calculate its 4012-byte record offset in
HI/LO, leave the guest record address in r3 and read its hand count at +12.
Compare the unsigned index against that count. At exhaustion return zero.
Otherwise load the unsigned first halfword of four-byte hand entry at
record+120h+index*4 into r2. Query +39E0(maskedCardId,0,1), return +FC6C.
The first nonzero result returns one. A zero result increments s0/index,
then reloads context owner and the new side's current count for the next
iteration. A helper can therefore change which side is scanned next.
Do not cache owner or count across calls. No fixed arbitrary iteration cap
changes the original behavior; tests supply valid bounded hand allocations.

## Bounds and original evidence

All nonnull contexts must be readable at accessed fields. Payload indices
are masked to 512 entries. Hand counts must describe real allocated hand
entries, as in the original; test cases use counts zero through five.
Only callbacks whose original explicitly checks a null second context add
that branch. No speculative first-context null behavior is introduced.

Baseline master is 69e8f8238a18ddbef639320647192ebee91c2bbc.
PRX SHA-256 is 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.
Raw instruction file offset is 96 plus module offset. Local generated oracle
identities follow. Original bodies, tables and game bytes stay private.

| EU function | Size | Original generated line | Body SHA-256 |
|---|---|---|---|
| 09E78F50 | 76 | 21439 | 8e491c81b30734c3fdce6a587a32e9c3732cbcbbaa28bd76f2bdf078c60c769e |
| 09E790C4 | 88 | 21561 | 8576e351a777c061d5078f0fc7644bf3803f11f0ba9ca87a425fc1afb198ac03 |
| 09E7911C | 96 | 21588 | ee7fe1ac68dd266776bcdfc76ce562bbca96f458b0741c8042c8a5dda6f6e209 |
| 09E7B1C0 | 92 | 24271 | 04783f5dfe4391371cfb0d2b72f58018758a921c9a7587d89017e9d26e1930a2 |
| 09E7B21C | 92 | 24303 | 87e360083d767d094f04682353468f7623f5e6624a27b92e844d4a6ef8e78d43 |
| 09E7B278 | 112 | 24335 | 300607c363f7ac466a60c2ed0ae1839433140f068d273b416e7bafebe04db836 |
| 09E7B310 | 116 | 24385 | 76b4f530edadde5d533ee3689a8b87f31892fc7d13345369b923ad8165f45768 |
| 09E7B384 | 104 | 24430 | ec04c8dd8c712e80d6ef59f5780d8e610fc9350505148161e4d1192208305edd |
| 09E7B3EC | 76 | 24465 | 1dd4422c52b31d31ea9b030522e6d5031b625986172a883146ce543bcda7d2dc |
| 09E7B438 | 144 | 24494 | 390deaa52d42fa50c37288800b07d0e17f55776e79ab8c48dfe133879551dde8 |

## Reproducible tests and remaining limits

The host differential harness passed 40,960 cases with strict warnings.
Controlled callees return zero, positive values, signed extrema, UINT_MAX,
classification 22/23 and query boundary 1499/1500. They clobber volatile
integer registers and HI/LO and mutate first-context card/source fields.
The harness compares all GPRs, HI/LO, full call argument/order traces,
context and sixteen guest frame bytes against the complete original bodies.
Events 0–63, all 512 payload indices, card flag bits, id 6588, both owners,
null/same/opposite target pointers, LP 2500/2501, all pending code values
and bounded hand exhaustion/early acceptance paths are deterministic.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
: >"$tmp/descriptor_queries_originals.inc"
for addr in 09e78f50 09e790c4 09e7911c 09e7b1c0 09e7b21c 09e7b278 09e7b310 09e7b384 09e7b3ec 09e7b438; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >>"$tmp/descriptor_queries_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/early_descriptor_queries/driver.cpp decomp/libduel_eng/early_context_descriptor_queries.cpp -o "$tmp/test"
"$tmp/test"
~~~

Independent original-instruction comparison runs 2048 vectors per callback
at bases 09E6B800 and 09000000, with complete instruction-offset coverage
required by assertion. It compares all GPRs, HI/LO, full call traces and
call-time first/second-context and saved-stack bytes, plus final context,
stack and surrounding module data. Controlled callees bound the established
caller contracts; no full native implementation is claimed for these helpers.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/early_descriptor_queries/native_driver.cpp \
    decomp/libduel_eng/early_context_descriptor_queries.cpp -o /tmp/descriptor_queries.so
python3 tools/test/tf1effects/early_descriptor_queries/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/descriptor_queries.so
~~~

The independent script validates the locally supplied original PRX hash.
No original bytes or generated implementation are distributed. These ten
registrations assert neither purity nor writable regions because unresolved
callees may have further effects. The engine verifier skips their in-game
differential comparison. Runtime execution coverage remains unverified.
Strict compilation, static validation and compatibility replay outcomes
are reported separately; they do not prove these callbacks were reached.

Validation completed for this version with strict host and MinGW compilation,
40,960 host cases, the same count under undefined-behavior trap instrumentation,
and 40,960 independent original-MIPS executions. All 249 instruction offsets
were visited. The official scanner recognized all ten real function starts.
A full MinGW game build succeeded in the private Linux mirror with the existing
baseline compatibility overlays. Actual runtime coverage remains unverified.

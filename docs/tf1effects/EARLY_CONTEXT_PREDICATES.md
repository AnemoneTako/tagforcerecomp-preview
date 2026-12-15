# EU early context predicates

Nine complete leaf functions are independently registered at their real starts.
The native registration inventory associates them with secondary handlers,
which is a registry role and does not imply an interior entrypoint. None has
an additional entrypoint, native call, stack frame or store. The plain module
name applies to all copies. Offsets below are relative to libduel_eng, with
original EU base 09E6B800. All guest addressing arithmetic wraps at 32 bits.

The shared source layout reads owner from context byte 2 bit 0 and event from
halfword 2 bits 6–11. Player records begin at module+10E4EC, stride 4012 bytes.
Slot zero starts at record+48 and slot stride is 20 bytes. Record+248 is the
ID halfword for slot ten. Card IDs mask to 13 bits except explicit operand
ID comparisons, which use the whole unsigned halfword. No field or pointer
bounds are added. Mapped memory for each reached native load is required.

## Individual contracts

### +B78C, selected defense halfwords

Registry card 5031. Load selected player B from +10C5A4 into r7, then player
A from +10C5A0. Full-word equality rejects before any table loads. Otherwise
r6=4012, r5=base+10E522, and r4=r5+(A&1)×4012. Set HI=0 and LO to that
stride. Load zone A from +10C5BC into r3 and reject if the unsigned halfword
at r4+zoneA×20 is nonzero. There is no occupancy or face-up check. Only a
zero first halfword reaches player B. Repeat the multiplication for B, load
zone B from +10C5C0 into r3, replace r4 with B's halfword base and return
whether its halfword is zero. Final HI/LO come from the last multiplication.
Both zones use full words without masking, including negative/wrapped values.

### +C0C0, end-phase opposing field scan

Registry cards 4988 and 6221. Always set r8=5. Reject unless phase word
+111C6C is exactly 5. On that path preserve all other scratch registers
except returned r2. Otherwise r6=player-zero record address and r7=4012.
For zones 5–10, reload the source-owner byte, select its opposite player,
set HI=0/LO=player stride, r5=record+zone×20, r8=zone and r1=1. Read the
ID at r5+48 and mask it to 13 bits into r3. If occupied, replace r3 with
bit 20 of the word at r5+64. Accept on the first set bit. Exhaustion leaves
r8=11 and r1=0, with r3/r5 and HI/LO from the last tested slot. This does
not scan monster slots 0–4.

### +CF90, asymmetric count comparison

Registry card 5405. Read source owner, multiply the opposite owner by 4012,
then load that player's word at +10E500 into r4. Set r5=4012. Multiply
source owner, leaving r3=source stride and HI=0/LO=stride. Read its word
at +10E4FC. Accept only if the other count is strictly smaller in unsigned
comparison and is at least three in signed comparison. Thus a negative
signed other count never accepts, including when its unsigned value is
below the source word. No caller-supplied count is assumed.

### +D6F8, other-turn event state

Registry cards 6515 and 5935. Read full turn-player word +111C60 into r3.
Reject if it equals source owner. Otherwise extract event, compute unsigned
event−18, and leave r1=(event−18 < 2). Events 18 and 19 return the complete
word at +10C5A8, including nonboolean values. Other events return phase==5.
HI/LO are unchanged. r3 remains the full turn word on every path. Equality
rejection preserves entry r1.

### +F780, operand card whitelist

Registry card 6522. Read the complete unsigned operand ID at r5 into r3.
The operand must be mapped. There is no NULL guard. Accept exactly IDs
6782, 6783, 6433, 6432, 6748, 5276, 6398, 4867 and 4837. All remaining
registers including HI/LO retain entry values, except returned boolean r2.
The source context is unused.

### +10388, operand ID or opposite-player count

Registry card 6206. NULL operand rejects without dereferencing context or
changing r3. Otherwise read its complete ID into r3. ID 4821 accepts,
ID 4901 reaches the count test, all others reject. Only for 4901 read source
owner into r4, multiply the opposite owner and leave r3=opposite stride,
HI=0/LO=stride. Return whether the opposite player's word at +10E4F8 is
at least four unsigned. There is no requirement on the operand's owner.

### +10A88, opposite monster operand and flag

Registry card 6217. NULL operand rejects. Otherwise replace r5 with operand
byte 2 and r3 with its owner bit. Reject if source owner matches. If different,
set r1=(operand zone < 5), where zone is byte 2 bits 1–5. Reject high zones,
otherwise return bit 0 of word +110444. Source-owner equality preserves r1.
HI/LO are unchanged. The source and operand IDs are never inspected.

### +17298, source record empty or ID 4340

Registry card 5387. Compute source-owner stride in r4 and HI=0/LO=stride.
Read the halfword at source record+248 and mask it to 13 bits into r3.
Accept for zero or 4340, irrespective of all other slot fields. Other
registers remain unchanged except r2. Full nonzero descriptors with a
zero low-13-bit ID count as empty for this contract.

### +1AFFC, ID 5982 and signed doubled-life comparison

Registry card 5951. Set r7=source owner, r6=4012, r5=player-zero record
address, r4=source record and HI=0/LO=source stride. Mask record+248 ID
into r3 and reject unless it is 5982. On a match multiply the opposite
owner, then read source life word at r4 and other life word at the other
record. Double the other word with 32-bit wrapping into r3. Accept when
source life is greater than or equal to that doubled value using signed
comparison. This is not an unbounded arithmetic doubling. HI/LO retain
the opposite-owner multiplication. r4/r5/r6/r7 retain the values above.

## Reproduction and limits

The host oracle compares full GPRs, HI/LO, context and operand bytes and
the 8400-byte player-table region. The fixed matrix includes all 16-bit
operand IDs, both source owners, events 0–63, phases 0–7, turn words 0–3,
selected players 0–3, zero/noncanonical flags, count boundaries 0–4,
INT_MAX, INT_MIN and UINT_MAX, and source field IDs 0/4340/5982/8191.
Selected zones include UINT_MAX and 40000000 hex to exercise wrapping.
Both the original and 09000000 load bases are checked. Expected residual
addresses are adjusted only for the specific documented pointer registers.

Run from the repository root with locally generated original EU source.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for addr in 09e76f8c 09e778c0 09e78790 09e78ef8 09e7af80 09e7bb88 09e7c288 09e82a98 09e867fc; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >"$tmp/early_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/early_context/driver.cpp decomp/libduel_eng/early_context_predicates.cpp -o "$tmp/test"
"$tmp/test"
~~~

Host and UBSan each passed 1,179,648 comparisons. These finite input matrices
are not a proof over all mapped memory. Runtime checking compares returned
r2 for reached pure swaps. Full residual registers are covered separately
by the host and original-instruction tests. No game bytes or generated
implementation are distributed with these test sources.

The independent Unicorn oracle passed 73,728 executions over both bases,
visiting all 253 native instruction offsets and rejecting any native store.
Relocation pairs follow the native control flow. In particular, the LUI at
+D72C in a branch-likely delay slot feeds the phase load at +D73C, while
the next LUI feeds the event-state load at +D738. Pairing solely by the
next textual load would relocate the first path incorrectly.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/early_context/native_driver.cpp \
    decomp/libduel_eng/early_context_predicates.cpp -o /tmp/early_context.so
python3 tools/test/tf1effects/early_context/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/early_context.so
~~~

The local Wine replay sessao_20261214_232837 completed with all nine swaps
active and verification enabled, but reached none of them. Runtime equivalence
is therefore unverified. The official recorded-session command requires
Windows MSYS2, unavailable locally. A Fedora MinGW build with unrelated
private baseline fixes is used for local compatibility checks.

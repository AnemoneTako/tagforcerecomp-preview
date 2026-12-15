# EU effect entry removal and link redirection

The complete function at libduel_eng+D8AE0 (EU 09F442E0) takes a full
32-bit effect-entry index in r4. It has no secondary entrypoint. It captures
the entry's next halfword before clearing the eight-byte node, then replaces
references to that index throughout the native tables. The return is the
clear helper's residual r2. No boolean success is manufactured.

## Ordered effects

Allocate 16 guest stack bytes, preserving s0 at +4, s1 at +8 and ra at +12.
The lower word remains untouched. s1 holds the complete requested index,
s0 the next halfword. The entry address is the module-relative effect pool
at +110C58 plus index times eight, with 32-bit wrapping. Call ClearBytes
(+F7644) with entry address and eight-byte size. Keep live arguments r6–r11.
The caller leaves r2=player-table base+index×8, r3=index×8 and ra=module+D8B20
at this boundary. The original clear wrapper supplies zero and size to the
module's memset import.

After clearing, perform the following scans in order, comparing each unsigned
16-bit reference against the complete index and replacing equal references
with the captured next halfword.

1. Players 0 and 1, each with twelve head locations at player record+58+20×zone,
   including the location after the ordinary eleven-slot view.
2. For each player immediately after its twelve heads, the secondary head at
   module+10C5A0+206+20×player.
3. Card-ID table indices 1–511, updating halfword +2 of each four-byte entry.
4. Effect pool indices 1–511, updating each entry's next halfword at +6.

The first two scans are interleaved by player. The cleared node participates
in the last scan when its index is 1–511, using its current cleared bytes.
Index zero is not skipped for the initial clear. Clearing index zero with
a nonzero next can redirect zero references to that next. No index clamp,
cycle traversal or occupancy check is added. Replacing links uses the next
value captured before the clear, even if a callee changes memory.

## ABI and final state

Restore the saved registers from the guest frame and release its 16 bytes.
Preserve all untouched volatile registers from the clear. Final r1=0, r3=0,
r4=last effect entry's next-field address, r5=player-zero record address,
r6=512, r7=player-one record address, r8=player-zero record address, r9=4012
and r10=12. HI=0 and LO=4012 come from the second player multiplication.
r2 retains the clear result. The save area remains in guest memory.

The verification regions cover the contiguous player/card-ID/effect tables,
the two secondary heads and intervening bytes, the actual cleared node
independently of its index, and the complete guest frame. The explicit node
region also covers a mapped node outside indices 0–511. Finite tests check
that every changed byte in the observed memory domains belongs to a declared
region. This is separate from checking the resulting bytes against the original.

## Reproduction and bounded evidence

The host oracle uses the full locally generated original removal function
and the original clear wrapper, with a modeled memset import that clears
the requested bytes and varies volatile clobbers. It compares all GPRs,
HI/LO, call-boundary registers, the guest frame, both secondary heads, the
cleared node and the surrounding 16 KiB table region. The fixed matrix
includes all indices 0–511, index 65535, UINT_MAX and 40000000 hex, randomized
next values and deliberate matching/nonmatching links. All 8192 cases passed,
repeated under UBSan. Mapped reached memory is a test precondition. These
cases do not prove behavior for invalid unmapped addresses.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f62e44(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f62e44/originalClear/' >"$tmp/removal_originals.inc"
sed -n '/^void libduel_eng_f_09f442e0(CPU .c) {/,/^}/p' gen/libduel_eng.c >>"$tmp/removal_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/effect_entry_removal/driver.cpp decomp/libduel_eng/effect_entry_removal.cpp -o "$tmp/test"
"$tmp/test"
~~~

The independent Unicorn caller oracle passed 128 cases at each of EU and
09000000 bases. Every one of the 86 original instruction offsets was visited.
It compares full register/call traces, the frame and the large observed data
region, with a controlled eight-byte clear. The host test separately exercises
outlying cleared-node memory. The native oracle proves a bounded caller
contract and does not execute the real imported memset implementation.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/effect_entry_removal/native_driver.cpp \
    decomp/libduel_eng/effect_entry_removal.cpp -o /tmp/effect_entry_removal.so
python3 tools/test/tf1effects/effect_entry_removal/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/effect_entry_removal.so
~~~

Tests require private local original EU inputs. No original bytes or generated
implementation are distributed. Runtime coverage is reported separately.

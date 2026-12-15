# EU field effect-reference cleanup

The complete function at libduel_eng+D9730 (EU 09F44F30) takes a player and
zone in r4/r5. The player address uses bit zero and the zone multiplication
wraps at 32 bits. No bound check is introduced. Allocate a 32-byte guest
frame preserving s0–s6 and ra, with ra at +28. A zero low-13-bit ID in the
origin slot returns immediately, retaining entry r2. That path leaves
HI=0, LO=player stride, r3=0 and r4=player bit. It performs no cleanup calls.

## Ordered cleanup

For an occupied origin, read its effect-list head and traverse native order.
Save each next halfword before a call. Remove kinds 2, 3, 9 and 7 using
RemoveEffectEntryAndRedirectLinks (+D8AE0). Other kinds remain. The r2 compare
constant is respectively 2, 3, 9 or 7 at a deletion call. r3 holds the kind,
r4 the current index and other arguments retain their live values. Set
ra=module+D980C. Continue with the captured next even after deletion clears
the node or redirects links.

Pack the original player low byte and zone low byte into a 16-bit source
code. Visit players 0–1 and all twelve native head locations per player in
ascending order. Reload each head at the point of its call. Call
RemoveMatchingEffectSources (+D8ED4) with head, packed source and remove-all
value one, preserving r7–r11. Set ra=module+D986C. All 24 calls occur even
for empty heads. Existing callee mutations remain visible to later loads.
The origin may therefore refer to a head beyond the ordinary eleven-slot
field view without adding an artificial validation rule.

Finally set the origin's word at slot+12 to zero. Reload its current state
word at slot+16 and clear bit four, preserving every other bit. The reload
uses the current value after all callbacks. The original does not restore
the initial state word. No rollback occurs for a callee's incidental result.

## Registers and memory

During the first traversal s0=next, s1=origin slot, s2=origin player stride,
s3=origin zone stride, s4=original zone and s5=original player. s6 retains
its entry value. During the 24-call scan s0=packed source, s4=scan player,
s5=scan zone and s6=scan player record, with s1–s3 unchanged.

On an occupied-path return r2 retains the last selective-removal result,
r1=0, r3=state with bit four cleared, r4=state before clearing and
r5=origin state-word address. Preserve all remaining volatile registers
and HI/LO from the last callee. Restore saved s0–s6 and ra from the guest
frame, then release its 32 bytes. There is no aggregate boolean return.

List traversal has no cycle or index limit. Mapped reached guest storage
and terminating traversals define the finite test cases. The swap has no
pure or regions declaration, so the engine's verifier skips its comparison.
Runtime coverage is separate from the caller tests.

## Reproduction

The generated-EU oracle executes the complete original unlinker, selective
removal and clear wrapper, with a modeled memset import that clears the
requested bytes and varies volatile clobbers. Its 2048 cases compare full
GPRs, HI/LO, import traces, table memory, secondary heads, affected nodes
and the 64-byte nested save area. Cases cover empty/occupied origins, kinds
0–15, finite lists and all twelve scan positions. Host and UBSan passed,
along with strict MinGW compilation. These bounded cases do not prove
behavior for invalid pointers or termination for cycles.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f62e44(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f62e44/originalClear/' >"$tmp/cleanup_originals.inc"
sed -n '/^void libduel_eng_f_09f442e0(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f442e0/originalRemoval/' >>"$tmp/cleanup_originals.inc"
sed -n '/^void libduel_eng_f_09f446d4(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f446d4/originalSelective/' >>"$tmp/cleanup_originals.inc"
sed -n '/^void libduel_eng_f_09f44f30(CPU .c) {/,/^}/p' gen/libduel_eng.c >>"$tmp/cleanup_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/field_effect_cleanup/driver.cpp decomp/libduel_eng/field_effect_cleanup.cpp -o "$tmp/test"
"$tmp/test"
~~~

A separate Unicorn caller oracle passed 256 cases at each of EU and
09000000 bases, visiting all 106 original instruction offsets. Controlled
callees vary volatile clobbers, clear current nodes and change the origin
state/link words before the final reload. Inputs also include wrapped zones
and full players above one. The loop-backedge LUI at instruction 57 pairs
with the earlier ADDIU at instruction 34. This is explicit in the relocation
oracle. Tests establish bounded caller equivalence with modeled callees.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/field_effect_cleanup/native_driver.cpp \
    decomp/libduel_eng/field_effect_cleanup.cpp -o /tmp/field_effect_cleanup.so
python3 tools/test/tf1effects/field_effect_cleanup/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/field_effect_cleanup.so
~~~

Tests require private local original EU inputs. No original bytes or generated
implementation are distributed. Recorded runtime coverage remains outstanding.

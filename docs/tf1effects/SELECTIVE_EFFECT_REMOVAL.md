# EU source-filtered effect removal

The complete function at libduel_eng+D8ED4 (EU 09F446D4) takes an initial
entry index, packed source code and remove-all flag in r4–r6. The requested
source is truncated to 16 bits. Follow the effect list in native order,
considering entries whose low kind nibble is at least six. For a matching
complete code halfword, call RemoveEffectEntryAndRedirectLinks (+D8AE0).
A zero remove-all flag returns after the first deletion. Any nonzero value
continues. Save each next halfword before calling the unlinker, which can
clear the current node and redirect other links. Traversal uses the saved
next rather than a reloaded link. No cycle or index limit is introduced.

The 16-byte guest frame preserves s0/source, s1/next, s2/remove-all and ra.
The three input values are copied before calls. Empty head preserves
entry r2, HI/LO and volatile registers. On each node r5=entry address,
r17=next and r3=(kind<6). For qualifying kinds replace r3 with the complete
code halfword. At a deletion r4 still holds the current index, r5 the entry
address and other argument registers retain their live values. Set ra to
module+D8F30. Continue by assigning saved next to r4. A first-match return
preserves the unlinker's residual r4. r2 remains incidental, retaining the
entry or last callee value. Restore all saved words and the stack pointer.

The host oracle executes the complete original removal and clear-wrapper
callees, with a modeled memset import that clears the requested bytes and
varies volatile clobbers. Its 8192 cases compare all integer registers,
HI/LO, import-call traces, the complete 32-byte nested save area, table
memory, secondary heads and affected nodes. Inputs cover empty and six-node
terminating lists, kinds 0–15, source-code truncation, matching/mismatching
codes and flags 0–3. The test passed with strict host warnings and under
UBSan. Strict MinGW compilation also passed. Finite mapped lists are the
bounded test domain. Invalid pointers and cyclic-list termination are not
proved by these cases. No original implementation bytes are distributed.

Run from the repository root with locally generated original EU source.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09f62e44(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f62e44/originalClear/' >"$tmp/selective_originals.inc"
sed -n '/^void libduel_eng_f_09f442e0(CPU .c) {/,/^}/p' gen/libduel_eng.c | sed 's/libduel_eng_f_09f442e0/originalRemoval/' >>"$tmp/selective_originals.inc"
sed -n '/^void libduel_eng_f_09f446d4(CPU .c) {/,/^}/p' gen/libduel_eng.c >>"$tmp/selective_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/selective_effect_removal/driver.cpp decomp/libduel_eng/selective_effect_removal.cpp -o "$tmp/test"
"$tmp/test"
~~~

Independent Unicorn tests passed 1024 caller cases at the original and
09000000 bases. Every one of the 34 instruction offsets was visited. The
controlled deletion clears the current node and varies volatile clobbers,
proving that traversal follows the next value captured before deletion.
The LUI in the loop backedge delay slot feeds the earlier ADDIU at +D8EF8,
so its relocation pair is explicitly checked. Recorded runtime coverage
remains outstanding for this function. The swap has neither
pure nor regions and is skipped by the engine's differential verifier.
It must remain draft with those limits until broader validation is completed.


~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/selective_effect_removal/native_driver.cpp \
    decomp/libduel_eng/selective_effect_removal.cpp -o /tmp/selective_removal.so
python3 tools/test/tf1effects/selective_effect_removal/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/selective_removal.so
~~~

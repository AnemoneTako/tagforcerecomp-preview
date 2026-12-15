# EU context policy and selected candidate

Both functions use module-relative registrations, with original EU base
09E6B800. They have complete native boundaries, no secondary entrypoints,
16-byte guest frames and boolean r2 results. The source layout is defined
in next_callbacks.h. Names describe tested contracts, without assigning
card-effect semantics to registry associations.

## Context group and subtype policy, +4A6AC

The context is r4. Save entry s0 and ra at guest sp−8 and sp−4, allocating
16 bytes and leaving the lower eight bytes untouched. Set s0=context.
Extract group from context byte 3 bits 4–5 into r3. Group 2 rejects before
any further reads. Otherwise byte 4 bit 3 accepts immediately if set.

Without that override, r2=0 before the category call at +FC150, with the
complete unsigned card ID in r4 and remaining arguments retained. A nonzero
category result rejects. A zero result reloads the card ID and calls subtype
query +FC108. Subtypes 4, 3 and 2 reject, leaving the matching constant in r3.
For other subtypes reload card ID into r3 and apply the following policy.

| Current card ID | Result |
|---|---|
| 6761, 6680, 6528, 5532, 5396, 4664, 4657 | Byte 4 bit 2 |
| 6819, 5120, 4354, 4078 | Zero |
| All other IDs | One |

Reloaded IDs and flags can differ after callbacks. Taking the initial ID
for all later decisions would change the contract. Preserve all residual
volatile registers from the last call except r2/r3 as described. Restore
s0 and ra from the guest frame. Call-site ra values are module+4A6FC and
module+4A714. Callee clobbers of HI/LO remain observable. Without calls
HI/LO are unchanged. The function itself has no writes beyond its save area.

## Selected other face-up candidate, +571A0

The arguments are context in r4, candidate player in r5 and zone in r6.
Save s0, s1, s2 and ra as four words in the 16-byte guest frame. Set
s0=zone, s1=player, s2=context. Compare full player with source-owner bit.
Equality rejects. Next reject signed zone >= 5. Negative values proceed.

The player address masks to one bit while equality preserves the full word.
Set HI=0, LO=(player&1)×4012, r3=LO and r7=zone×20 with 32-bit wrapping.
Address the slot at module+10E51C plus those strides. Require low-13-bit
card ID nonzero, then the entire unsigned halfword at slot+8 nonzero.
Compare the full selected-player word at module+10C5A0 with player, then
the full selected-zone word at module+10C5BC with zone. Either mismatch
rejects. Earlier rejects leave r2=0 and preserve the registers not yet set.

On a complete match r2=selected zone, and call +E80AC with the current
arguments, including r7=zone stride. Its zero result returns zero. On a
nonzero result restore context/player/zone in r4–r6, retain all other live
argument registers and call +E7FD8. Return whether that result is zero.
No pointer, ownership or card-effect assumption is imposed on either
callee beyond this observed interface. Call-site ra values are module+57278
and module+57294. Restore the saved registers and stack pointer on exit.

The slot-1 registry associates card 5799 with +571A0. That association is
not evidence of an additional effect-specific condition.

## Differential evidence and reproduction

The generated-EU host oracle checks 262,144 cases, repeated under UBSan.
It compares every integer register at calls, HI/LO, final registers, the
entire guest frame and context bytes before/after callbacks. Controlled
callees vary return values and volatile clobbers and mutate the card ID
and flags. Inputs include all 16-bit initial IDs, all four groups, both
override bits, subtypes 0–7, players 0–3, negative zones, zones above four,
empty slots, noncanonical face-up flags and selected-coordinate mismatches.

Run from the repository root with original EU functions generated locally.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for addr in 09eb5eac 09ec29a0; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done >"$tmp/policy_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/context_policy/driver.cpp decomp/libduel_eng/context_policy_and_candidate.cpp -o "$tmp/test"
"$tmp/test"
~~~

A separate Unicorn test checks 4096 vectors per function at each of
09E6B800 and 09000000, totaling 16,384 native executions. Every one of the
85 policy and 69 candidate instruction offsets was visited. Absolute data
pairs and direct calls are relocated from the original PRX instructions.
These bounded tests use controlled callees and cannot prove actual callee
behavior. Runtime compatibility is a separate gate. Both swaps lack pure
and regions declarations, so the engine's verifier skips their comparison.

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Idecomp -Iruntime/core \
    tools/test/tf1effects/context_policy/native_driver.cpp \
    decomp/libduel_eng/context_policy_and_candidate.cpp -o /tmp/context_policy.so
python3 tools/test/tf1effects/context_policy/native_differential.py \
    --prx /path/to/your/libduel_eng.prx --library /tmp/context_policy.so
~~~

No original game bytes or generated implementation are distributed with
these tests. The native oracle requires a local exact-hash original EU PRX.
The official recorded-session command requires Windows MSYS2, unavailable
in this environment. A separate Fedora MinGW game build is used for local
Wine replay compatibility, with unrelated baseline fixes kept private.

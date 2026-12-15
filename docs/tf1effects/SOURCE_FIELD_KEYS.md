# EU source feasibility and preparation callbacks

These ten leaf callbacks use the effect-context argument in r4. They perform
no writes or calls and have no stack frame. r2 is the result. Unlisted integer
registers, floating registers and HI/LO remain unchanged. All addresses below
are offsets from the loaded libduel_eng module, originally at 09E6B800.
Registry associations establish callback roles, without establishing broader
card-effect semantics. These implementations preserve each whole function.

## Shared source layout

The existing SourceHeader and SourceBytes views enforce two-byte card ID,
packed source and physical-key field widths. Owner is byte 2 bit 0, zone is
byte 2 bits 1–5, and physical key is halfword 4 bits 6–14. The field table is
at 10E4EC, player stride 4012 bytes. Slots begin 48 bytes into the record and
have stride 20. The slot key combines byte 1 bit 5 and halfword 2 bits 6–13.
Face-up is the entire unsigned halfword at slot+8. Key checks do not imply
occupancy. The source zone has no bound check beyond its five-bit extraction.
Mapped memory for each reached native load is a caller precondition.

## Individual contracts

| Offset | Registry cards and role | Result and evaluation order |
|---|---|---|
| 5CC44 | 4647, slot 3 | Read source key, source byte, then slot key. Return −1 on key mismatch. Read face-up only after a match. Return 1 if nonzero, otherwise −1. |
| 687F0 | 4769, slot 2 | Same loads as 5CC44, returning 0 for either rejection. |
| 6B528 | 5037, 5415, slot 2 | Compare source key to the source-coordinate slot key. Return boolean equality regardless of ID and face state. |
| 67AC0 | 4064, slot 2 | Nonzero r5 rejects before reading context. Require owner different from the full turn-player word, phase exactly 3, event exactly 14, and payload byte 22 bit 5 equal to owner. |
| 68CCC | 4823, slot 2 | Require event 11. Payload byte 21 bit 1 must equal 1 minus owner. Bits 7 and 6 must both be set. |
| 68F54 | 4812, 4844, 4895, 5210, slot 2 | Threshold is 2 for ID 4844, 3 for ID 4812, otherwise 1. Select player by XOR of source owner with source byte 3 bit 6. Unsigned count word at 10E4FC plus player stride must reach threshold. |
| 6A8C0 | 4946, 4954, slot 2 | Event 15 compares payload byte 22 bit 5 to owner. Event 16 compares its bit 0. Other events reject without reading payload. |
| 6AD08 | 4967, slot 2 | Require phase 1, then owner different from full turn player. Return whether the other player's word at 10E4F8 is nonzero. |
| 6BAEC | 5127, slot 2 | Require phase 2. Accept when bit 20 of the source owner's word at 10E608 is clear. |
| 6C32C | 5180, slot 2 | Visit source owner's monster slots in ascending order 0–4. Require occupied low-13-bit ID, nonzero face-up halfword and slot-key parity different from owner. Return on first match. |

## Residual registers and short circuits

5CC44 and 687F0 leave r3=slot-key parity, r4=source key, r5=player
stride, r6=zone stride. 6B528 leaves r3=slot key, r4=slot parity,
r5=player record address and r6=the full source byte. All three set
HI=0, LO=player stride. Their loads accept empty or stale descriptors.

67AC0 leaves r3 as full source byte until the phase load, then phase until
the event load, then event. After owner extraction r5=owner. Its initial
mode rejection preserves r3/r5. 68CCC leaves r3=event on event rejection.
After acceptance of the event, r3=owner, r5=payload21, r4=payload bit 1.
6A8C0 leaves r3=event for an unsupported event and the selected payload bit
for either supported event. The context pointer remains in r4.

68F54 leaves r3=selected player stride, r4=owner, r5=full source byte,
r6=threshold, HI=0 and LO=selected stride. 6AD08 always leaves r5=1.
It preserves r3 on phase rejection, leaves r3=owner on turn rejection,
and r3=other-player stride with HI=0/LO=stride after reaching the count.
6BAEC leaves r3=phase on phase rejection. Otherwise r4=owner and
r3=player stride, HI=0, LO=stride.

6C32C leaves r5=player-zero record address, r6=4012, r7=owner,
r3=player record plus zone stride, HI=0 and LO=player stride. On success
r1=1 and r8=matching zone. On failure r1=0 and r8=5, while r3 retains
the last slot's record address. Owner is reloaded on each iteration.

## Reproduction and limits

The public host test requires locally generated EU source and extracts only
the ten function bodies into a temporary include. Compile against upstream
headers with strict warnings. Compare all integer registers, HI/LO, context
and selected-slot memory. Test source owners, all 32 source zones, random
physical keys, matching/mismatching parity, zero/noncanonical face flags,
random payloads and IDs, modes 0–3, phases 0–7 and turn words 0–3. Test the
original base and 09000000, adjusting only expected relocated addresses.
The implementation uses unsigned arithmetic for guest addressing and counts.

~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for addr in 09ec8444 09ed32c0 09ed3ff0 09ed44cc 09ed4754 09ed60c0 09ed6508 09ed6d28 09ed72ec 09ed7b2c; do
 sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done > "$tmp/source_keys.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/source_field_keys.cpp decomp/libduel_eng/source_field_keys.cpp -o "$tmp/test"
"$tmp/test"
~~~

Instruction review used the complete local EU bodies and native streams.
The local evidence ledger records archive hashes and line citations. Original
bytes and generated bodies are excluded from this contribution. Differential
sampling is bounded. Runtime coverage and the official recorded-session check
remain separate gates and must not be inferred from host test success.

# EU field candidate predicates

The slot 1 registry links fourteen card records to ten leaf callbacks.
The indirect calls at 09EB4758 and 09EB47B4 in the EU image pass the
effect context in r4, candidate player in r5 and zone in r6. Each callback
returns 0 or 1 in r2 without stores, calls or a stack frame. The table
uses offsets from the loaded libduel_eng base (EU 09E6B800). Card numbers
identify registry references only.

## Addressing and rejection order

Let P = 4012 × (r5 & 1), Z = 20 × r6, B = module base + 10E4EC hex.
Slot S = B + P + 48 + Z, with 32-bit wrapping. A monster bound checks
signed r6 < 5, so a negative zone can reach the load. The caller must
provide mapped guest memory for every reached load. Occupancy tests the
low 13 bits at S. Defense and face-up test entire unsigned halfwords at
S+6 and S+8. Owner is bit zero of context byte 2. Equality tests retain
all 32 bits of the candidate player, including for values above one.

Predicates below list conditions in evaluation order unless a load is
explicitly marked eager. All paths computing P leave HI zero and LO=P.
Early returns before multiplication preserve both registers. Registers
not listed alongside r2 retain their entry values.

| Offset | Cards | Acceptance and residual registers |
|---|---|---|
| 52D80 | 4963, 5431 | Monster bound, then the 5A014 conditions and register effects. |
| 53084 | 4887, 6406 | Monster bound, occupied, player differs from owner, defense zero. After bound r3=P and r6=Z. Face state is irrelevant. |
| 545B8 | 5138 | Read owner and ID eagerly, including on an invalid side or high zone. Require player exactly 1 minus owner, monster bound, occupied, face down and defense. r3=ID, r4=B, r7=P, r8=Z on all exits. |
| 55FF4 | 5365 | Monster bound, occupied, different player, face up and defense zero. After bound r3=P and r6=Z. |
| 56B4C | 5414 | Monster bound in r1, occupied, face up, different physical key. After bound r3=B+P+Z, r5=P and r6=Z until the key comparison below. |
| 577C8 | 5781 | Monster bound in r1, occupied, different physical key regardless of position. After bound r3=B+P+Z and r5=Z. r6 stays unchanged. |
| 586DC | 6068 | Require owner equality before monster bound. Then r3=P and r4=Z. Require occupied and accept immediately if face down. A face-up slot requires defense zero. |
| 5878C | 5918, 6069 | Monster bound, then r7=P and r3=B+P. Reject empty. Load event from context halfword 2 bits 6–11 into r3. Only event 15 replaces r3 with byte 22. Require full player equal to payload bit 0 and full zone equal to bits 1–4. |
| 5A014 | 4879, 5300 | Occupied and face down at any zone. r3=P and r4=Z. |
| 5A3C8 | 6221 | Occupied, different player and face down at any zone. r3=P and r6=Z. |

For 56B4C and 577C8 the context halfword at +4 supplies bits 6–14.
The slot key combines bit 5 of byte 1 as parity with bits 6–13 of
halfword 2 shifted left once. Comparing card IDs would collapse distinct
copies. Both comparison paths replace r3 with the slot key and r4 with
its parity even if the two keys match.

## Reproduction

Run from the repository root with locally generated EU sources. The
test extracts the ten original functions into a temporary include.
~~~sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for addr in 09ebe580 09ebe884 09ebfdb8 09ec17f4 09ec234c 09ec2fc8 09ec3edc 09ec3f8c 09ec5814 09ec5bc8; do
    sed -n "/^void libduel_eng_f_$addr(CPU .c) {/,/^}/p" gen/libduel_eng.c
done > "$tmp/field_candidates.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/field_candidate_predicates.cpp decomp/libduel_eng/field_candidate_predicates.cpp -o "$tmp/test"
"$tmp/test"
~~~

The fixed-seed matrix covers two module bases, players 0–3 and UINT_MAX,
zones −1 through 10 and 4096 vectors per combination. Compare all integer
registers, HI/LO and input memory for 4,915,200 invocations. Cases include
empty slots, noncanonical flags, matching and mismatched keys and payloads.
A separate local instruction run used 2048 vectors per function per base,
checking all integer registers, HI/LO, return control and absence of stores.
All instruction offsets were visited. These bounded tests cannot establish
which registry paths a particular recorded duel exercises.

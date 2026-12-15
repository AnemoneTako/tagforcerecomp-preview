# Life point predicates in the EU secondary registry

All four leaf callbacks take a valid effect context in r4 and return a Boolean in r2.
They make no calls, allocate no frame and write no guest memory. No secondary entry
inside these bodies appears in the EU translation. Secondary here describes the
registration table. There are no direct incoming calls in the module translation.
The registry establishes dispatch associations only. The payload units and trigger
conditions remain unresolved.

The low bit of the source byte at +2 selects the owner. The other player is its
complement. Life points are signed words at the beginning of each player record
(module +0x10E4EC, stride 0xFAC). L and H below are zero-extended halfwords at
context +20 and +22. No null or invalid-address path is defined by these functions.

| EU start | Module offset | Bytes | Registry file offsets and card IDs | True when |
|---|---|---:|---|---|
| 09E76F30 | B730 | 92 | FE470, FE478, FE480 for 4377–4379 respectively | H reaches opposing LP or L ≥ H |
| 09E77028 | B828 | 76 | FE490 for 4064 | L reaches owner LP or L ≥ 1500 |
| 09E815B0 | 15DB0 | 80 | FED98 for 4353 | Opposing LP < signed32(owner LP + 500) |
| 09E8214C | 1694C | 100 | FFEA0 for 5126 | Opposing LP ≤ 500 or owner LP > 1500 |

* B730 skips the L load on early success through a branch-likely delay slot.
  r3 records H below opposing LP, r4 the opposing record displacement, r5 H and r6 the L address.
* B828 tests 1500 in the taken delay slot only if L falls short of owner LP.
  r3 holds the owner displacement, r4 the owner index and r5 L.
* 15DB0 wraps the sum modulo 2^32 before the signed return-slot comparison.
  At owner LP 0x7FFFFE0C the limit becomes INT32_MIN, so even opposing LP zero fails.
  r3 holds the sum, r4 the record table address and r5 the opposing displacement.
* 1694C skips the owner load at exactly 500 opposing LP. At 501, owner LP
  1500 fails and 1501 succeeds. r1 retains the early condition, r3 opposing LP,
  r4 the table address, r5 the stride and r6 the owner index.

HI is zero. LO retains the displacement of the last multiplied player (opponent,
owner, owner, and for 1694C opponent on early success or owner otherwise).

## Reproduce from the source root with local EU generated C

The test disables tracing and hooks on the original bodies. Seed 128 covers all
packed source values, an edge grid and random words. The second base uses a
relocated destination table with inverted values at the original address.
Only the residual table address is rebased in the oracle. The harness compares
all GPRs, HI/LO and the context header, payload and both LP words. It requires
both outcomes per swap. This isolated check cannot establish runtime reachability.

```sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09e\(76f30\|77028\|815b0\|8214c\)(CPU \*c) {/,/^}/p' gen/libduel_eng.c > "$tmp/life_point_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/life_point_predicates.cpp decomp/libduel_eng/life_point_predicates.cpp -o "$tmp/test"
"$tmp/test"
```

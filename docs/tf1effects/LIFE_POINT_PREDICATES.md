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

## Where the context comes from

The EU load segment begins at file offset 0x60. Subtract that offset from
a registry file position before adding the module base. Each eight-byte
entry holds a card ID and a relocated handler pointer at +4. The table
numbers below identify the ranges in increasing address order, starting at zero.

| Table | Guest base in this copy | Row indices | Calls passing the row in r5 | Dispatcher |
|---|---|---|---|---|
| 0 | 09F699C0 | 74–76, 78 | 09E7C824, 09E7C92C | 09E7C420 |
| 2 | 09F6A478 | 24 | 09E87FA8 | 09E87760 |
| 7 | 09F6B470 | 58 | 09E88C18 | 09E87760 |

The table walks have upper bounds 257, 61 and 87 respectively and can
stop early. Each dispatcher retains the row across eligibility checks
and reads the callback pointer only on paths that pass those checks.

* At 09E7C668 and 09E7C794 the first dispatcher passes a context at
  guest SP +56 or +32 respectively. It forwards its incoming r6 in r5.
  At the latter call the delay slot sets the context pointer itself.
* At 09E878DC and 09E87A34 the second dispatcher uses the same two
  context positions and clears r5 in the call delay slot.
* All four predicates read only r4 on entry. The callback result in r2
  controls the following branch. A zero result skips the success path.
  An observed call through a different row in the same table does not
  demonstrate that any of these six card IDs passed the checks.

## Reproduce from the source root with local EU generated C

The test disables tracing and hooks on the original bodies. Seed 128 covers all
packed source values. At each base the test runs the 16⁴ edge grid twice,
flipping the owner for every tuple, then runs 65,536 randomized cases. The second base uses a
relocated destination table with inverted values at the original address.
Only the residual table address is rebased in the oracle. The harness compares
all GPRs, HI/LO, the full 24-byte context and both LP words. It requires
both outcomes for each owner at each base for every swap. This isolated check cannot establish runtime reachability.

```sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^void libduel_eng_f_09e\(76f30\|77028\|815b0\|8214c\)(CPU \*c) {/,/^}/p' gen/libduel_eng.c > "$tmp/life_point_originals.inc"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing -Idecomp -Iruntime/core -I"$tmp" tools/test/tf1effects/life_point_predicates.cpp decomp/libduel_eng/life_point_predicates.cpp -o "$tmp/test"
"$tmp/test"
```

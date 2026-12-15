# EU deferred command accounting, encoding, shuffle and 6550 queries

Coordination claim [#84](https://github.com/SLADJANDROO/tagforce-decomp/issues/84).
Independent original ULES-00600 EU instruction review, original PRX SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
No original game bytes, generated game code or US implementation code are included.

## Entry contracts

| EU address | Offset | Bytes | Swap | Contract |
|---|---|---:|---|---|
| `09F5B110` | `EF910` | 368 | UpdateDeferredCommandAccounting | For the full command word in the exact whitelist 2,3,7,8,12–17,21,23–31, update bits 15–18 of word +10C9D0 modulo 16. Nonzero a1 increments; zero decrements. Preserve unrelated bits and r2. For a counted command the original also leaves the updated flags word in a0; unlisted commands leave a0 unchanged. |
| `09F5B280` | `EFA80` | 156 | EncodeDeferredCommand | In a 272-byte guest stack frame, write the command halfword at SP+16 and optional argument halfword unless the full a1 equals 0xFFFFFFFF. For signed-positive payload length, call +F7650 and advance the halfword count by ceil(length/2). Do not clear the unused byte of odd-length padding. Invoke +EF910(low16(command),1) before +F68AC(buffer,2*words); return the latter result. |
| `09F40D68` | `D5568` | 264 | ConsumeDeckShuffleCommand | Read active packet at +10D0C0: player is bit15 of command, seed is the following two halfwords. Stage +10D8D0=0: clear active +10D8CC if Deck count <2, otherwise issue +F7588(19,player,0,0) and increment the live stage word. Stage=1: +F75D0(19) nonzero means busy; zero writes seed to +111C58, calls +DF794(player), issues +F7588(20,player,13,0) and clears active. Other stages are inert. Stage 1 remains 1 after the completion path. |
| `09F44114` | `D8914` | 120 | Check6550SideRuleGate | Reject if +E0C90(1-owner,5248,-1) is nonzero. Otherwise query +E0F04(5533); accept if zero. On nonzero, accept exactly when +E0C90(savedSecondArgument,5515,-1) is nonzero. Preserve the independent second argument and short-circuit order. |
| `09F21CDC` | `B64DC` | 152 | EnumerateOppositeGraveyardFor6550 | Compute opposite=1-a0; select player record by opposite&1. Traverse live unsigned count at record+0x14 in forward order. Read descriptor halfword at record+0x710+4*index; call +FC0F0 with low13 ID. Exact classification 22 calls +B88B4(opposite,14,index). Reload the count after native calls. No independent capacity check or synthesized success result. |

## Important boundaries

The accounting word is not a storage acknowledgement. The encoder has 256 bytes of local packet storage; callers must supply valid length and pointers. Positive odd lengths preserve the original padding byte, rather than silently changing the packet. Nonpositive signed lengths omit the copy. The native submission and its imported provider remain unmodified. Native call boundaries are retained through the existing context helper. For the shuffle consumer, a busy UI response is not completion; the outer dispatcher owns stage lifetime, and direct repetition of the ready stage can shuffle again. The native permutation, rule queries, classifier and candidate append remain their own entry points. The two 6550 functions describe specific observed native conditions, not general Special Summon legality. Classification 22 is intentionally a numeric native predicate rather than an invented public type name.

## Historical evidence

Private independent TF1Effects archive (not shipped):
- `docs/CODEX_HANDOFF/NATIVE_RESOLVER_COMMAND_REPLAY.md`, 5G10.89–90, accounting and encoder.
- `docs/CODEX_HANDOFF/NATIVE_DECK_SHUFFLE_CONSUMER.md`, 5G10.111, active command 0x54, stages, RNG and replay counterexamples.
- `docs/CODEX_HANDOFF/NATIVE_G1_CONDITION_QUERIES.md`, 5G10.180–183, side-rule gate and opposite Graveyard enumeration.

The original reports were reopened and the original PRX was recovered and hash-checked. Historical replay counts are not included in the new comparison count.

## Newly executed tests

| Offset | Comparisons | Instructions reached |
|---|---:|---:|
| EF910 | 6720 | 92/92 |
| EFA80 | 768 | 39/39 |
| D5568 | 768 | 66/66 |
| D8914 | 768 | 30/30 |
| B64DC | 768 | 38/38 |
| Total | 9792 | 265/265 |

All comparisons passed after correcting the initial r2 discrepancy at D8914's first call. The accounting fixture covers 35 command words (0–31 and three high-word cases), all 16 counter values, and four direction words (zero, one, two, all ones) at three modeled bases. EFA80 executes the actual original EF910 body as a nested call in the instruction interpreter and the actual C++ EF910 replacement in the host runner, rather than using a duplicated accounting model. Fixtures vary the optional argument, signed payload lengths, odd-byte padding (prefilled stack), both sides, shuffle stage and busy state, rule responses and descriptor IDs. Compare r2, stack balance, ordered a0–a7/r2/SP at native calls, CRC32 of the duel-state fixture, CRC32 of relevant copy-source/encoded payload bytes, and additionally final a0 for EF910. Selected original HI16/LO16 relocations are applied at modeled bases 0, 0x10000 and 0x1B800. The host test-double build uses C++17 `-Wall -Wextra -Werror -O2`. Published source and test blobs match the locally tested versions.

```sh
python3 tools/test/tf1effects/command_consumers/compare.py /path/to/libduel_eng.prx
```

Requires Python 3, g++ and zlib development headers. The harness verifies the original PRX hash and includes only an instruction interpreter and controlled endpoints. Its copy model, controlled submit result, hypothetical shuffle seed mutation, rule and classification responses and candidate-count update are fixture behaviors, not reimplementations of the underlying providers. In particular this is not a real shuffle permutation replay, transport test, full candidate-storage replay, whole-memory comparison, all-register equivalence or full relocation loader. Instruction reach is not complete path or input-domain coverage. The complete imported libehsys provider is outside the available historical binary set. No automatic runtime verification flags are asserted; real-header/full Recomp build, official full-tree registration scan and vanilla/TF3Cards runtime replay remain pending.

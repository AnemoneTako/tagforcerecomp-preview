# Native effect dispatch — batch 03

Independent EU ULES-00600 research. Module base in catalog: 0x09E6B800. Original PRX SHA-256: 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.

## Contracts

| EU offset | Swap | Arguments | Absent callback | Side effects |
|---|---|---|---|---|
| 0x48ED0 | DispatchEffectFeasibility | context, query argument | 1 | callback-dependent |
| 0x48F1C | DispatchCandidatePredicate | context, player, position | 1 | clear mode before callback only |
| 0x48F78 | RevalidateCandidatePredicate | context, player, position | 1 | a3=1; mode=1 during callback, clear on every exit |
| 0x49644 | DispatchEffectPreparation | current context, second argument | 1 | callback-dependent |
| 0x49690 | HasEffectPreparation | context | 0 | lookup only |
| 0x496C4 | DispatchOperandSelection | current context, second argument | 1 | callback-dependent |
| 0x49710 | HasOperandSelection | context | 0 | lookup only |
| 0x49808 | HasNativeResolverCallback | context | 0 | lookup only |
| 0x478B8 | BoundedDuelRandom | bound | n/a | advance native RNG exactly once |

Presence queries return 1 for a non-null selected callback. Dispatchers return the complete r2 value, including non-Boolean continuation values. No callback address is a host pointer. The shared registry entry in effect_program.h is 24 bytes; its callback array is ordered Resolve, AcceptCandidate, CheckFeasibility, PrepareCost, SelectOperands. This is separate from live effect list records.

The candidate mode word at module+0x10CFA0 is deliberately not restored to its old value. The ordinary predicate leaves it unchanged on a missing callback; otherwise clears before calling and does not clear afterwards. Revalidation sets it to one before the call and clears after, including the missing-callback path. Preserve callback-induced writes and do not collapse these wrappers into a single Boolean query.

## Hook boundary

Call the original lookup entry through SwapCtx::callLocal, even when its swap is enabled. TF3Cards can supply a replacement program row. Do not bypass that hook by searching the vanilla registry directly. Forward callback calls through SwapCtx::callAddr. The bounded RNG likewise calls its existing native entry rather than duplicating the seed update. All nine wrappers retain a 16-byte guest stack frame. None declares pure/regions because callback and hook effects are not comprehensively bounded here. TF_DECOMP_VERIFY does not automatically compare these nine wrappers; use isolated tests and baseline versus replacement-only replays.

## Validation performed

The nine new wrapper bodies were inspected directly in the hash-matched EU PRX. A limited MIPS interpreter executed the original wrapper instructions with controlled lookup/callback/RNG endpoints. The corresponding C++ translation units were built using g++ C++17 -Wall -Wextra -Werror against an isolated SwapCtx test double. The differential matrix used 720 cases per registry wrapper (missing row, null callback, present callback; initial mode, return value, callback write, player/position and a3 variants), and 48 bounded-RNG cases. Total 5,808 cases, repeated with two guest-memory bases for 11,616 comparisons, zero differences. Compared r2, modeled mode and seed words, guest SP, endpoint order/address, a0..a3, SP and mode at each endpoint. The original interpreter used module-relative addresses; relocation was modeled in the C++ test double, not a second relocated MIPS execution.

This is a bounded test, not a replay of the actual callbacks or plugin hooks. The test double is not the upstream runtime. The shared registry refactor keeps its existing search and row representation. No complete upstream build, real-header compile, game replay, or mod regression was performed for this batch yet. Test fixtures are not included in this commit. No original binary or generated code is committed.

## Deferred work

Do not replace the resolver at +0x49744 with a generic slot-0 call: when context byte +4 has bit 5 set and the halfword at +0x18 is 6517, it has a special path, conditionally calling +0x2DE4C and setting bit 3. That branch must be implemented and verified with its native context and side effects first. Other paths including full feasibility matching, scheduling and candidate reentry remain for later batches.

See [ENGINE_MAP.md](ENGINE_MAP.md) and [CONTRIBUTOR_GUIDE.md](CONTRIBUTOR_GUIDE.md).

# Native feasibility matcher (EU ULES-00600)

## Contract

FUN_09eb4d20, module offset 0x49520, 292 bytes. Input a0 is a guest activation context; a1 is the feasibility argument. Return r2 is 0 or 1.

The hook-aware lookup at +0x48D74 selects the effect program. A missing row allows. If slot 2 exists, the matcher publishes the context at +0x10CE6C during the call, then restores the previous value. Zero rejects; signed results >=2 allow immediately; other nonzero values enter ordinary candidate enumeration.

The ordinary path clears +0x10CFA0 even when slot 1 is absent. Missing slot 1 allows. Otherwise publish the context once and visit players 0 and 1, positions 0 through 10 in order. Reload the candidate callback each iteration. A nonzero result accepts; exhaustion rejects. Restore the original context on both exits. Do not clear the mode or republish the context between callbacks.

Callback bodies may change other guest state, so this swap does not declare pure or a limited verification region. Runtime verify mode cannot automatically compare it.

## Reproduction

From the repository root with Python 3 and a host C++17 compiler:

```sh
python3 tools/test/tf1effects/test_feasibility.py /path/to/libduel_eng.prx
```

The runner validates the EU original SHA-256, compiles the production source with its shared registry header and a temporary test double, and interprets the original routine from the supplied PRX. The fixture varies two modeled bases, row and callback presence, six signed-threshold results, 22 acceptance positions plus exhaustion, and callback replacement.

Re-executed in this publication session: **4,416 comparisons, zero differences**. Compiler flags: -std=c++17 -Wall -Wextra -Werror. Compared return, candidate count/order, final context, mode and callback pointer. Selected callback arguments and stack balance are asserted. Controlled callees and modeled relocation limit the scope: this is not full CPU or guest-memory equivalence, a real-header build, or a vanilla/mod replay. Those remain pending. No proprietary binary or instructions are embedded in the test sources.

## Related research

Historical contracts in proposed_functions.csv: EvaluateEffectAdmission (+0x654B0), BuildAdmissionContextAndCheck (+0x65AE0), AdmitAndQueueEffectRequest (+0x49E40), InsertEffectContext (+0x49BB0), PromotePendingEffectContexts (+0x4DE54). These are separate targets, not implemented here.

Independent research source references: NATIVE_DRAW_ADMISSION_AND_PREPARE.md and NATIVE_EVENT_REQUEST_AUDIT.md in the TF1Effects archive. This document refines the earlier matcher description, particularly signed comparison and context/mode lifetime.

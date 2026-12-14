# Initial seven swaps: runtime validation

Contributor-reported local test on 2026-12-14, PR #161 source commit c60d84c1b20da824e714108598d5cd84f6a07148, Fedora 42, MinGW-w64 and Wine staging 10.20.

The seven source replacements passed a real-header C++17 syntax check. The runtime cross-compiled and linked in a diagnostic configuration: the identical duplicate PushMatrixStack declaration was removed locally and libduel_draw swap sources were excluded because of pre-existing duplicate declarations/overlapping implementations. Those workarounds were not included in the contribution.

The diagnostic executable was run against the user's installed game with only the seven new swaps selected and TF_DECOMP_VERIFY=1. The contributor reported a working duel. Their extracted log recorded 7 active swaps, six distinct first calls and no MISMATCH or CRASH lines.

| Swap | Observed first call |
|---|---|
| FindEffectProgram | Yes |
| IsSideInversionPolicyCard | Yes |
| AdvanceDuelRandomState | Yes |
| IsResolverExecutionDeferred | Yes |
| FindCandidateEnumeratorIndex | Yes |
| CountOccupiedMonsterRecords | Yes |
| FindSerialByCardId | No |

The runtime's verify mechanism compares the selected return values and, for the RNG, the declared seed write region. It keeps the original outcome in verification mode. These observations are not proof of all branches or of normal replacement-only play. A full unmodified upstream build, replacement-only replay, serial-lookup coverage and TF3Cards regression remain unverified in this report.

The runtime counted 4,225 functions in libduel_eng, whereas the research site's prior inventory counted 3,348. Do not combine those denominators without reconciling function discovery/index definitions.

PR #161 has since merged. This document records observed evidence, not a retroactive assertion that every originally proposed merge gate passed. No generated game code, assets or private session files accompany it.

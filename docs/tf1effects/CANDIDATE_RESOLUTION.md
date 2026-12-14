# Native resolution and candidate storage — batch 04

Independent EU ULES-00600 research. Module catalog base 0x09E6B800; original PRX SHA-256 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91.

## Resolution

EU +0x49744 (09EB4F44), a0 = context guest address, a1 = phase, r2 = callback result or zero. Normally calls the hookable registry lookup, then invokes slot 0 if present. A missing row or callback returns zero. The full phase/result are preserved. The alternate path is selected by context byte +4 bit 5 and halfword +0x18 == 6517. On that path bit **2** suppresses the call to +0x2DE4C; otherwise the helper takes (1 - (context byte +2 & 1), 1, 1). The wrapper reloads byte +4 and sets bit **3**, then returns zero. Bit 3 is not the skip flag. Do not assume this special extension exists for all 24-byte activation contexts. The helper is deliberately left native; its internal behavior is not claimed here.

## Candidate storage

The shared candidate_storage.h holds the eight-byte registry row and array locations. Candidate count at +0x10D8E8; descriptor words at +0x10D8EC; metadata halfwords at +0x10E0EC. There are 512 storage slots, with the observed count saturating at 511. The registry has 364 ordinary rows and a searchable final sentinel. The existing FindCandidateEnumeratorIndex lookup is unchanged apart from sharing its layout/constants.

| EU offset | Contract |
|---|---|
| 0xB88B4 | a0 player (low bit), a1 zone, a2 position for off-field sources. Copy a full four-byte descriptor and write the zone as a halfword; increment count only below 511. No new bounds checks. No meaningful r2 result established. |
| 0xB8BC8 | a0 owner, a1 card ID, a2 argument. Lookup low 16 bits of ID, reset count even on miss, call enumerator if nonnegative index, return final count. |
| 0xB8C28 | Same arguments. Lookup first, save count, invoke enumerator if present, restore count, return unsigned delta. Array contents remain changed. |

For the five off-field zones 11–15, source addresses use existing player-record offsets for hand, extra deck, deck, graveyard and Zone F. The default field path uses zone * 20, ignoring the third argument. This is native behavior, not validation of arbitrary zone values. Metadata here is only the zone; later operations may add other fields. When count is 511 the final entry can be overwritten repeatedly. Never replace this with an ordinary capacity check without a separate behavior-change proposal.

Enumerator lookup receives a masked ID; the callback receives the original full ID and the original owner/argument. A nonnegative index calls the stored guest pointer without an extra null check. No real sentinel callback or null pointer invocation was tested. Preserve native call boundaries for plugin compatibility. No swap in this batch is marked pure or automatically verified: callbacks can modify memory and the resolver invokes a native special helper.

## Validation

The original four bodies were disassembled from the hash-matched EU PRX, then executed in a limited instruction interpreter with controlled native call endpoints and modeled guest memory. The three new C++ source/header files were compiled against a host SwapCtx test double using C++17 -Wall -Wextra -Werror.

| Function | Comparisons across two modeled bases |
|---|---:|
| DispatchEffectResolution | 7,776 |
| AppendNativeCandidate | 4,608 |
| ResetAndEnumerateCandidates | 1,728 |
| CountCandidateDelta | 1,728 |
| Total | 15,840 |

All compared values matched after correcting the special resolver flag distinction. Compared r2 (including an initialized register for the void-like append), restored SP, context flags, candidate count and sampled descriptor/metadata locations, call order/address, a0..a3, SP and count at controlled call boundaries. Cases include both players, all 16 ordinary zone codes, missing rows, null resolver callbacks, sentinel index routing to a controlled callback, saturation, different phase results, and helper-induced flag changes. Two bases model relocation of C++ guest accesses, not two separately relocated native executables.

The fixtures do not exercise actual registry callbacks, the special helper body, arbitrary malformed inputs or real plugin hooks. The isolated test sources and original binary are not published in this PR. No new real-header build or runtime replay has been performed. The existing lookup refactor shares its layout without changing its algorithm; the new wrappers were tested separately against the test double.

## Runtime test

Build and exercise these four swaps together with the previous sixteen, then inspect first-call coverage and compare with a baseline replay. In particular test effect resolution and selection of cards from distinct zones. TF_DECOMP_VERIFY does not automatically compare these stateful swaps. Keep unexercised branches explicitly listed as pending. Do not treat a successful duel as a complete oracle regression.

See [ENGINE_MAP.md](ENGINE_MAP.md), [EFFECT_DISPATCH.md](EFFECT_DISPATCH.md) and [CONTRIBUTOR_GUIDE.md](CONTRIBUTOR_GUIDE.md).

# EU duel-engine map

Independent TF1Effects research, based on the EU ULES-00600 module. All names below are operational descriptions, not recovered source symbols. Address notation is module-relative unless explicitly marked as a guest virtual address. The full catalog is [proposed_functions.csv](proposed_functions.csv); detailed historical fixture sources are not bundled. Read [CONTRIBUTOR_GUIDE.md](CONTRIBUTOR_GUIDE.md) before adding swaps.

## Keep these concepts separate

- A printed card ID identifies a card definition. A physical key/serial identifies a duel instance; a field coordinate can later contain a different instance of the same ID.
- The static effect program registry is not the live linked effect list (CardEffectEntry in duel_data.h).
- A candidate enumerator is not the main registry's candidate predicate. The former enumerates potential operands, the latter accepts/rejects a candidate for an effect.
- A native notification, effect context, action FIFO packet and deferred envelope belong to different protocols. The same numeric code does not establish equivalence.
- Admission, queue insertion, effect resolution, requested movement and completed movement are different stages.

## Registry and activation

The four sorted program tables are 24-byte rows: uint32 card ID, then five uint32 guest callback addresses. Their module offsets and ordinary row counts are:

| Group | Offset | Rows |
|---|---:|---:|
| 0 | 0x100644 | 765 |
| 1 | 0x104DFC | 455 |
| 2 | 0x1078A4 | 176 |
| 3 | 0x108924 | 214 |

FindEffectProgram (+0x48D74) reads the first four bytes of a context. Event = (sourceEvent >> 6) & 0x3F; group = (sourceEvent >> 12) & 3. Group 2/event 0x23 selects group 0. Return a guest address, or zero, not a row index. Keep the existing group-3 lookup wrapper traversing the native lookup hook for TF3Cards compatibility.

| Callback | Row offset | Dispatcher offset | Observed role |
|---|---:|---:|---|
| 0 | +0x04 | 0x49744 | Resolution; zero completes, nonzero continuation |
| 1 | +0x08 | 0x48F1C | Candidate predicate; missing callback permits |
| 2 | +0x0C | 0x48ED0 | Feasibility; zero rejects |
| 3 | +0x10 | 0x49644 | Preparation/cost preparation |
| 4 | +0x14 | 0x496C4 | Operand selection |

These are operational roles, not universal gameplay timing classes. MatchEffectFeasibility (+0x49520) interprets slot 2: 0 rejects, 1 takes the ordinary candidate scan (two sides, 11 positions), >=2 bypasses that scan. Missing row/candidate predicate can permit the documented path. Do not conflate callback returns with outer frame states.

One observed admission/resolution route:

```mermaid
flowchart TD
    A["Build admission context +0x65AE0"] --> B["Admission / feasibility +0x654B0 / +0x49520"]
    B --> C["Admit and queue +0x49E40"]
    C --> D["Insert context +0x49BB0"]
    D --> E["Promote pending contexts +0x4DE54"]
    E --> F["Advance frame +0x4BA48 (selected paths)"]
    F --> G["Dispatch resolution +0x49744"]
    G --> F
```

The graph is a conceptual view of observed stages, not an exhaustive direct call graph. Mode 0 insertion appends a 24-byte context. Alternate modes need independent review. Pending-to-active promotion copies up to 16 records; the historical n>=16 path compacts from original index 15 (retains the last copied record). Preserve that behavior pending fuller scheduler analysis. Stage 6 stores the complete native callback phase; zero advances to stage 7. A nonzero phase is not a completed effect.

## Candidate selection and physical identity

The sorted eight-byte enumerator table at +0x10B018 has 364 ordinary records and a searchable final sentinel. FindCandidateEnumeratorIndex (+0xB8B58) returns 364 for 0xFFFF and -1 for an absent ID. This is separate from system ID 0xFFFE. Do not execute a sentinel callback just because lookup succeeds.

AppendNativeCandidate (+0xB88B4) writes a descriptor and metadata; saturation repeatedly overwrites index 511. CountCandidateDelta (+0xB8C28) restores the saved count but not necessarily the candidate arrays, so it is not pure. FindCandidateByRank (+0x47820) returns the one-past-count address on miss, not zero.

FindSerialByCardId (+0xDEDA4) scans the preferred parity first, then the opposite parity. It returns zero both for a miss and a possible key-zero hit. A caller must establish the parity domain. LocatePhysicalCardKey (+0xDEA14) is a different query, with a different miss convention.

For the documented Sakuretsu target path, selected-operand persistence precedes physical identity/metadata checks (+0xA3174), then candidate revalidation (+0x48F78), then the destruction request (+0xCA1AC). A printed-ID match does not authenticate the current occupant. A successful request is not proof of final movement.

## Queues, notifications and movement

| Offset | Operation | Important constraint |
|---|---|---|
| 0xCD700 | Enqueue native action packet | Four halfwords; mode 3 or count >=256 rejects |
| 0xCD8C4 | Dispatch active packet | Masks command to 12 bits; 104-entry bound |
| 0xCE07C | Pump action FIFO | Fetch, dispatch/busy, completion handshake; no next fetch in same completion invocation |
| 0xA9E94 | Publish notification | Deferred path precedes local block check; saturation overwrites slot 31 |
| 0xAA0C0 | Notification eligibility | Skips selected numeric codes; not universal event admission |
| 0xC08C4 / 0xC0A10 | Open/close notification batch | Local block before deferred route; unmatched close underflows |
| 0xC45C8 | Selection command request | CMD 0x29, not completed movement |
| 0xD1D80 | CMD 0x29 consumer | Staged source reorder, presentation wait, optional overflow ring |
| 0xD5568 | CMD 0x54 consumer | Phase 1 shuffle can repeat if directly replayed |

See [historical_commands.csv](historical_commands.csv), [event_sites.csv](event_sites.csv) and [adapter_subscriptions.csv](adapter_subscriptions.csv). Do not combine their namespaces. An enqueue call alone does not establish that the consumer ran.

## Reviewed guest layouts

The following layouts summarize historical EU observations, not new public ABI definitions. Define a shared C++ struct only when its required fields have been checked against the local EU body. Existing layouts take precedence until reconciled.

| Record | Size | Observed fields |
|---|---:|---|
| Effect context | 24 | +0 card ID u16, +2 source event u16, +4 runtime flags u16, +6/+7 two distinct count bytes, +8 five packed u16 operands, +0x12 overflow base u16, +0x14 payload u32 |
| Static effect program row | 24 | +0 card ID u32, +4 five guest callback addresses |
| Candidate enumerator row | 8 | +0 card ID u32, +4 guest callback address |
| Native action packet | 8 | +0 command u16, +2/+4/+6 command-specific u16 parameters |
| Linked rule record | 8 | +0 class-specific rule/value u16, +2 tag byte, +3..5 class-specific/unknown bytes, +6 next index u16 |
| Native summon action | 28 | +0 packed descriptor, +4/+6 flag halves, +8 zero on observed constructor, +0x0A..0x16 unknown, +0x17 observed low bits 3, +0x18 unknown word |
| Secondary candidate prefix | 24 | +0 card ID u16, +2 player/location word, +4 serial word, +6..0x17 opaque |

The secondary prefix uses player bit 0, location bits 1..5, serial bits 6..14 in its respective words; do not cast it to a main admitted context. The 28-byte summon layout is limited to the documented constructor path (+0x219D8). The linked rule record overlaps the already defined 8-byte live list layout; do not create an incompatible duplicate. The two count bytes in the main effect context are not interchangeable. Avoid manufacturing arbitrary contexts from these partial field maps.

## Next implementation groups

Start with reviewed leaves and existing-name reconciliation, then callback wrappers and admission, candidate storage and identity, FIFO consumers and frame scheduling. The 88 historical contracts are not 88 unclaimed functions: some overlap upstream swaps. Identify them by address and review the current implementation before writing another one. Preserve the EU native behavior even when it looks unusual.

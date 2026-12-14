/* EU native candidate list: storage and enumerator invocation.
 * See docs/tf1effects/CANDIDATE_RESOLUTION.md for contracts and limits. */
#include "candidate_storage.h"

namespace {
using namespace duel_eng;
constexpr const char *kModule = "libduel_eng";

namespace candidate_fn {
constexpr uint32_t AppendNativeCandidate = offsetOf(0x09F240B4);
constexpr uint32_t ResetAndEnumerateCandidates = offsetOf(0x09F243C8);
constexpr uint32_t CountCandidateDelta = offsetOf(0x09F24428);
}

/* Off-field entries are four-byte descriptors. Field slots have a 20-byte
 * stride; only their first four bytes are copied into candidate storage.
 * The native default branch handles field coordinates, without validation. */
uint32_t candidateSource(SwapCtx &x, uint32_t player, uint32_t zone, uint32_t position) {
    const uint32_t record = x.moved(kDuelPlayerRecords, kModuleBase)
        + (player & 1u) * kPlayerRecordStride;
    switch (zone) {
    case kZoneHand:      return record + kRecordHandUidEntries + position * sizeof(uint32_t);
    case kZoneExtraDeck: return record + kRecordExtraDeckUidEntries + position * sizeof(uint32_t);
    case kZoneDeck:      return record + kRecordDeckUidEntries + position * sizeof(uint32_t);
    case kZoneGraveyard: return record + kRecordGraveyardUidEntries + position * sizeof(uint32_t);
    case kZoneF:         return record + kRecordZoneFUidEntries + position * sizeof(uint32_t);
    default:
        return x.moved(kFieldCardSlots, kModuleBase)
            + (player & 1u) * kPlayerRecordStride + zone * kFieldCardSlotStride;
    }
}

/* EU +0xB88B4: a0=player, a1=zone, a2=off-field index.
 * Copies descriptor bits verbatim, not a floating-point conversion.
 * Stores only the zone in metadata; no player or ordinal encoding here.
 * At count 511 the native code overwrites entry 511, leaving count unchanged.
 * The caller establishes the source and count domains; do not clamp them. */
void swap_AppendNativeCandidate(SwapCtx &x) {
    const uint32_t player = x.arg(0), zone = x.arg(1), position = x.arg(2);
    const uint32_t descriptor = x.at<uint32_t>(candidateSource(x, player, zone, position));
    auto &count = candidateCount(x);
    x.at<uint32_t>(x.addr(kCandidateDescriptorsOffset) + count * sizeof(uint32_t)) = descriptor;
    x.at<uint16_t>(x.addr(kCandidateMetadataOffset) + count * sizeof(uint16_t)) = static_cast<uint16_t>(zone);
    if (count < kCandidateSaturationIndex)
        ++count;
}
SwapReg reg_AppendNativeCandidate({"libduel_eng.AppendNativeCandidate", kModule,
    candidate_fn::AppendNativeCandidate, swap_AppendNativeCandidate});

/* The lookup is called with the low 16 bits of the card ID. The callback
 * receives the original three arguments, including the unmasked ID.
 * Keep the lookup hook boundary, and do not filter out the terminal row. */
uint32_t findEnumerator(SwapCtx &x, uint32_t owner, uint32_t cardId, uint32_t argument) {
    return x.callLocal(candidate_lookup_fn::FindCandidateEnumeratorIndex, cardId & 0xFFFFu,
        cardId, argument, x.arg(3), argument, cardId, owner, x.arg(7));
}

void invokeEnumerator(SwapCtx &x, uint32_t index, uint32_t owner, uint32_t cardId, uint32_t argument) {
    // The native branch tests signed index >= 0; a present row is called
    // unconditionally, even if its pointer is null. Do not invent a fallback.
    if (index & 0x80000000u)
        return;
    const auto &entry = x.at<CandidateEnumeratorEntry>(x.addr(kCandidateEnumeratorOffset)
        + index * sizeof(CandidateEnumeratorEntry));
    x.callAddr(entry.callback, owner, cardId, argument, x.arg(3),
        argument, cardId, owner, x.arg(7));
}

/* EU +0xB8BC8: lookup first, then clear the count even on a miss.
 * Returns the resulting count, not the callback's return register. */
void swap_ResetAndEnumerateCandidates(SwapCtx &x) {
    const uint32_t owner = x.arg(0), cardId = x.arg(1), argument = x.arg(2);
    GuestStack frame(x, 16);
    const uint32_t index = findEnumerator(x, owner, cardId, argument);
    candidateCount(x) = 0;
    invokeEnumerator(x, index, owner, cardId, argument);
    x.ret(candidateCount(x));
}
SwapReg reg_ResetAndEnumerateCandidates({"libduel_eng.ResetAndEnumerateCandidates", kModule,
    candidate_fn::ResetAndEnumerateCandidates, swap_ResetAndEnumerateCandidates});

/* EU +0xB8C28: save count AFTER lookup, invoke the enumerator, and return
 * the unsigned count delta. Restore only count, not descriptors/metadata.
 * This is intentionally not pure: callbacks can leave writes behind. */
void swap_CountCandidateDelta(SwapCtx &x) {
    const uint32_t owner = x.arg(0), cardId = x.arg(1), argument = x.arg(2);
    GuestStack frame(x, 16);
    const uint32_t index = findEnumerator(x, owner, cardId, argument);
    const uint32_t previous = candidateCount(x);
    invokeEnumerator(x, index, owner, cardId, argument);
    const uint32_t current = candidateCount(x);
    candidateCount(x) = previous;
    x.ret(current - previous);
}
SwapReg reg_CountCandidateDelta({"libduel_eng.CountCandidateDelta", kModule,
    candidate_fn::CountCandidateDelta, swap_CountCandidateDelta});

} // namespace

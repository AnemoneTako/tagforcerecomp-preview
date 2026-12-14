/* libduel_eng: small native state queries and RNG step, independently checked against the EU PRX.
 * This is a guest-memory view; do not turn these native policies into generalized card rules. */
#include "candidate_storage.h"
#include "effect_program.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace fn {
constexpr uint32_t IsSideInversionPolicyCard = offsetOf(0x09E88D4C);
constexpr uint32_t IsResolverExecutionDeferred = offsetOf(0x09EB536C);
constexpr uint32_t FindSerialByCardId = offsetOf(0x09F4A5A4);
constexpr uint32_t CountOccupiedMonsterRecords = offsetOf(0x09F4DB54);
}

constexpr uint32_t kRngSeedOffset = 0x111C58;
constexpr uint32_t kRngMultiplier = 0x343FD;
constexpr uint32_t kRngIncrement = 0x269EC3;
constexpr uint32_t kRngResultShift = 16;
constexpr uint32_t kRngResultMask = 0x7FFF;
// Exact EU policy IDs; do not extend this set by card type or summon method.
constexpr uint32_t kSideInversionPolicyCards[] = {6802, 6644, 5738, 5496};
constexpr uint32_t kResolverDeferEnabledOffset = 0x111C7C;
constexpr uint32_t kResolverCurrentSideOffset = 0x10C084;
constexpr uint32_t kSourceSideMask = 1;
constexpr uint32_t kReverseSideMask = 1u << 6;
constexpr uint32_t kCardIdMask = 0x1FFF;
constexpr uint32_t kSerialCardTableOffset = 0x110458;
constexpr uint32_t kSerialsPerParity = 256;
constexpr uint32_t kMissingIndex = 0xFFFFFFFFu;

struct EffectContextPrefix {
    uint16_t cardId;
    uint8_t sourceEventLow;
    uint8_t sourceEventHigh;
};
static_assert(sizeof(EffectContextPrefix) == 4, "effect context prefix layout");
static_assert(offsetof(EffectContextPrefix, sourceEventLow) == 2, "source event low byte");
static_assert(offsetof(EffectContextPrefix, sourceEventHigh) == 3, "source event high byte");

struct SerialCardEntry {
    uint16_t cardIdAndFlags;
    uint16_t unknown02;
};
static_assert(sizeof(SerialCardEntry) == 4, "serial card record layout");
static_assert(offsetof(SerialCardEntry, cardIdAndFlags) == 0, "serial ID field");

/* A four-ID policy in the native summon submission path, not a summon-method classifier.
 * The original compares the full argument, without masking it to 13 bits. */
/* EU +0x1D54C: a0 = full card ID; r2 = 0 or 1. No guest writes. */
void swap_IsSideInversionPolicyCard(SwapCtx &x) {
    const uint32_t cardId = x.arg(0);
    for (const uint32_t policyCard : kSideInversionPolicyCards) {
        if (cardId == policyCard) {
            x.ret(1);
            return;
        }
    }
    x.ret(0);
}
SwapReg reg_IsSideInversionPolicyCard({"libduel_eng.IsSideInversionPolicyCard", MODULE,
    fn::IsSideInversionPolicyCard, swap_IsSideInversionPolicyCard, true});

/* Advance the original 32-bit LCG; retain unsigned wrap and extract bits 16..30. */
/* EU +0x47884: no arguments; r2 = next 15-bit value. Writes the seed
 * word exactly once. The declared region lets verify mode compare the write. */
void swap_AdvanceDuelRandomState(SwapCtx &x) {
    auto &seed = x.at<uint32_t>(x.addr(kRngSeedOffset));
    seed = seed * kRngMultiplier + kRngIncrement;
    x.ret((seed >> kRngResultShift) & kRngResultMask);
}
SwapReg reg_AdvanceDuelRandomState({"libduel_eng.AdvanceDuelRandomState", MODULE,
    effect_fn::AdvanceDuelRandomState, swap_AdvanceDuelRandomState, false,
    [](SwapCtx &x, Regions &out) { out.push_back({x.addr(kRngSeedOffset), sizeof(uint32_t)}); }});

/* The disable word is checked before dereferencing the context. Compare the
 * entire native side word, not just its least-significant bit. */
/* EU +0x49B6C: a0 = context guest address; r2 = Boolean gate.
 * No transport enqueue here. The disabled path need not read a0. */
void swap_IsResolverExecutionDeferred(SwapCtx &x) {
    if (!x.at<uint32_t>(x.addr(kResolverDeferEnabledOffset))) {
        x.ret(0);
        return;
    }
    const auto &ctx = x.at<EffectContextPrefix>(x.arg(0));
    const uint32_t sourceSide = ctx.sourceEventLow & kSourceSideMask;
    const uint32_t reverseSide = (ctx.sourceEventHigh & kReverseSideMask) != 0;
    x.ret(x.at<uint32_t>(x.addr(kResolverCurrentSideOffset)) != (sourceSide ^ reverseSide));
}
SwapReg reg_IsResolverExecutionDeferred({"libduel_eng.IsResolverExecutionDeferred", MODULE,
    fn::IsResolverExecutionDeferred, swap_IsResolverExecutionDeferred, true});

/* Search the sorted registry, including its final sentinel. Return its index,
 * not the entry address; absent IDs return -1. */
/* EU +0xB8B58: a0 = card ID; r2 = index or 0xFFFFFFFF. No writes.
 * The terminal 0xFFFF row is searchable; lookup does not invoke its callback. */
void swap_FindCandidateEnumeratorIndex(SwapCtx &x) {
    const uint32_t id = x.arg(0);
    const uint32_t start = x.addr(kCandidateEnumeratorOffset);
    uint32_t first = 0, last = kCandidateEnumeratorLastIndex;
    while (first < last) {
        const uint32_t middle = first + (last - first) / 2;
        if (x.at<CandidateEnumeratorEntry>(start + middle * sizeof(CandidateEnumeratorEntry)).cardId < id)
            first = middle + 1;
        else
            last = middle;
    }
    x.ret(x.at<CandidateEnumeratorEntry>(start + first * sizeof(CandidateEnumeratorEntry)).cardId == id
        ? first : kMissingIndex);
}
SwapReg reg_FindCandidateEnumeratorIndex({"libduel_eng.FindCandidateEnumeratorIndex", MODULE,
    candidate_lookup_fn::FindCandidateEnumeratorIndex, swap_FindCandidateEnumeratorIndex, true});

/* Serial lookup checks the caller's preferred parity first, then its inverse.
 * The native input is used verbatim; 0 is also the miss value. */
/* EU +0xDEDA4: a0 = preferred parity (observed domain 0/1), a1 = ID.
 * r2 = first matching serial or zero; serial zero can itself match.
 * Do not turn this into a unique-card lookup or change its miss value. */
void swap_FindSerialByCardId(SwapCtx &x) {
    const uint32_t preference = x.arg(0), id = x.arg(1);
    const uint32_t table = x.addr(kSerialCardTableOffset);
    for (uint32_t pass = 0; pass < 2; ++pass) {
        const uint32_t parity = preference ^ pass;
        for (uint32_t i = 0; i < kSerialsPerParity; ++i) {
            const uint32_t serial = i * 2 + parity;
            const auto &entry = x.at<SerialCardEntry>(table + serial * sizeof(SerialCardEntry));
            if ((entry.cardIdAndFlags & kCardIdMask) == id) {
                x.ret(serial);
                return;
            }
        }
    }
    x.ret(0);
}
SwapReg reg_FindSerialByCardId({"libduel_eng.FindSerialByCardId", MODULE,
    fn::FindSerialByCardId, swap_FindSerialByCardId, true});

/* Count occupied monster slots, irrespective of face-up or effect eligibility. */
/* EU +0xE2354: a0 = player (low bit used); r2 = count in slots 0..4.
 * Read-only; occupancy is distinct from active effects or zone availability. */
void swap_CountOccupiedMonsterRecords(SwapCtx &x) {
    const uint32_t player = x.arg(0) & 1u;
    const uint32_t slots = x.moved(kFieldCardSlots, kModuleBase) + player * kPlayerRecordStride;
    uint32_t count = 0;
    for (int32_t i = kMonsterZoneFirst; i < kMonsterZoneEnd; ++i) {
        const auto &slot = x.at<FieldCardSlot>(slots + uint32_t(i) * kFieldCardSlotStride);
        if (slot.cardIdAndFlags & kCardIdMask)
            ++count;
    }
    x.ret(count);
}
SwapReg reg_CountOccupiedMonsterRecords({"libduel_eng.CountOccupiedMonsterRecords", MODULE,
    fn::CountOccupiedMonsterRecords, swap_CountOccupiedMonsterRecords, true});
}

/* EU slot-1 predicates. r4 = effect context, r5 = candidate player,
 * r6 = zone. The player argument is compared in full even though only
 * its low bit participates in the guest address. */
#include "card_descriptor.h"
#include "next_callbacks.h"

namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
constexpr const char *MODULE = "libduel_eng";
constexpr uint32_t kFieldStart = kFieldCardSlots - kDuelPlayerRecords;
static_assert(offsetof(FieldCardSlot, unknown06) == kSlotDefense);
static_assert(offsetof(FieldCardSlot, unknown08) == kSlotFaceUp);

// Construct only after any early exits that precede the native multiply.
struct Candidate {
    uint32_t playerOffset, zoneOffset, player, address;
    Candidate(SwapCtx &x)
        : playerOffset((x.arg(1) & 1u) * kPlayerRecordStride),
          zoneOffset(x.arg(2) * kFieldCardSlotStride),
          player(descriptorPlayerRecord(x, x.arg(1))),
          address(player + kFieldStart + zoneOffset) {
        x.c->hi = 0;
        x.c->lo = playerOffset;
    }
    bool occupied(SwapCtx &x) const { return descriptorCardId(x, address) != 0; }
    bool faceUp(SwapCtx &x) const { return x.at<FieldCardSlot>(address).unknown08 != 0; }
    bool defense(SwapCtx &x) const { return x.at<FieldCardSlot>(address).unknown06 != 0; }
};

bool belowMonsterLimit(SwapCtx &x) {
    return int32_t(x.arg(2)) < kMonsterZoneEnd;
}

// 52D80 and 5A014 differ only in the signed upper bound.
void faceDownSlot(SwapCtx &x) {
    const Candidate slot(x);
    x.c->r[3] = slot.playerOffset;
    x.c->r[4] = slot.zoneOffset;
    x.ret(slot.occupied(x) && !slot.faceUp(x));
}

void faceDownMonster(SwapCtx &x) {
    if (!belowMonsterLimit(x)) return x.ret(0);
    faceDownSlot(x);
}

// These three callbacks all defer reading the source until a slot is occupied.
bool occupiedOnOtherSide(SwapCtx &x, const Candidate &slot) {
    x.c->r[3] = slot.playerOffset;
    x.c->r[6] = slot.zoneOffset;
    return slot.occupied(x) && ctx::owner(x, x.arg(0)) != x.arg(1);
}

void otherAttackMonster(SwapCtx &x) {
    if (!belowMonsterLimit(x)) return x.ret(0);
    const Candidate slot(x);
    x.ret(occupiedOnOtherSide(x, slot) && !slot.defense(x));
}

void otherFaceUpAttackMonster(SwapCtx &x) {
    if (!belowMonsterLimit(x)) return x.ret(0);
    const Candidate slot(x);
    x.ret(occupiedOnOtherSide(x, slot) && slot.faceUp(x) && !slot.defense(x));
}

void otherFaceDownSlot(SwapCtx &x) {
    const Candidate slot(x);
    x.ret(occupiedOnOtherSide(x, slot) && !slot.faceUp(x));
}

// 545B8 reads the ID even for a rejected player or zone.
void opposingFaceDownDefenseMonster(SwapCtx &x) {
    const auto opponent = 1u - ctx::owner(x, x.arg(0));
    const Candidate slot(x);
    const auto id = descriptorCardId(x, slot.address);
    x.c->r[3] = id;
    x.c->r[4] = descriptorPlayerRecord(x, 0);
    x.c->r[7] = slot.playerOffset;
    x.c->r[8] = slot.zoneOffset;
    x.ret(x.arg(1) == opponent && belowMonsterLimit(x) && id && !slot.faceUp(x) && slot.defense(x));
}

void ownerMonsterExceptFaceUpDefense(SwapCtx &x) {
    if (ctx::owner(x, x.arg(0)) != x.arg(1) || !belowMonsterLimit(x)) return x.ret(0);
    const Candidate slot(x);
    x.c->r[3] = slot.playerOffset;
    x.c->r[4] = slot.zoneOffset;
    x.ret(slot.occupied(x) && (!slot.faceUp(x) || !slot.defense(x)));
}

// 56B4C and 577C8 compare nine-bit physical keys, including parity.
// The face-up variant also leaves different argument registers behind.
template<bool RequireFaceUp>
void distinctMonster(SwapCtx &x) {
    x.c->r[1] = belowMonsterLimit(x);
    if (!x.c->r[1]) return x.ret(0);
    const Candidate slot(x);
    x.c->r[3] = slot.player + slot.zoneOffset;
    x.c->r[5] = RequireFaceUp ? slot.playerOffset : slot.zoneOffset;
    if (RequireFaceUp) x.c->r[6] = slot.zoneOffset;
    if (!slot.occupied(x) || (RequireFaceUp && !slot.faceUp(x))) return x.ret(0);
    const auto sourceKey = ctx::serial(x, x.arg(0));
    const auto candidateKey = descriptorPhysicalKey(x, slot.address);
    x.c->r[3] = candidateKey;
    x.c->r[4] = candidateKey & 1u;
    x.ret(sourceKey != candidateKey);
}

void event15PayloadMonster(SwapCtx &x) {
    constexpr uint32_t requiredEvent = 15;
    if (!belowMonsterLimit(x)) return x.ret(0);
    const Candidate slot(x);
    x.c->r[7] = slot.playerOffset;
    x.c->r[3] = slot.player;
    if (!slot.occupied(x)) return x.ret(0);
    x.c->r[3] = ctx::event(x, x.arg(0));
    if (x.c->r[3] != requiredEvent) return x.ret(0);
    const auto coordinate = ctx::payload22(x, x.arg(0));
    x.c->r[3] = coordinate;
    x.ret(x.arg(1) == (coordinate & 1u) && x.arg(2) == ((coordinate >> 1) & 15u));
}

SwapReg hiddenMonster({"libduel_eng.IsFaceDownMonsterCandidate", MODULE, 0x52D80, faceDownMonster, true});
SwapReg otherAttack({"libduel_eng.IsOtherAttackMonsterCandidate", MODULE, 0x53084, otherAttackMonster, true});
SwapReg opposingDefense({"libduel_eng.IsOpposingFaceDownDefenseMonster", MODULE, 0x545B8, opposingFaceDownDefenseMonster, true});
SwapReg otherVisible({"libduel_eng.IsOtherFaceUpAttackMonster", MODULE, 0x55FF4, otherFaceUpAttackMonster, true});
SwapReg differentVisible({"libduel_eng.IsDistinctFaceUpMonsterCandidate", MODULE, 0x56B4C, distinctMonster<true>, true});
SwapReg different({"libduel_eng.IsDistinctMonsterCandidate", MODULE, 0x577C8, distinctMonster<false>, true});
SwapReg ownPosition({"libduel_eng.IsOwnerMonsterExceptFaceUpDefense", MODULE, 0x586DC, ownerMonsterExceptFaceUpDefense, true});
SwapReg eventCoordinate({"libduel_eng.MatchesEvent15PayloadMonster", MODULE, 0x5878C, event15PayloadMonster, true});
SwapReg hiddenSlot({"libduel_eng.IsFaceDownSlotCandidate", MODULE, 0x5A014, faceDownSlot, true});
SwapReg otherHidden({"libduel_eng.IsOtherFaceDownSlotCandidate", MODULE, 0x5A3C8, otherFaceDownSlot, true});
} // namespace

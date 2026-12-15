/* EU admission policy, separate from request packing and queue insertion.
 * See docs/tf1effects/CONTEXT_SCHEDULER.md. */
#include "effect_context.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace admission_fn {
constexpr uint32_t Evaluate = offsetOf(0x09ED0CB0);
constexpr uint32_t Blocked = 0x64C28;
constexpr uint32_t CompareCardClass = 0xFC1E8;
constexpr uint32_t CheckCardCategory = 0xFC150;
constexpr uint32_t CardSubtype = 0xFC108;
constexpr uint32_t ReadCost = 0x5B564;
constexpr uint32_t CountCostModifier = 0xE0F04;
constexpr uint32_t ChooseTemporarySlot = 0xE381C;
constexpr uint32_t FindSerialDescriptor = 0xDF158;
constexpr uint32_t MatchFeasibility = 0x49520;
}
constexpr uint32_t kPreviousCardRestriction = 6563;
constexpr uint32_t kCostModifierCard = 4908;
constexpr uint32_t kHandCostPerCopy = 500;
constexpr uint32_t kAdmissionFailureCodeOffset = 0x111CEC;
constexpr uint32_t kInsufficientLifeCode = 23;
constexpr uint32_t kMarkedFieldZoneEnd = 10;
constexpr uint32_t kDirectSubtype = 2;

uint32_t slotAddress(SwapCtx &x, uint32_t owner, uint32_t slot) {
    return x.moved(kFieldCardSlots, kModuleBase) + owner * kPlayerRecordStride + slot * kFieldCardSlotStride;
}
uint32_t withFirstArg(SwapCtx &x, uint32_t fn, uint32_t arg) {
    return contextCall(x, fn, arg, x.arg(1), x.arg(2), x.arg(3));
}
uint32_t match(SwapCtx &x, uint32_t context, uint32_t previous, uint32_t a2, uint32_t a3) {
    return contextCall(x, admission_fn::MatchFeasibility, context, previous, a2, a3);
}

/* The hand path temporarily materializes a field descriptor for feasibility.
 * It restores the hand zone, but clears rather than restores the scratch slot.
 * Reload the owner after callbacks, and preserve the original selected index. */
uint32_t matchFromHand(SwapCtx &x, uint32_t address, uint32_t previous, EffectContext &context) {
    const uint32_t slot = contextCall(x, admission_fn::ChooseTemporarySlot, sourceOwner(context),
        x.arg(1), x.arg(2), kZoneHand);
    const uint32_t initialSlot = slotAddress(x, sourceOwner(context), slot);
    x.at<FieldCardSlot>(initialSlot).unknown08 = 1;
    const uint32_t descriptor = contextCall(x, admission_fn::FindSerialDescriptor,
        (context.serialAndFlags >> 6) & kContextSerialMask, 1, x.arg(2), x.arg(3));
    const uint32_t owner = sourceOwner(context);
    x.at<uint32_t>(slotAddress(x, owner, slot)) = x.at<uint32_t>(descriptor);
    const uint32_t originalSourceByte = context.source & 0xFFu;
    setSourceZone(context, slot);
    const uint32_t result = match(x, address, previous, originalSourceByte, owner * kPlayerRecordStride);
    setSourceZone(context, kZoneHand);
    contextCall(x, context_fn::ClearBytes, slotAddress(x, sourceOwner(context), slot),
        sizeof(FieldCardSlot), x.arg(2), x.arg(3));
    return result;
}

/* EU +0x654B0: a0=context, a1=optional preceding context. Return native
 * admission result. This performs card-specific gating, signed LP checks,
 * and transient field materialization; it is not a pure predicate. */
void swap_EvaluateEffectAdmission(SwapCtx &x) {
    const uint32_t address = x.arg(0), previous = x.arg(1);
    GuestStack frame(x, 32);
    auto &context = x.at<EffectContext>(address);
    const uint32_t payer = sourceOwner(context) ^ ((context.source >> 14) & 1u);
    if (withFirstArg(x, admission_fn::Blocked, address)) {
        x.ret(0);
        return;
    }
    if (previous) {
        const uint32_t currentClass = withFirstArg(x, admission_fn::CompareCardClass, context.cardId);
        const uint32_t previousClass = withFirstArg(x, admission_fn::CompareCardClass, x.at<EffectContext>(previous).cardId);
        if (static_cast<int32_t>(currentClass) < static_cast<int32_t>(previousClass) ||
            (x.at<EffectContext>(previous).cardId == kPreviousCardRestriction &&
             !withFirstArg(x, admission_fn::CheckCardCategory, context.cardId))) {
            x.ret(0);
            return;
        }
    }
    uint32_t cost = withFirstArg(x, admission_fn::ReadCost, address);
    if (sourceZone(context) == kZoneHand)
        cost += kHandCostPerCopy * withFirstArg(x, admission_fn::CountCostModifier, kCostModifierCard);
    const uint32_t lp = x.at<uint32_t>(x.moved(kDuelPlayerRecords, kModuleBase) + payer * kPlayerRecordStride);
    if (static_cast<int32_t>(cost) >= static_cast<int32_t>(lp)) {
        if (payer == x.at<uint32_t>(x.moved(kLocalPlayer, kModuleBase)))
            x.at<uint32_t>(x.addr(kAdmissionFailureCodeOffset)) = kInsufficientLifeCode;
        x.ret(0);
        return;
    }
    if (sourceGroup(context) || withFirstArg(x, admission_fn::CheckCardCategory, context.cardId) ||
        withFirstArg(x, admission_fn::CardSubtype, context.cardId) == kDirectSubtype) {
        x.ret(match(x, address, previous, x.arg(2), x.arg(3)));
        return;
    }
    const uint32_t zone = sourceZone(context);
    if (zone == kZoneHand) {
        x.ret(matchFromHand(x, address, previous, context));
    } else if (zone < kMarkedFieldZoneEnd) {
        x.at<FieldCardSlot>(slotAddress(x, sourceOwner(context), zone)).unknown08 = 1;
        const uint32_t result = match(x, address, previous, 1, zone);
        x.at<FieldCardSlot>(slotAddress(x, sourceOwner(context), sourceZone(context))).unknown08 = 0;
        x.ret(result);
    } else {
        x.ret(match(x, address, previous, x.arg(2), zone));
    }
}
SwapReg reg_EvaluateEffectAdmission({"libduel_eng.EvaluateEffectAdmission", MODULE,
    admission_fn::Evaluate, swap_EvaluateEffectAdmission});
} // namespace

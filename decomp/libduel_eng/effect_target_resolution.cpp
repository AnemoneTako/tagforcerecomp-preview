/* Shared native target resolution; do not identify it with one card alone. */
#include "duel_data.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace fn {
constexpr uint32_t ResolveRevalidatedFieldTarget = offsetOf(0x09EE38D8);
constexpr uint32_t ResolveThroughSharedTargetHelper = offsetOf(0x09EE3B5C);
constexpr uint32_t ResolveAndValidateFieldOperand = offsetOf(0x09F0E974);
constexpr uint32_t RevalidateCandidatePredicate = offsetOf(0x09EB4778);
constexpr uint32_t RequestSingleFieldSlotDestruction = offsetOf(0x09F359AC);
}

/* a0=context; r2=Boolean. Authenticate operand zero first, then revalidate
 * the candidate, then request the action. Each callee remains hookable. */
void swap_ResolveRevalidatedFieldTarget(SwapCtx &x) {
    const uint32_t context = x.arg(0);
    GuestStack frame(x, 32);
    const uint32_t output = frame.addr() + 0x1C;
    if (!x.callLocal(fn::ResolveAndValidateFieldOperand, context, 0, output,
        x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7))) {
        x.ret(0);
        return;
    }
    const uint32_t coordinate = x.at<uint32_t>(output);
    const uint32_t player = coordinate & 0xFFu, slot = (coordinate >> 8) & 0xFFu;
    if (!x.callLocal(fn::RevalidateCandidatePredicate, context, player, slot,
        x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7))) {
        x.ret(0);
        return;
    }
    x.ret(x.callLocal(fn::RequestSingleFieldSlotDestruction, context, player, slot,
        x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7)) != 0);
}
SwapReg reg_ResolveRevalidatedFieldTarget({"libduel_eng.ResolveRevalidatedFieldTarget", MODULE,
    fn::ResolveRevalidatedFieldTarget, swap_ResolveRevalidatedFieldTarget});

/* The resolver callback deliberately ignores the helper result and returns
 * completion (zero). A failed target check does not imply a continuation. */
void swap_ResolveThroughSharedTargetHelper(SwapCtx &x) {
    GuestStack frame(x, 16);
    x.callLocal(fn::ResolveRevalidatedFieldTarget, x.arg(0), x.arg(1), x.arg(2),
        x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
    x.ret(0);
}
SwapReg reg_ResolveThroughSharedTargetHelper({"libduel_eng.ResolveThroughSharedTargetHelper", MODULE,
    fn::ResolveThroughSharedTargetHelper, swap_ResolveThroughSharedTargetHelper});
} // namespace

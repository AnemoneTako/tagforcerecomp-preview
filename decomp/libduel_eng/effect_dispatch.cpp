/* EU effect callback dispatch and presence queries.
 * See docs/tf1effects/EFFECT_DISPATCH.md for ABI and validation scope. */
#include "effect_program.h"

namespace {
using namespace duel_eng;
constexpr const char *kModule = "libduel_eng";

namespace fn {
constexpr uint32_t DispatchEffectFeasibility = offsetOf(0x09EB46D0);
constexpr uint32_t DispatchCandidatePredicate = offsetOf(0x09EB471C);
constexpr uint32_t RevalidateCandidatePredicate = offsetOf(0x09EB4778);
constexpr uint32_t DispatchEffectPreparation = offsetOf(0x09EB4E44);
constexpr uint32_t HasEffectPreparation = offsetOf(0x09EB4E90);
constexpr uint32_t DispatchOperandSelection = offsetOf(0x09EB4EC4);
constexpr uint32_t HasOperandSelection = offsetOf(0x09EB4F10);
constexpr uint32_t HasNativeResolverCallback = offsetOf(0x09EB5008);
}

/* The two candidate dispatchers expose different modes through this word.
 * Its wider engine meaning is not established; keep the observed lifetime. */
constexpr uint32_t kCandidateRevalidationModeOffset = 0x10CFA0;
constexpr uint32_t kAllowWithoutCallback = 1;

/* These wrappers have the same two-argument ABI and absent result, but
 * the callback roles remain separate. Capture arguments before lookup. */
uint32_t dispatchContextPair(SwapCtx &x, EffectCallback slot) {
    const uint32_t context = x.arg(0), argument = x.arg(1);
    GuestStack frame(x, 16);
    const uint32_t callback = lookupEffectCallback(x, context, slot);
    if (!callback)
        return kAllowWithoutCallback;
    return x.callAddr(callback, context, argument, x.arg(2), x.arg(3),
        x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}

uint32_t hasCallback(SwapCtx &x, EffectCallback slot) {
    GuestStack frame(x, 16);
    return lookupEffectCallback(x, x.arg(0), slot) != 0;
}

/* EU +0x48ED0: a0=context, a1=query argument. Returns the full callback
 * result, not a Boolean: the feasibility matcher distinguishes 0, 1, >=2. */
void swap_DispatchEffectFeasibility(SwapCtx &x) {
    x.ret(dispatchContextPair(x, EffectCallback::CheckFeasibility));
}
SwapReg reg_DispatchEffectFeasibility({"libduel_eng.DispatchEffectFeasibility", kModule,
    fn::DispatchEffectFeasibility, swap_DispatchEffectFeasibility});

/* EU +0x48F1C: a0=context, a1=player, a2=position. A missing row/callback
 * allows the candidate without touching the mode word. Otherwise clear it
 * immediately before the callback; do not clear it again on return. */
void swap_DispatchCandidatePredicate(SwapCtx &x) {
    const uint32_t context = x.arg(0), player = x.arg(1), position = x.arg(2);
    GuestStack frame(x, 16);
    const uint32_t callback = lookupEffectCallback(x, context, EffectCallback::AcceptCandidate);
    if (!callback) {
        x.ret(kAllowWithoutCallback);
        return;
    }
    x.at<uint32_t>(x.addr(kCandidateRevalidationModeOffset)) = 0;
    x.ret(x.callAddr(callback, context, player, position, x.arg(3),
        x.arg(4), x.arg(5), x.arg(6), x.arg(7)));
}
SwapReg reg_DispatchCandidatePredicate({"libduel_eng.DispatchCandidatePredicate", kModule,
    fn::DispatchCandidatePredicate, swap_DispatchCandidatePredicate});

/* EU +0x48F78: same explicit arguments as the ordinary predicate.
 * The native revalidation path also passes a3=1, publishes mode 1
 * during the callback, then clears the mode even when lookup misses.
 * This is not a save/restore guard: the previous word is discarded. */
void swap_RevalidateCandidatePredicate(SwapCtx &x) {
    const uint32_t context = x.arg(0), player = x.arg(1), position = x.arg(2);
    GuestStack frame(x, 16);
    const uint32_t callback = lookupEffectCallback(x, context, EffectCallback::AcceptCandidate);
    uint32_t result = kAllowWithoutCallback;
    auto &mode = x.at<uint32_t>(x.addr(kCandidateRevalidationModeOffset));
    x.c->r[7] = 1;
    if (callback) {
        mode = 1;
        result = x.callAddr(callback, context, player, position, 1,
            x.arg(4), x.arg(5), x.arg(6), x.arg(7));
    }
    mode = 0;
    x.ret(result);
}
SwapReg reg_RevalidateCandidatePredicate({"libduel_eng.RevalidateCandidatePredicate", kModule,
    fn::RevalidateCandidatePredicate, swap_RevalidateCandidatePredicate});

/* EU +0x49644: forward the two context arguments to cost/preparation.
 * Missing callback returns 1; present callback owns its side effects. */
void swap_DispatchEffectPreparation(SwapCtx &x) {
    x.ret(dispatchContextPair(x, EffectCallback::PrepareCost));
}
SwapReg reg_DispatchEffectPreparation({"libduel_eng.DispatchEffectPreparation", kModule,
    fn::DispatchEffectPreparation, swap_DispatchEffectPreparation});

/* EU +0x496C4: operand selection may be resumable. Preserve its exact
 * return and native call boundary; do not infer completion from it. */
void swap_DispatchOperandSelection(SwapCtx &x) {
    x.ret(dispatchContextPair(x, EffectCallback::SelectOperands));
}
SwapReg reg_DispatchOperandSelection({"libduel_eng.DispatchOperandSelection", kModule,
    fn::DispatchOperandSelection, swap_DispatchOperandSelection});

/* These queries look up the program but never execute its callback.
 * Leave pure unset: the lookup entry point can be intercepted by mods. */
void swap_HasEffectPreparation(SwapCtx &x) {
    x.ret(hasCallback(x, EffectCallback::PrepareCost));
}
SwapReg reg_HasEffectPreparation({"libduel_eng.HasEffectPreparation", kModule,
    fn::HasEffectPreparation, swap_HasEffectPreparation});

void swap_HasOperandSelection(SwapCtx &x) {
    x.ret(hasCallback(x, EffectCallback::SelectOperands));
}
SwapReg reg_HasOperandSelection({"libduel_eng.HasOperandSelection", kModule,
    fn::HasOperandSelection, swap_HasOperandSelection});

void swap_HasNativeResolverCallback(SwapCtx &x) {
    x.ret(hasCallback(x, EffectCallback::Resolve));
}
SwapReg reg_HasNativeResolverCallback({"libduel_eng.HasNativeResolverCallback", kModule,
    fn::HasNativeResolverCallback, swap_HasNativeResolverCallback});

} // namespace

/* EU resolution dispatch, including its non-registry special path.
 * See docs/tf1effects/CANDIDATE_RESOLUTION.md for the native ABI. */
#include "effect_program.h"

namespace {
using namespace duel_eng;
constexpr const char *kModule = "libduel_eng";
namespace resolver_fn {
constexpr uint32_t DispatchEffectResolution = offsetOf(0x09EB4F44);
constexpr uint32_t RunSpecialResolutionStep = offsetOf(0x09E9964C); // operational name
}
constexpr uint8_t kSpecialResolutionFlag = 1u << 5;
constexpr uint8_t kSkipSpecialStepFlag = 1u << 2;
constexpr uint8_t kSpecialStepMarker = 1u << 3;
constexpr uint8_t kSourceSideMask = 1;
constexpr uint16_t kSpecialResolutionId = 6517;

/* The regular admitted context is 24 bytes. This special path reads an
 * additional halfword at +0x18 only when flag bit 5 is set. Do not read it
 * unconditionally, or reinterpret every admitted context as this extension. */
struct ResolutionContextPrefix {
    uint16_t cardId;
    uint8_t sourceEventLow;
    uint8_t sourceEventHigh;
    uint8_t runtimeFlagsLow;
};
static_assert(offsetof(ResolutionContextPrefix, runtimeFlagsLow) == 4, "resolution flags");
constexpr uint32_t kSpecialResolutionIdOffset = 0x18;

/* EU +0x49744: a0=context, a1=phase. Zero denotes completion.
 * The special step is not a generic card callback; it bypasses lookup.
 * The helper receives the opposite source side and two literal ones.
 * Bit 2 skips the helper; bit 3 is set on exit. These are different
 * bits, not an idempotence guard. Reload flags after the helper. */
void swap_DispatchEffectResolution(SwapCtx &x) {
    const uint32_t context = x.arg(0), phase = x.arg(1);
    GuestStack frame(x, 16);
    auto &prefix = x.at<ResolutionContextPrefix>(context);
    x.c->r[9] = phase; // native lookup keeps the phase in t1
    if ((prefix.runtimeFlagsLow & kSpecialResolutionFlag)
        && x.at<uint16_t>(context + kSpecialResolutionIdOffset) == kSpecialResolutionId) {
        if (!(prefix.runtimeFlagsLow & kSkipSpecialStepFlag)) {
            const uint32_t oppositeSide = 1u - (prefix.sourceEventLow & kSourceSideMask);
            x.callLocal(resolver_fn::RunSpecialResolutionStep, oppositeSide, 1, 1,
                x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
        }
        prefix.runtimeFlagsLow |= kSpecialStepMarker;
        x.ret(0);
        return;
    }

    // Retain the hookable registry lookup and invoke the selected guest
    // callback. A missing row/callback completes, unlike the predicate ABI.
    const uint32_t callback = lookupEffectCallback(x, context, EffectCallback::Resolve);
    if (!callback) {
        x.ret(0);
        return;
    }
    x.ret(x.callAddr(callback, context, phase, x.arg(2), x.arg(3),
        x.arg(4), x.arg(5), x.arg(6), x.arg(7)));
}
SwapReg reg_DispatchEffectResolution({"libduel_eng.DispatchEffectResolution", kModule,
    resolver_fn::DispatchEffectResolution, swap_DispatchEffectResolution});

} // namespace

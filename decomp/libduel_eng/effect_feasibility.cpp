/* EU native effect feasibility matcher. See docs/tf1effects/FEASIBILITY.md. */
#include "effect_program.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace fn {
constexpr uint32_t MatchEffectFeasibility = offsetOf(0x09EB4D20);
}
constexpr uint32_t kActiveContextOffset = 0x10CE6C;
constexpr uint32_t kCandidateRevalidationModeOffset = 0x10CFA0;
constexpr uint32_t kPlayerCount = 2;
constexpr uint32_t kCandidatePositionCount = 11;

/* EU +0x49520: a0 = context, a1 = feasibility argument; r2 = allow/deny.
 * Callbacks can write arbitrary guest state. Preserve the active context
 * lifetime and the hookable lookup; do not mark this swap pure or verifiable
 * using only the two globals below. */
void swap_MatchEffectFeasibility(SwapCtx &x) {
    const uint32_t context = x.arg(0);
    GuestStack frame(x, 32);
    x.c->r[9] = x.arg(1); // native lookup preserves the query in t1
    const uint32_t row = x.callLocal(effect_fn::FindEffectProgram, context,
        x.arg(1), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
    if (!row) {
        x.ret(1);
        return;
    }

    auto &active = x.at<uint32_t>(x.addr(kActiveContextOffset));
    const uint32_t previous = active;
    const auto &program = x.at<EffectProgramEntry>(row);
    const uint32_t feasibility = program.callback(EffectCallback::CheckFeasibility);
    if (feasibility) {
        active = context;
        const uint32_t result = x.callAddr(feasibility, context, x.arg(5),
            x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
        active = previous;
        if (!result) {
            x.ret(0);
            return;
        }
        // Native SLTI is signed: negative nonzero results also enumerate.
        if (result >= 2 && result < 0x80000000u) {
            x.ret(1);
            return;
        }
    }

    x.at<uint32_t>(x.addr(kCandidateRevalidationModeOffset)) = 0;
    if (!program.callback(EffectCallback::AcceptCandidate)) {
        x.ret(1);
        return;
    }

    active = context;
    for (uint32_t player = 0; player < kPlayerCount; ++player) {
        for (uint32_t position = 0; position < kCandidatePositionCount; ++position) {
            // Reload the callback each time; a callback may change the row.
            // These are native candidate coordinates, not only monster zones.
            const uint32_t callback = program.callback(EffectCallback::AcceptCandidate);
            if (x.callAddr(callback, context, player, position, x.arg(3),
                x.arg(4), x.arg(5), x.arg(6), x.arg(7))) {
                active = previous;
                x.ret(1);
                return;
            }
        }
    }
    active = previous;
    x.ret(0);
}
SwapReg reg_MatchEffectFeasibility({"libduel_eng.MatchEffectFeasibility", MODULE,
    fn::MatchEffectFeasibility, swap_MatchEffectFeasibility});
} // namespace

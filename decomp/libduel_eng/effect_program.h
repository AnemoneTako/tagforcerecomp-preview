/* Shared layout of the EU native effect program registry.
 * These rows describe static callback programs, not live effect-list nodes. */
#pragma once
#include "duel_data.h"
#include <stddef.h>

namespace duel_eng {

namespace effect_fn {
constexpr uint32_t FindEffectProgram = offsetOf(0x09EB4574);
constexpr uint32_t AdvanceDuelRandomState = offsetOf(0x09EB3084);
}

enum class EffectCallback : uint32_t {
    Resolve, AcceptCandidate, CheckFeasibility, PrepareCost, SelectOperands
};

struct EffectProgramEntry {
    uint32_t cardId;
    uint32_t callbacks[5]; // guest addresses, never host function pointers
    uint32_t callback(EffectCallback slot) const {
        return callbacks[static_cast<uint32_t>(slot)];
    }
};
static_assert(sizeof(EffectProgramEntry) == 24, "effect program registry layout");
static_assert(offsetof(EffectProgramEntry, callbacks) == 4, "effect callback offset");

/* The lookup must traverse the native entry point: mods can hook it.
 * Do not substitute a direct search of the four vanilla tables. */
inline uint32_t lookupEffectCallback(SwapCtx &x, uint32_t context, EffectCallback slot) {
    const uint32_t row = x.callLocal(effect_fn::FindEffectProgram, context,
        x.arg(1), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
    return row ? x.at<EffectProgramEntry>(row).callback(slot) : 0;
}

} // namespace duel_eng

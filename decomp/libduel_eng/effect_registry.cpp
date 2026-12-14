/* libduel_eng: native card-effect program registry, derived from the EU ULES-00600 PRX.
 * This is the static callback registry, not the 8-byte live effect-list nodes in duel_data.h. */
#include "duel_data.h"
#include <stddef.h>

namespace {
using namespace duel_eng;
constexpr const char *kModule = "libduel_eng";

namespace fn {
constexpr uint32_t FindEffectProgram = offsetOf(0x09EB4574);
}

enum class EffectGroup : uint32_t { Group0, Group1, Group2, Group3 };

/* The lookup only consumes the first four bytes of the 24-byte activation context. */
struct EffectLookupKey {
    uint16_t cardId;
    uint16_t sourceEvent;
};
static_assert(sizeof(EffectLookupKey) == 4, "effect lookup key layout");

/* A registry row holds a full 32-bit card ID and five guest callback addresses.
 * Their detailed ABI is intentionally not assumed by these lookup functions. */
struct EffectProgramEntry {
    uint32_t cardId;
    uint32_t callbacks[5];
};
static_assert(sizeof(EffectProgramEntry) == 24, "effect program registry layout");

struct EffectProgramTable {
    uint32_t offset;
    uint32_t count;
};

constexpr EffectProgramTable kGroup0{0x100644, 765};
constexpr EffectProgramTable kGroup1{0x104DFC, 455};
constexpr EffectProgramTable kGroup2{0x1078A4, 176};
constexpr EffectProgramTable kGroup3{0x108924, 214};
constexpr uint32_t kEventShift = 6;
constexpr uint32_t kEventMask = 0x3F;
constexpr uint32_t kGroupShift = 12;
constexpr uint32_t kGroupMask = 3;
constexpr uint32_t kGroup2UsesGroup0Event = 0x23;

EffectProgramTable tableFor(EffectLookupKey key) {
    const auto group = static_cast<EffectGroup>((key.sourceEvent >> kGroupShift) & kGroupMask);
    switch (group) {
    case EffectGroup::Group0: return kGroup0;
    case EffectGroup::Group1: return kGroup1;
    case EffectGroup::Group2:
        return ((key.sourceEvent >> kEventShift) & kEventMask) == kGroup2UsesGroup0Event
            ? kGroup0 : kGroup2;
    case EffectGroup::Group3: return kGroup3;
    }
    return kGroup0; // the two-bit group always selects one of the four cases
}

/* The original narrows an inclusive interval to its first candidate, then
 * checks equality. Return the guest row address, not a host pointer. */
uint32_t findEffectProgram(SwapCtx &x, EffectLookupKey key) {
    const auto table = tableFor(key);
    const uint32_t start = x.addr(table.offset);
    uint32_t first = 0;
    uint32_t last = table.count - 1;
    while (first < last) {
        const uint32_t middle = first + (last - first) / 2;
        const auto &entry = x.at<EffectProgramEntry>(start + middle * sizeof(EffectProgramEntry));
        if (entry.cardId < key.cardId)
            first = middle + 1;
        else
            last = middle;
    }
    const uint32_t result = start + first * sizeof(EffectProgramEntry);
    return x.at<EffectProgramEntry>(result).cardId == key.cardId ? result : 0;
}

/* EU +0x48D74. a0 points to the activation context; r2 returns a guest
 * row address or zero. Read-only. The effect group is part of the key.
 * See docs/tf1effects/ENGINE_MAP.md for callback roles and the hook boundary.
 */
void swap_FindEffectProgram(SwapCtx &x) {
    const auto key = x.at<EffectLookupKey>(x.arg(0));
    x.ret(findEffectProgram(x, key));
}
SwapReg reg_FindEffectProgram({"libduel_eng.FindEffectProgram", kModule,
    fn::FindEffectProgram, swap_FindEffectProgram, true});
}

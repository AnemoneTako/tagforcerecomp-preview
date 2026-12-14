/* Shared EU candidate registry and list layout; all addresses are guest offsets. */
#pragma once
#include "duel_data.h"
#include <stddef.h>

namespace duel_eng {

namespace candidate_lookup_fn {
constexpr uint32_t FindCandidateEnumeratorIndex = offsetOf(0x09F24358);
}

constexpr uint32_t kCandidateEnumeratorOffset = 0x10B018;
constexpr uint32_t kCandidateEnumeratorLastIndex = 364; // includes terminal row
constexpr uint32_t kCandidateCountOffset = 0x10D8E8;
constexpr uint32_t kCandidateDescriptorsOffset = 0x10D8EC;
constexpr uint32_t kCandidateMetadataOffset = 0x10E0EC;
constexpr uint32_t kCandidateSaturationIndex = 511;

struct CandidateEnumeratorEntry {
    uint32_t cardId;
    uint32_t callback; // guest address
};
static_assert(sizeof(CandidateEnumeratorEntry) == 8, "candidate enumerator layout");
static_assert(offsetof(CandidateEnumeratorEntry, callback) == 4, "candidate callback offset");

inline uint32_t &candidateCount(SwapCtx &x) {
    return x.at<uint32_t>(x.addr(kCandidateCountOffset));
}

} // namespace duel_eng

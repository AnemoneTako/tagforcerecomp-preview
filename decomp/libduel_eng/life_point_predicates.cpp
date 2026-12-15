#include "player_gates.h"

namespace {
using namespace duel_eng::player_gates;
constexpr const char *MODULE = "libduel_eng";

struct PayloadHalves {
    uint8_t unknown00[20];
    uint16_t low, high;
};
static_assert(offsetof(PayloadHalves, low) == 20 && offsetof(PayloadHalves, high) == 22);
static_assert(sizeof(PayloadHalves) == sizeof(duel_eng::EffectContext));
static_assert(offsetof(PlayerRecordPrefix, lifePoints) == 0);

// Retain the final player index multiplication in HI/LO for these leaf callbacks.
uint32_t playerOffset(SwapCtx &x, uint32_t player) {
    x.c->hi = 0;
    x.c->lo = player * kStride;
    return x.c->lo;
}

// EU B730. Read the low half only when the high half falls short of opposing LP.
void highReachesOpponentOrLowCoversHigh(SwapCtx &x) {
    const auto source = x.arg(0);
    const auto &payload = x.at<PayloadHalves>(source);
    const auto high = payload.high;
    const auto opponent = 1u - owner(x, source);
    const bool below = high < signedValue(record(x, opponent).lifePoints);
    x.c->r[3] = below;
    x.c->r[4] = playerOffset(x, opponent);
    x.c->r[5] = high;
    x.c->r[6] = source + offsetof(PayloadHalves, low);
    x.ret(!below || payload.low >= high);
}

// EU B828. The low half is unsigned even when its top bit is set.
void lowReachesOwnerOr1500(SwapCtx &x) {
    constexpr int threshold = 1500;
    const auto low = x.at<PayloadHalves>(x.arg(0)).low;
    const auto player = owner(x, x.arg(0));
    x.c->r[3] = playerOffset(x, player);
    x.c->r[4] = player;
    x.c->r[5] = low;
    x.ret(low >= signedValue(record(x, player).lifePoints) || low >= threshold);
}

// EU 15DB0. Equality with the adjusted owner LP fails.
void opponentBelowOwnerPlus500(SwapCtx &x) {
    constexpr uint32_t margin = 500;
    const auto player = owner(x, x.arg(0));
    // Addition wraps before the signed comparison in the return delay slot.
    const auto limit = record(x, player).lifePoints + margin;
    const auto other = record(x, 1u - player).lifePoints;
    x.c->r[3] = limit;
    x.c->r[4] = x.addr(kPlayerRecords);
    x.c->r[5] = (1u - player) * kStride;
    playerOffset(x, player);
    x.ret(signedValue(other) < signedValue(limit));
}

// EU 1694C. The early success path leaves the owner record unread.
void opponentAtMost500OrOwnerAbove1500(SwapCtx &x) {
    constexpr int opponentLimit = 500, ownerLimit = 1500;
    const auto player = owner(x, x.arg(0));
    const auto other = record(x, 1u - player).lifePoints;
    const bool lowOpponent = signedValue(other) <= opponentLimit;
    x.c->r[1] = lowOpponent;
    x.c->r[3] = other;
    x.c->r[4] = x.addr(kPlayerRecords);
    x.c->r[5] = kStride;
    x.c->r[6] = player;
    playerOffset(x, lowOpponent ? 1u - player : player);
    x.ret(lowOpponent || signedValue(record(x, player).lifePoints) > ownerLimit);
}

SwapReg highGate({"libduel_eng.PayloadHighReachesOpponentOrLowCoversHigh", MODULE, 0xB730, highReachesOpponentOrLowCoversHigh, true});
SwapReg lowGate({"libduel_eng.PayloadLowReachesOwnerOr1500", MODULE, 0xB828, lowReachesOwnerOr1500, true});
SwapReg gapGate({"libduel_eng.OpponentBelowOwnerPlus500", MODULE, 0x15DB0, opponentBelowOwnerPlus500, true});
SwapReg limitsGate({"libduel_eng.OpponentAtMost500OrOwnerAbove1500", MODULE, 0x1694C, opponentAtMost500OrOwnerAbove1500, true});
} // namespace

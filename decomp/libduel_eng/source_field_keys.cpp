/* EU source-coordinate callbacks. Source identity is a nine-bit physical
 * key, independently of the card ID. See SOURCE_FIELD_KEYS.md. */
#include "card_descriptor.h"
#include "next_callbacks.h"

namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
constexpr uint32_t kFieldRecordOffset = kFieldCardSlots - kDuelPlayerRecords;

struct SourceCoordinate {
    uint32_t key, sourceByte, playerOffset, zoneOffset, player;
    SourceCoordinate(SwapCtx &x)
        : key(ctx::serial(x, x.arg(0))), sourceByte(ctx::source(x, x.arg(0))),
          playerOffset((sourceByte & 1u) * kPlayerRecordStride),
          zoneOffset(((sourceByte >> 1) & 31u) * kFieldCardSlotStride),
          player(descriptorPlayerRecord(x, sourceByte)) {
        x.c->hi = 0;
        x.c->lo = playerOffset;
    }
    uint32_t slot() const { return player + kFieldRecordOffset + zoneOffset; }
};

// Both native entrypoints retain the same scratch registers. The preparation
// callback signals rejection with -1, while feasibility returns a boolean.
template<bool Preparation>
void validateSourceField(SwapCtx &x) {
    const SourceCoordinate source(x);
    const auto candidateKey = descriptorPhysicalKey(x, source.slot());
    x.c->r[3] = candidateKey & 1u;
    x.c->r[4] = source.key;
    x.c->r[5] = source.playerOffset;
    x.c->r[6] = source.zoneOffset;
    const uint32_t failure = Preparation ? UINT32_MAX : 0u;
    if (source.key != candidateKey) return x.ret(failure);
    x.ret(x.at<uint16_t>(source.slot() + kSlotFaceUp) ? 1u : failure);
}

void sourceFieldKeyMatches(SwapCtx &x) {
    const SourceCoordinate source(x);
    const auto candidateKey = descriptorPhysicalKey(x, source.slot());
    x.c->r[3] = candidateKey;
    x.c->r[4] = candidateKey & 1u;
    x.c->r[5] = source.player;
    x.c->r[6] = source.sourceByte;
    x.ret(source.key == candidateKey);
}
// Feasibility callbacks keep scratch registers observable to native callers.
void otherTurnBattleEvent14(SwapCtx &x) {
    if (x.arg(1)) return x.ret(0);
    x.c->r[3] = ctx::source(x, x.arg(0));
    const auto turn = ctx::word(x, ctx::kTurnPlayer);
    x.c->r[5] = x.c->r[3] & 1u;
    if (x.c->r[5] == turn) return x.ret(0);
    x.c->r[3] = ctx::word(x, ctx::kPhase);
    if (x.c->r[3] != 3) return x.ret(0);
    x.c->r[3] = ctx::event(x, x.arg(0));
    if (x.c->r[3] != 14) return x.ret(0);
    x.ret(((ctx::payload22(x, x.arg(0)) >> 5) & 1u) == x.c->r[5]);
}
void event11PayloadFlags(SwapCtx &x) {
    x.c->r[3] = ctx::event(x, x.arg(0));
    if (x.c->r[3] != 11) return x.ret(0);
    const auto owner = ctx::owner(x, x.arg(0));
    const auto payload = ctx::payload21(x, x.arg(0));
    x.c->r[3] = owner;
    x.c->r[5] = payload;
    x.c->r[4] = (payload >> 1) & 1u;
    x.ret(x.c->r[4] == 1u - owner && (payload & 128u) && (payload & 64u));
}
void selectedPlayerCount(SwapCtx &x) {
    const auto source = x.arg(0);
    const auto id = ctx::card(x, source);
    const auto threshold = id == 4844 ? 2u : id == 4812 ? 3u : 1u;
    const auto high = ctx::sourceHigh(x, source);
    const auto low = ctx::source(x, source);
    const auto owner = low & 1u;
    const auto offset = ((owner ^ ((high >> 6) & 1u)) & 1u) * kPlayerRecordStride;
    x.c->r[3] = offset;
    x.c->r[4] = owner;
    x.c->r[5] = low;
    x.c->r[6] = threshold;
    x.c->hi = 0;
    x.c->lo = offset;
    constexpr uint32_t countOffset = 0x10E4FC;
    x.ret(ctx::word(x, countOffset + offset) >= threshold);
}
void event15Or16PayloadOwner(SwapCtx &x) {
    x.c->r[3] = ctx::event(x, x.arg(0));
    if (x.c->r[3] != 15 && x.c->r[3] != 16) return x.ret(0);
    const auto event = x.c->r[3];
    const auto payload = ctx::payload22(x, x.arg(0));
    x.c->r[3] = event == 15 ? (payload >> 5) & 1u : payload & 1u;
    x.ret(x.c->r[3] == ctx::owner(x, x.arg(0)));
}
void otherTurnStandbyCount(SwapCtx &x) {
    x.c->r[5] = 1;
    if (ctx::word(x, ctx::kPhase) != 1) return x.ret(0);
    x.c->r[3] = ctx::owner(x, x.arg(0));
    const auto turn = ctx::word(x, ctx::kTurnPlayer);
    if (x.c->r[3] == turn) return x.ret(0);
    const auto offset = (1u - x.c->r[3]) * kPlayerRecordStride;
    x.c->r[3] = offset;
    x.c->hi = 0;
    x.c->lo = offset;
    constexpr uint32_t countOffset = 0x10E4F8;
    x.ret(ctx::word(x, countOffset + offset) != 0);
}
void main1SourceFlagClear(SwapCtx &x) {
    x.c->r[3] = ctx::word(x, ctx::kPhase);
    if (x.c->r[3] != 2) return x.ret(0);
    x.c->r[4] = ctx::owner(x, x.arg(0));
    const auto offset = x.c->r[4] * kPlayerRecordStride;
    x.c->r[3] = offset;
    x.c->hi = 0;
    x.c->lo = offset;
    constexpr uint32_t flagsOffset = 0x10E608;
    x.ret((ctx::word(x, flagsOffset + offset) & (1u << 20)) == 0);
}
void hasFaceUpSlotWithOtherParity(SwapCtx &x) {
    const auto context = x.arg(0);
    const auto table = descriptorPlayerRecord(x, 0);
    x.c->r[5] = table;
    x.c->r[6] = kPlayerRecordStride;
    for (uint32_t zone = 0; zone < 5; ++zone) {
        const auto owner = ctx::owner(x, context);
        const auto offset = owner * kPlayerRecordStride;
        const auto record = table + offset + zone * kFieldCardSlotStride;
        x.c->r[1] = 1;
        x.c->r[7] = owner;
        x.c->r[3] = record;
        x.c->r[8] = zone;
        x.c->hi = 0;
        x.c->lo = offset;
        const auto slot = record + kFieldRecordOffset;
        if (descriptorCardId(x, slot) && x.at<uint16_t>(slot + kSlotFaceUp) &&
            (descriptorPhysicalKey(x, slot) & 1u) != owner) return x.ret(1);
    }
    x.c->r[1] = 0;
    x.c->r[8] = 5;
    x.ret(0);
}
SwapReg battle({"libduel_eng.OtherTurnBattleEvent14", "libduel_eng", 0x67AC0, otherTurnBattleEvent14, true});
SwapReg flags({"libduel_eng.Event11PayloadFlags", "libduel_eng", 0x68CCC, event11PayloadFlags, true});
SwapReg count({"libduel_eng.SelectedPlayerCountThreshold", "libduel_eng", 0x68F54, selectedPlayerCount, true});
SwapReg payload({"libduel_eng.Event15Or16PayloadOwner", "libduel_eng", 0x6A8C0, event15Or16PayloadOwner, true});
SwapReg standby({"libduel_eng.OtherTurnStandbyCount", "libduel_eng", 0x6AD08, otherTurnStandbyCount, true});
SwapReg main1({"libduel_eng.Main1SourceFlagClear", "libduel_eng", 0x6BAEC, main1SourceFlagClear, true});
SwapReg parity({"libduel_eng.HasFaceUpSlotWithOtherParity", "libduel_eng", 0x6C32C, hasFaceUpSlotWithOtherParity, true});
SwapReg prepare({"libduel_eng.PrepareSourceFieldFaceUp", "libduel_eng", 0x5CC44, validateSourceField<true>, true});
SwapReg feasible({"libduel_eng.IsSourceFieldFaceUpValid", "libduel_eng", 0x687F0, validateSourceField<false>, true});
SwapReg identity({"libduel_eng.SourceFieldPhysicalKeyMatches", "libduel_eng", 0x6B528, sourceFieldKeyMatches, true});
}

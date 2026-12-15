/* EU early registry leaves. Contracts and residual registers are documented
 * individually in EARLY_CONTEXT_PREDICATES.md. */
#include "card_descriptor.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
constexpr uint32_t kSelectedPlayerA = 0x10C5A0;
constexpr uint32_t kSelectedPlayerB = 0x10C5A4;
constexpr uint32_t kSelectedZoneA = 0x10C5BC;
constexpr uint32_t kSelectedZoneB = 0x10C5C0;
constexpr uint32_t kSelectedState = 0x10C5A8;
constexpr uint32_t kCountA = 0x10E4FC;
constexpr uint32_t kCountB = 0x10E4F8;
constexpr uint32_t kCountC = 0x10E500;
constexpr uint32_t kOperandFlag = 0x110444;
constexpr uint32_t kLastFieldIdOffset = 248;
uint32_t playerStride(SwapCtx &x, uint32_t player) {
  const auto offset = (player & 1u) * kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = offset;
  return offset;
}
void selectedDefenseHalfwordsClear(SwapCtx &x) {
  const auto playerB = ctx::word(x, kSelectedPlayerB);
  x.c->r[7] = playerB;
  const auto playerA = ctx::word(x, kSelectedPlayerA);
  if (playerA == playerB)
    return x.ret(0);
  x.c->r[6] = kPlayerRecordStride;
  const auto offsetA = playerStride(x, playerA);
  const auto halfwords = x.addr(0x10E522);
  x.c->r[5] = halfwords;
  x.c->r[4] = halfwords + offsetA;
  x.c->r[3] = ctx::word(x, kSelectedZoneA);
  if (x.at<uint16_t>(x.c->r[4] + x.c->r[3] * kFieldCardSlotStride))
    return x.ret(0);
  const auto offsetB = playerStride(x, playerB);
  x.c->r[3] = ctx::word(x, kSelectedZoneB);
  x.c->r[4] = halfwords + offsetB;
  x.ret(x.at<uint16_t>(x.c->r[4] + x.c->r[3] * kFieldCardSlotStride) == 0);
}
void endPhaseOtherFieldStateBit20(SwapCtx &x) {
  x.c->r[8] = 5;
  if (ctx::word(x, ctx::kPhase) != 5)
    return x.ret(0);
  const auto context = x.arg(0);
  const auto table = descriptorPlayerRecord(x, 0);
  x.c->r[6] = table;
  x.c->r[7] = kPlayerRecordStride;
  for (uint32_t zone = 5; zone < 11; ++zone) {
    const auto offset = playerStride(x, 1u - ctx::owner(x, context));
    const auto record = table + offset + zone * kFieldCardSlotStride;
    x.c->r[1] = 1;
    x.c->r[5] = record;
    x.c->r[8] = zone;
    x.c->r[3] =
        descriptorCardId(x, record + (kFieldCardSlots - kDuelPlayerRecords));
    if (x.c->r[3]) {
      x.c->r[3] = (x.at<uint32_t>(record + 64) >> 20) & 1u;
      if (x.c->r[3])
        return x.ret(1);
    }
  }
  x.c->r[1] = 0;
  x.c->r[8] = 11;
  x.ret(0);
}
void sourceCountExceedsOtherAtLeastThree(SwapCtx &x) {
  const auto owner = ctx::owner(x, x.arg(0));
  const auto otherOffset = playerStride(x, 1u - owner);
  x.c->r[5] = kPlayerRecordStride;
  x.c->r[4] = ctx::word(x, kCountC + otherOffset);
  const auto ownOffset = playerStride(x, owner);
  x.c->r[3] = ownOffset;
  const auto count = ctx::word(x, kCountA + ownOffset);
  x.ret(x.c->r[4] < count && static_cast<int32_t>(x.c->r[4]) >= 3);
}
void otherTurnEvent18Or19State(SwapCtx &x) {
  x.c->r[3] = ctx::word(x, ctx::kTurnPlayer);
  if (x.c->r[3] == ctx::owner(x, x.arg(0)))
    return x.ret(0);
  const auto eventDelta = ctx::event(x, x.arg(0)) - 18u;
  x.c->r[1] = eventDelta < 2;
  x.ret(x.c->r[1] ? ctx::word(x, kSelectedState)
                  : ctx::word(x, ctx::kPhase) == 5);
}
void operandCardWhitelist(SwapCtx &x) {
  const auto id = x.at<uint16_t>(x.arg(1));
  x.c->r[3] = id;
  switch (id) {
  case 0x1A7E:
  case 0x1A7F:
  case 0x1921:
  case 0x1920:
  case 0x1A5C:
  case 0x149C:
  case 0x18FE:
  case 0x1303:
  case 0x12E5:
    return x.ret(1);
  default:
    return x.ret(0);
  }
}
void operandIdOrOtherCount(SwapCtx &x) {
  const auto operand = x.arg(1);
  if (!operand)
    return x.ret(0);
  const auto id = x.at<uint16_t>(operand);
  x.c->r[3] = id;
  if (id == 0x12D5)
    return x.ret(1);
  if (id != 0x1325)
    return x.ret(0);
  x.c->r[4] = ctx::owner(x, x.arg(0));
  const auto offset = playerStride(x, 1u - x.c->r[4]);
  x.c->r[3] = offset;
  x.ret(ctx::word(x, kCountB + offset) >= 4);
}
void otherMonsterOperandFlag0(SwapCtx &x) {
  const auto operand = x.arg(1);
  if (!operand)
    return x.ret(0);
  const auto source = ctx::source(x, operand);
  x.c->r[5] = source;
  x.c->r[3] = source & 1u;
  if (x.c->r[3] == ctx::owner(x, x.arg(0)))
    return x.ret(0);
  const auto zone = (source >> 1) & 31u;
  x.c->r[1] = zone < 5;
  x.ret(x.c->r[1] ? ctx::word(x, kOperandFlag) & 1u : 0);
}
void sourceRecordEmptyOr4340(SwapCtx &x) {
  const auto offset = playerStride(x, ctx::owner(x, x.arg(0)));
  x.c->r[4] = offset;
  x.c->r[3] = x.at<uint16_t>(descriptorPlayerRecord(x, 0) + offset +
                             kLastFieldIdOffset) &
              kDescriptorIdMask;
  x.ret(x.c->r[3] == 4340 || x.c->r[3] == 0);
}
void source5982LifeAtLeastDoubleOther(SwapCtx &x) {
  const auto owner = ctx::owner(x, x.arg(0));
  const auto table = descriptorPlayerRecord(x, 0);
  const auto offset = playerStride(x, owner);
  x.c->r[5] = table;
  x.c->r[6] = kPlayerRecordStride;
  x.c->r[7] = owner;
  x.c->r[4] = table + offset;
  x.c->r[3] =
      x.at<uint16_t>(x.c->r[4] + kLastFieldIdOffset) & kDescriptorIdMask;
  if (x.c->r[3] != 5982)
    return x.ret(0);
  const auto otherOffset = playerStride(x, 1u - owner);
  const auto ownLife = x.at<uint32_t>(x.c->r[4]);
  const auto doubledOther = x.at<uint32_t>(table + otherOffset) << 1;
  x.c->r[3] = doubledOther;
  x.ret(static_cast<int32_t>(ownLife) >= static_cast<int32_t>(doubledOther));
}
SwapReg a({"libduel_eng.SelectedDefenseHalfwordsClear", "libduel_eng", 0xB78C,
           selectedDefenseHalfwordsClear, true});
SwapReg b({"libduel_eng.EndPhaseOtherFieldStateBit20", "libduel_eng", 0xC0C0,
           endPhaseOtherFieldStateBit20, true});
SwapReg c({"libduel_eng.SourceCountExceedsOtherAtLeastThree", "libduel_eng",
           0xCF90, sourceCountExceedsOtherAtLeastThree, true});
SwapReg d({"libduel_eng.OtherTurnEvent18Or19State", "libduel_eng", 0xD6F8,
           otherTurnEvent18Or19State, true});
SwapReg e({"libduel_eng.OperandCardWhitelist", "libduel_eng", 0xF780,
           operandCardWhitelist, true});
SwapReg f({"libduel_eng.OperandIdOrOtherCount", "libduel_eng", 0x10388,
           operandIdOrOtherCount, true});
SwapReg g({"libduel_eng.OtherMonsterOperandFlag0", "libduel_eng", 0x10A88,
           otherMonsterOperandFlag0, true});
SwapReg h({"libduel_eng.SourceRecordEmptyOr4340", "libduel_eng", 0x17298,
           sourceRecordEmptyOr4340, true});
SwapReg i({"libduel_eng.Source5982LifeAtLeastDoubleOther", "libduel_eng",
           0x1AFFC, source5982LifeAtLeastDoubleOther, true});
} // namespace

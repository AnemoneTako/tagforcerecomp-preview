/* EU event/payload leaves and the byte-coded owner scan. */
#include "card_descriptor.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace leaf_fn {
constexpr uint32_t OwnerScan = offsetOf(0x09E780D0);
constexpr uint32_t OccupiedSelected = offsetOf(0x09ED718C);
constexpr uint32_t SelectedFaceUp = offsetOf(0x09EDF108);
constexpr uint32_t SelectedDefense = offsetOf(0x09EE0A8C);
constexpr uint32_t Payload = offsetOf(0x09EE1314);
} // namespace leaf_fn
constexpr uint32_t kSelectedA = 0x10C5A0, kSelectedB = 0x10C5A4,
                   kSelectedState = 0x10C5A8, kSelectedZone = 0x10C5C0;
constexpr uint32_t kScanCount = 0x10CFB0, kScanCodes = 1496,
                   kScanRecords = 1528;
struct ScanCode {
  uint8_t value;
};
struct ScanRecord {
  uint8_t unknown00, ownerFlags, sourceLow, unknown03;
};
static_assert(sizeof(ScanRecord) == 4 && offsetof(ScanRecord, sourceLow) == 2);
uint32_t slotAddress(SwapCtx &x, uint32_t player, uint32_t zone) {
  return descriptorPlayerRecord(x, player) +
         (kFieldCardSlots - kDuelPlayerRecords) + zone * kFieldCardSlotStride;
}
void noMatchingOwnerEventRecord(SwapCtx &x) {
  const auto context = x.arg(0), count = ctx::word(x, kScanCount);
  const auto pool = x.moved(kChainRecords, kModuleBase);
  x.c->r[7] = 6;
  x.c->r[8] = 7;
  x.c->r[9] = 8;
  x.c->r[10] = 31;
  x.c->r[11] = 32;
  x.c->r[12] = 33;
  x.c->r[13] = pool;
  x.c->r[14] = count;
  for (uint32_t index = 0; index < count; ++index) {
    const auto code = x.at<ScanCode>(pool + kScanCodes + index).value;
    if (code != 6 && code != 7 && code != 8 && code != 31 && code != 32 &&
        code != 33)
      continue;
    const auto &record =
        x.at<ScanRecord>(pool + kScanRecords + index * sizeof(ScanRecord));
    x.c->r[5] = (record.ownerFlags >> 1) & 1u;
    x.c->r[6] = ctx::owner(x, context);
    x.c->r[3] = x.c->r[5] ^ (record.sourceLow & 1u);
    if (x.c->r[3] == x.c->r[6])
      return x.ret(0);
  }
  x.c->r[3] = 0;
  x.ret(1);
}
void event18Or19OccupiedSelectedSlot(SwapCtx &x) {
  const auto context = x.arg(0), operand = x.arg(1);
  if (operand) {
    x.c->r[3] = x.at<ctx::SourceHeader>(operand).cardId;
    if (x.c->r[3] == ctx::card(x, context))
      return x.ret(0);
  }
  x.c->r[1] = (ctx::event(x, context) - 18u) < 2;
  if (!x.c->r[1])
    return x.ret(0);
  x.c->r[7] = ctx::word(x, kSelectedB);
  const auto owner = ctx::owner(x, context);
  x.c->r[6] = ctx::word(x, kSelectedZone);
  x.c->r[5] = owner;
  x.c->r[4] = ctx::word(x, kSelectedA);
  x.c->r[3] = 1u - owner;
  if (x.c->r[4] != x.c->r[3] || x.c->r[7] != owner)
    return x.ret(0);
  x.c->r[1] = static_cast<int32_t>(x.c->r[6]) < 5;
  if (!x.c->r[1])
    return x.ret(0);
  const auto offset = (x.c->r[7] & 1) * kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = offset;
  x.c->r[5] = offset;
  x.c->r[4] = descriptorPlayerRecord(x, x.c->r[7]);
  x.c->r[3] = descriptorCardId(x, slotAddress(x, x.c->r[7], x.c->r[6]));
  x.ret(x.c->r[3] != 0);
}
void event13Or20SelectedFaceUp(SwapCtx &x) {
  const auto context = x.arg(0);
  x.c->r[3] = ctx::event(x, context);
  if (x.c->r[3] != 13 && x.c->r[3] != 20)
    return x.ret(0);
  if (ctx::word(x, kSelectedState))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  if (ctx::word(x, kSelectedA) == x.c->r[3])
    return x.ret(0);
  if (ctx::word(x, kSelectedB) != x.c->r[3])
    return x.ret(0);
  const auto owner = x.c->r[3], zone = ctx::word(x, kSelectedZone);
  x.c->hi = 0;
  x.c->lo = owner * kPlayerRecordStride;
  x.c->r[3] = x.c->lo;
  x.c->r[4] = zone * kFieldCardSlotStride;
  const auto slot = slotAddress(x, owner, zone);
  x.ret(descriptorCardId(x, slot) && x.at<FieldCardSlot>(slot).unknown08);
}
void event18SelectedFaceUpDefense(SwapCtx &x) {
  const auto context = x.arg(0);
  x.c->r[3] = ctx::event(x, context);
  if (x.c->r[3] != 18 || !x.at<EffectContext>(context).payload)
    return x.ret(0);
  x.c->r[4] = ctx::owner(x, context);
  x.c->r[3] = ctx::word(x, kSelectedA);
  if (x.c->r[3] != 1u - x.c->r[4])
    return x.ret(0);
  x.c->r[3] = ctx::word(x, kSelectedB);
  if (x.c->r[3] != x.c->r[4] || ctx::word(x, kSelectedState))
    return x.ret(0);
  const auto owner = x.c->r[3], zone = ctx::word(x, kSelectedZone);
  x.c->hi = 0;
  x.c->lo = (owner & 1) * kPlayerRecordStride;
  x.c->r[3] = x.c->lo;
  x.c->r[4] = zone * kFieldCardSlotStride;
  const auto &slot = x.at<FieldCardSlot>(slotAddress(x, owner, zone));
  x.ret(slot.unknown08 && slot.unknown06);
}
void event22Or27PayloadFlags(SwapCtx &x) {
  const auto context = x.arg(0);
  x.c->r[3] = ctx::event(x, context);
  if (x.c->r[3] != 22 && x.c->r[3] != 27)
    return x.ret(0);
  x.c->r[5] = ctx::payload21(x, context);
  x.c->r[3] = (x.c->r[5] >> 1) & 1u;
  x.c->r[6] = context + 20;
  if (x.c->r[3] != ctx::owner(x, context))
    return x.ret(0);
  const auto zone = (x.c->r[5] >> 2) & 15u;
  x.c->r[1] = zone < 5;
  if (!x.c->r[1])
    return x.ret(0);
  x.c->r[3] = ctx::payload22(x, context);
  if ((x.c->r[3] & 128u) || !(x.c->r[3] & 2u) || !(x.c->r[5] & 128u))
    return x.ret(0);
  x.c->r[3] = (x.c->r[3] >> 3) & 15u;
  x.ret(x.c->r[3] == 14);
}
SwapReg a({"libduel_eng.NoMatchingOwnerEventRecord", "libduel_eng",
           leaf_fn::OwnerScan, noMatchingOwnerEventRecord, true});
SwapReg b({"libduel_eng.Event18Or19OccupiedSelectedSlot", "libduel_eng",
           leaf_fn::OccupiedSelected, event18Or19OccupiedSelectedSlot, true});
SwapReg c({"libduel_eng.Event13Or20SelectedFaceUp", "libduel_eng",
           leaf_fn::SelectedFaceUp, event13Or20SelectedFaceUp, true});
SwapReg d({"libduel_eng.Event18SelectedFaceUpDefense", "libduel_eng",
           leaf_fn::SelectedDefense, event18SelectedFaceUpDefense, true});
SwapReg e({"libduel_eng.Event22Or27PayloadFlags", "libduel_eng",
           leaf_fn::Payload, event22Or27PayloadFlags, true});
} // namespace

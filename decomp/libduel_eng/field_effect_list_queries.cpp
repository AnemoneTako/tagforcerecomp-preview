/* EU field effect-list queries and the card-ID table's bit-15 predicate.
 * Entries and list heads reuse the existing guest layouts. */
#include "card_descriptor.h"
namespace {
using namespace duel_eng;
namespace query_fn {
constexpr uint32_t CountOccupiedSources = offsetOf(0x09F457C8);
constexpr uint32_t FindSourceKind = offsetOf(0x09F459DC);
constexpr uint32_t FindEffectIndex = offsetOf(0x09F46678);
constexpr uint32_t HasListFlag15 = offsetOf(0x09F4A8FC);
} // namespace query_fn
constexpr uint16_t kCardListFlag15 = 0x8000;
constexpr uint32_t kFieldRecordOffset = kFieldCardSlots - kDuelPlayerRecords;
constexpr uint32_t kFieldHeadOffset =
    kFieldRecordOffset + offsetof(FieldCardSlot, effectListHead);
constexpr uint32_t kCardListLimit = 512;
static_assert(offsetof(FieldCardSlot, effectListHead) == 10);
static_assert(offsetof(CardEffectEntry, kindAndFlags) == 2 &&
              offsetof(CardEffectEntry, next) == 6);
struct CardIdListEntry {
  uint16_t cardIdAndFlags, unknown02;
};
static_assert(sizeof(CardIdListEntry) == 4);
uint32_t multiplyPlayer(SwapCtx &x, uint32_t player) {
  const auto offset = (player & 1u) * kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = offset;
  return offset;
}
uint32_t effectAddress(SwapCtx &x, uint32_t index) {
  return x.moved(kCardEffectEntries, kModuleBase) +
         index * sizeof(CardEffectEntry);
}
void countOccupiedFieldSourcesInEffectList(SwapCtx &x) {
  const auto zone = x.arg(1);
  const auto offset = multiplyPlayer(x, x.arg(0));
  const auto table = descriptorPlayerRecord(x, 0);
  const auto headBase = table + kFieldHeadOffset + offset;
  x.c->r[3] = kPlayerRecordStride;
  x.c->r[4] = headBase + zone * kFieldCardSlotStride;
  x.c->r[6] = headBase;
  x.c->r[7] = table;
  auto index =
      x.at<FieldCardSlot>(x.c->r[4] - offsetof(FieldCardSlot, effectListHead))
          .effectListHead;
  x.c->r[8] = index;
  uint32_t count = 0;
  while (index) {
    const auto address = effectAddress(x, index);
    const auto &entry = x.at<CardEffectEntry>(address);
    index = entry.next;
    x.c->r[8] = index;
    x.c->r[5] = address;
    x.c->r[4] = (entry.kindAndFlags & 15u) < 10;
    if (x.c->r[4])
      continue;
    const auto source = entry.effectCode;
    const auto sourceZone = source >> 8;
    x.c->r[6] = sourceZone;
    const auto sourceOffset = multiplyPlayer(x, source & 1u);
    x.c->r[5] = sourceZone * kFieldCardSlotStride;
    const auto sourceSlot =
        table + sourceOffset + x.c->r[5] + kFieldRecordOffset;
    x.c->r[4] = descriptorCardId(x, sourceSlot);
    if (x.c->r[4])
      ++count;
  }
  x.ret(count);
}
void findFieldSourceEntryKind(SwapCtx &x) {
  const auto player = x.arg(0), zone = x.arg(1), wantedPlayer = x.arg(2),
             wantedZone = x.arg(3);
  const auto offset = multiplyPlayer(x, player);
  const auto table = descriptorPlayerRecord(x, 0);
  const auto zoneOffset = zone * kFieldCardSlotStride;
  const auto slot = table + offset + zoneOffset + kFieldRecordOffset;
  x.c->r[3] = offset;
  x.c->r[4] = zoneOffset;
  x.c->r[5] = table;
  if (!descriptorCardId(x, slot))
    return x.ret(0);
  auto index = x.at<FieldCardSlot>(slot).effectListHead;
  x.c->r[8] = index;
  while (index) {
    const auto address = effectAddress(x, index);
    const auto &entry = x.at<CardEffectEntry>(address);
    index = entry.next;
    x.c->r[8] = index;
    x.c->r[4] = address;
    const auto kind = entry.kindAndFlags & 15u;
    x.c->r[3] = kind < 6;
    if (x.c->r[3])
      continue;
    const auto source = entry.effectCode;
    x.c->r[3] = source & 255u;
    x.c->r[4] = source >> 8;
    if (x.c->r[3] == wantedPlayer && x.c->r[4] == wantedZone)
      return x.ret(kind);
  }
  x.ret(0);
}
void findFieldEffectIndexByCodeAndValue(SwapCtx &x) {
  const auto player = x.arg(0), zone = x.arg(1), code = x.arg(2),
             value = x.arg(3);
  const auto offset = multiplyPlayer(x, player);
  const auto table = descriptorPlayerRecord(x, 0);
  const auto headBase = table + kFieldHeadOffset + offset;
  x.c->r[3] = headBase;
  x.c->r[4] = offset;
  x.c->r[5] = table;
  auto index = x.at<FieldCardSlot>(headBase + zone * kFieldCardSlotStride -
                                   offsetof(FieldCardSlot, effectListHead))
                   .effectListHead;
  while (index) {
    const auto address = effectAddress(x, index);
    const auto &entry = x.at<CardEffectEntry>(address);
    x.c->r[8] = entry.next;
    x.c->r[4] = address;
    x.c->r[3] = entry.kindAndFlags & 15u;
    x.c->r[1] = x.c->r[3] < 6;
    if (x.c->r[1]) {
      x.c->r[3] = entry.effectCode;
      if (x.c->r[3] == code) {
        x.c->r[3] = entry.value;
        if (x.c->r[3] == value)
          return x.ret(index);
      }
    }
    index = entry.next;
  }
  x.ret(0);
}
void hasCardIdWithListFlag15(SwapCtx &x) {
  const auto id = x.arg(0);
  const auto table = descriptorPlayerRecord(x, 0);
  const auto entries = x.moved(kCardIdList, kModuleBase);
  x.c->r[5] = table;
  for (uint32_t index = 1; index < kCardListLimit; ++index) {
    x.c->r[6] = index;
    x.c->r[3] = table + index * sizeof(CardIdListEntry);
    const auto packed =
        x.at<CardIdListEntry>(entries + index * sizeof(CardIdListEntry))
            .cardIdAndFlags;
    if ((packed & kDescriptorIdMask) == id && (packed & kCardListFlag15))
      return x.ret(1);
  }
  x.c->r[6] = kCardListLimit;
  x.ret(0);
}
SwapReg a({"libduel_eng.CountOccupiedFieldSourcesInEffectList", "libduel_eng",
           query_fn::CountOccupiedSources,
           countOccupiedFieldSourcesInEffectList, true});
SwapReg b({"libduel_eng.FindFieldSourceEntryKind", "libduel_eng",
           query_fn::FindSourceKind, findFieldSourceEntryKind, true});
SwapReg c({"libduel_eng.FindFieldEffectIndexByCodeAndValue", "libduel_eng",
           query_fn::FindEffectIndex, findFieldEffectIndexByCodeAndValue,
           true});
SwapReg d({"libduel_eng.HasCardIdWithListFlag15", "libduel_eng",
           query_fn::HasListFlag15, hasCardIdWithListFlag15, true});
} // namespace

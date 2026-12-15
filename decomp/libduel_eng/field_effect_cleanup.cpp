/* EU cleanup of a field slot's local entries and references from other lists.
 */
#include "card_descriptor.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace cleanup_fn {
constexpr uint32_t Cleanup = offsetOf(0x09F44F30);
constexpr uint32_t RemoveEntry = offsetOf(0x09F442E0);
constexpr uint32_t RemoveSources = offsetOf(0x09F446D4);
constexpr uint32_t EntryReturn = offsetOf(0x09F4500C);
constexpr uint32_t SourceReturn = offsetOf(0x09F4506C);
} // namespace cleanup_fn
struct CleanupSavedRegisters {
  uint32_t s[7], ra;
};
static_assert(sizeof(CleanupSavedRegisters) == 32 &&
              offsetof(CleanupSavedRegisters, ra) == 28);
class CleanupFrame {
  SwapCtx &x_;
  GuestStack frame_;

public:
  explicit CleanupFrame(SwapCtx &x) : x_(x), frame_(x, 32) {
    auto &saved = x.at<CleanupSavedRegisters>(frame_.addr());
    saved.ra = x.c->r[31];
    for (unsigned j = 0; j < 7; ++j)
      saved.s[j] = x.c->r[16 + j];
  }
  ~CleanupFrame() {
    const auto saved = x_.at<CleanupSavedRegisters>(frame_.addr());
    x_.c->r[31] = saved.ra;
    for (unsigned j = 0; j < 7; ++j)
      x_.c->r[16 + j] = saved.s[j];
  }
};
void cleanupFieldEffectReferences(SwapCtx &x) {
  const auto player = x.arg(0), zone = x.arg(1);
  CleanupFrame frame(x);
  const auto playerOffset = (player & 1u) * kPlayerRecordStride;
  const auto zoneOffset = zone * kFieldCardSlotStride;
  const auto table = descriptorPlayerRecord(x, 0);
  const auto slot = table + playerOffset + zoneOffset +
                    (kFieldCardSlots - kDuelPlayerRecords);
  x.c->r[20] = zone;
  x.c->r[21] = player;
  x.c->r[19] = zoneOffset;
  x.c->r[18] = playerOffset;
  x.c->r[17] = slot;
  x.c->hi = 0;
  x.c->lo = playerOffset;
  x.c->r[4] = player & 1u;
  x.c->r[3] = descriptorCardId(x, slot);
  if (!x.c->r[3])
    return;
  auto index = x.at<FieldCardSlot>(slot).effectListHead;
  x.c->r[4] = index;
  while (index) {
    const auto &entry =
        x.at<CardEffectEntry>(x.moved(kCardEffectEntries, kModuleBase) +
                              index * uint32_t(sizeof(CardEffectEntry)));
    const auto next = entry.next, kind = uint16_t(entry.kindAndFlags & 15u);
    x.c->r[16] = next;
    x.c->r[3] = kind;
    x.c->r[2] = kind == 2 ? 2 : kind == 3 ? 3 : kind == 9 ? 9 : 7;
    if (kind == 2 || kind == 3 || kind == 9 || kind == 7) {
      x.c->r[31] = x.addr(cleanup_fn::EntryReturn);
      ctx::call(x, cleanup_fn::RemoveEntry);
    }
    index = next;
    x.c->r[4] = index;
  }
  const auto source = (player & 255u) | ((zone & 255u) << 8);
  x.c->r[16] = source;
  for (uint32_t side = 0; side < 2; ++side) {
    const auto offset = side * kPlayerRecordStride;
    x.c->hi = 0;
    x.c->lo = offset;
    x.c->r[3] = offset;
    x.c->r[20] = side;
    x.c->r[22] = table + offset;
    for (uint32_t candidate = 0; candidate < 12; ++candidate) {
      const auto record = table + offset + candidate * kFieldCardSlotStride;
      const auto &field =
          x.at<FieldCardSlot>(record + (kFieldCardSlots - kDuelPlayerRecords));
      x.c->r[21] = candidate;
      x.c->r[2] = record;
      x.c->r[31] = x.addr(cleanup_fn::SourceReturn);
      ctx::invoke(x, cleanup_fn::RemoveSources, field.effectListHead, source, 1,
                  x.arg(3));
      x.c->r[21] = candidate + 1;
      x.c->r[1] = candidate + 1 < 12;
    }
    x.c->r[20] = side + 1;
    x.c->r[3] = side + 1 < 2;
  }
  auto &field = x.at<FieldCardSlot>(slot);
  field.unknown0C = 0;
  x.c->r[5] = slot + offsetof(FieldCardSlot, stateFlags);
  x.c->r[4] = field.stateFlags;
  x.c->r[3] = field.stateFlags & ~16u;
  field.stateFlags = x.c->r[3];
}
SwapReg registration({"libduel_eng.CleanupFieldEffectReferences", "libduel_eng",
                      cleanup_fn::Cleanup, cleanupFieldEffectReferences});
} // namespace

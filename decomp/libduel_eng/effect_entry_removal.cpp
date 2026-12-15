/* EU effect-entry unlinking. Clear the node, then redirect every native
 * reference to the next index captured before the clear. */
#include "card_descriptor.h"
#include "effect_context.h"
namespace {
using namespace duel_eng;
namespace removal_fn {
constexpr uint32_t RemoveEntry = offsetOf(0x09F442E0);
constexpr uint32_t ClearReturn = offsetOf(0x09F44320);
} // namespace removal_fn
struct RemovalSavedRegisters {
  uint32_t unknown00, s0, s1, ra;
};
struct SecondaryEffectHead {
  uint8_t unknown00[206];
  uint16_t head;
};
struct CardIdEffectHead {
  uint16_t cardIdAndFlags, head;
};
static_assert(sizeof(RemovalSavedRegisters) == 16 &&
              offsetof(RemovalSavedRegisters, s0) == 4);
static_assert(offsetof(SecondaryEffectHead, head) == 206);
static_assert(sizeof(CardIdEffectHead) == 4);
class RemovalFrame {
  SwapCtx &x_;
  GuestStack frame_;

public:
  explicit RemovalFrame(SwapCtx &x) : x_(x), frame_(x, 16) {
    auto &saved = x.at<RemovalSavedRegisters>(frame_.addr());
    saved.ra = x.c->r[31];
    saved.s1 = x.c->r[17];
    saved.s0 = x.c->r[16];
  }
  ~RemovalFrame() {
    const auto saved = x_.at<RemovalSavedRegisters>(frame_.addr());
    x_.c->r[31] = saved.ra;
    x_.c->r[17] = saved.s1;
    x_.c->r[16] = saved.s0;
  }
};
void removeEffectEntry(SwapCtx &x) {
  const auto index = x.arg(0);
  RemovalFrame frame(x);
  const auto table = x.moved(kDuelPlayerRecords, kModuleBase);
  const auto entries = x.moved(kCardEffectEntries, kModuleBase);
  const auto special = x.moved(kDuelSpecialState, kModuleBase);
  const auto ids = x.moved(kCardIdList, kModuleBase);
  const auto stride = index * uint32_t(sizeof(CardEffectEntry));
  const auto address = entries + stride;
  const auto next = x.at<CardEffectEntry>(address).next;
  x.c->r[17] = index;
  x.c->r[16] = next;
  x.c->r[2] = table + stride;
  x.c->r[3] = stride;
  x.c->r[31] = x.addr(removal_fn::ClearReturn);
  contextCall(x, context_fn::ClearBytes, address, sizeof(CardEffectEntry),
              x.arg(2), x.arg(3));
  // There are twelve native head locations per player, including the last
  // location beyond the ordinary eleven-slot field view.
  for (uint32_t player = 0; player < 2; ++player) {
    for (uint32_t zone = 0; zone < 12; ++zone) {
      auto &slot = x.at<FieldCardSlot>(table + player * kPlayerRecordStride +
                                       48 + zone * kFieldCardSlotStride);
      if (slot.effectListHead == index)
        slot.effectListHead = next;
    }
    auto &head =
        x.at<SecondaryEffectHead>(special + player * kFieldCardSlotStride).head;
    if (head == index)
      head = next;
  }
  for (uint32_t entry = 1; entry < 512; ++entry) {
    auto &head =
        x.at<CardIdEffectHead>(ids + entry * sizeof(CardIdEffectHead)).head;
    if (head == index)
      head = next;
  }
  for (uint32_t entry = 1; entry < 512; ++entry) {
    auto &head =
        x.at<CardEffectEntry>(entries + entry * sizeof(CardEffectEntry)).next;
    if (head == index)
      head = next;
  }
  // The scan has no calls, so preserve the clear's r2 and all unmodified
  // volatile values, with the original final loop and address residuals.
  x.c->r[1] = 0;
  x.c->r[3] = 0;
  x.c->r[4] =
      entries + 511 * sizeof(CardEffectEntry) + offsetof(CardEffectEntry, next);
  x.c->r[5] = table;
  x.c->r[6] = 512;
  x.c->r[7] = table + kPlayerRecordStride;
  x.c->r[8] = table;
  x.c->r[9] = kPlayerRecordStride;
  x.c->r[10] = 12;
  x.c->hi = 0;
  x.c->lo = kPlayerRecordStride;
}
void removalRegions(SwapCtx &x, Regions &regions) {
  const auto table = x.moved(kDuelPlayerRecords, kModuleBase);
  const auto entries = x.moved(kCardEffectEntries, kModuleBase);
  regions.push_back({table, entries + 512 * sizeof(CardEffectEntry) - table});
  regions.push_back({x.moved(kDuelSpecialState, kModuleBase) + 206, 22});
  regions.push_back({entries + x.arg(0) * uint32_t(sizeof(CardEffectEntry)),
                     sizeof(CardEffectEntry)});
  regions.push_back({x.c->r[29] - 16, 16});
}
SwapReg registration({"libduel_eng.RemoveEffectEntryAndRedirectLinks",
                      "libduel_eng", removal_fn::RemoveEntry, removeEffectEntry,
                      false, removalRegions});
} // namespace

/* EU source-code filtered deletion. Capture each next link before invoking
 * the unlinker, which can redirect and clear the current entry. */
#include "card_descriptor.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace selective_fn {
constexpr uint32_t RemoveMatches = offsetOf(0x09F446D4);
constexpr uint32_t RemoveEntry = offsetOf(0x09F442E0);
constexpr uint32_t RemoveReturn = offsetOf(0x09F44730);
} // namespace selective_fn
struct SavedSelectionRegisters {
  uint32_t s0, s1, s2, ra;
};
static_assert(sizeof(SavedSelectionRegisters) == 16);
class SelectionFrame {
  SwapCtx &x_;
  GuestStack frame_;

public:
  explicit SelectionFrame(SwapCtx &x) : x_(x), frame_(x, 16) {
    x.at<SavedSelectionRegisters>(frame_.addr()) = {x.c->r[16], x.c->r[17],
                                                    x.c->r[18], x.c->r[31]};
  }
  ~SelectionFrame() {
    const auto saved = x_.at<SavedSelectionRegisters>(frame_.addr());
    x_.c->r[31] = saved.ra;
    x_.c->r[18] = saved.s2;
    x_.c->r[17] = saved.s1;
    x_.c->r[16] = saved.s0;
  }
};
void removeMatchingEffectSources(SwapCtx &x) {
  auto index = x.arg(0);
  const auto source = x.arg(1) & 0xffffu;
  const auto removeAll = x.arg(2);
  SelectionFrame frame(x);
  x.c->r[16] = source;
  x.c->r[18] = removeAll;
  while (index) {
    const auto address = x.moved(kCardEffectEntries, kModuleBase) +
                         index * uint32_t(sizeof(CardEffectEntry));
    const auto &entry = x.at<CardEffectEntry>(address);
    const auto next = entry.next;
    x.c->r[17] = next;
    x.c->r[5] = address;
    x.c->r[3] = (entry.kindAndFlags & 15u) < 6;
    if (!x.c->r[3]) {
      x.c->r[3] = entry.effectCode;
      if (x.c->r[3] == source) {
        x.c->r[31] = x.addr(selective_fn::RemoveReturn);
        ctx::call(x, selective_fn::RemoveEntry);
        if (!removeAll)
          return;
      }
    }
    index = next;
    x.c->r[4] = index;
  }
}
SwapReg registration({"libduel_eng.RemoveMatchingEffectSources", "libduel_eng",
                      selective_fn::RemoveMatches,
                      removeMatchingEffectSources});
} // namespace

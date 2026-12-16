#pragma once
#include "../common/swap.h"
#include <array>
namespace duel_eng {
struct PairQueryLayout {
  uint8_t unknown00[8];
  uint32_t savedS0, savedRa;
  uint8_t unknown16[8];
  std::array<uint32_t, 2> results;
};
static_assert(offsetof(PairQueryLayout, savedRa) == 12);
static_assert(offsetof(PairQueryLayout, savedS0) == 8);
static_assert(offsetof(PairQueryLayout, results) == 24);
static_assert(sizeof(PairQueryLayout) == 32);
// +D434 reserves 32 bytes but keeps its saved registers at +8/+12.
// Output words belong to guest memory so the native callee can write them.
class PairQueryFrame {
  SwapCtx &x_;
  GuestStack stack_;

public:
  explicit PairQueryFrame(SwapCtx &x)
      : x_(x), stack_(x, sizeof(PairQueryLayout)) {
    layout().savedRa = x.c->r[31];
    layout().savedS0 = x.c->r[16];
  }
  PairQueryFrame(const PairQueryFrame &) = delete;
  PairQueryFrame &operator=(const PairQueryFrame &) = delete;
  PairQueryLayout &layout() { return x_.at<PairQueryLayout>(stack_.addr()); }
  uint32_t outputAddress() const {
    return stack_.addr() + offsetof(PairQueryLayout, results);
  }
  ~PairQueryFrame() {
    x_.c->r[31] = layout().savedRa;
    x_.c->r[16] = layout().savedS0;
  }
};
} // namespace duel_eng

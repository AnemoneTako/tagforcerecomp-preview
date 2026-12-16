#pragma once
#include "../common/swap.h"
#include <array>
namespace duel_eng {
// Applies only to the verified 16-byte prologue that saves ra at +12 and
// a contiguous suffix of s0..s2 immediately below it. Guest bytes persist.
template <unsigned SavedCount> class CallbackFrame {
  static_assert(SavedCount <= 3);
  struct SavedRegisters {
    std::array<uint32_t, SavedCount + 1> values;
  };
  static_assert(sizeof(SavedRegisters) == 4 * (SavedCount + 1));
  SwapCtx &x_;
  GuestStack frame_;
  uint32_t address() const { return frame_.addr() + 12 - 4 * SavedCount; }

public:
  explicit CallbackFrame(SwapCtx &x) : x_(x), frame_(x, 16) {
    auto &saved = x.at<SavedRegisters>(address()).values;
    saved[SavedCount] = x.c->r[31];
    for (unsigned j = SavedCount; j > 0; --j)
      saved[j - 1] = x.c->r[16 + j - 1];
  }
  CallbackFrame(const CallbackFrame &) = delete;
  CallbackFrame &operator=(const CallbackFrame &) = delete;
  ~CallbackFrame() {
    const auto saved = x_.at<SavedRegisters>(address()).values;
    x_.c->r[31] = saved[SavedCount];
    for (unsigned j = SavedCount; j > 0; --j)
      x_.c->r[16 + j - 1] = saved[j - 1];
  }
};
} // namespace duel_eng

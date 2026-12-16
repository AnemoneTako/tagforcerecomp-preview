/* EU LP/count gates with exact-width guest data and wrapped arithmetic. */
#include "callback_frame.h"
#include "next_callbacks.h"
#include "player_gates.h"
#include <array>
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace players = duel_eng::player_gates;
namespace life_fn {
constexpr uint32_t OwnerQuery = offsetOf(0x09E6F15C);
constexpr uint32_t Count = offsetOf(0x09F4DB54);
constexpr uint32_t SourceQuery = offsetOf(0x09F55BBC);
constexpr uint32_t FillPair = offsetOf(0x09EE3EFC);
} // namespace life_fn
constexpr uint32_t kMinimumLifePoints = 1001, kMinimumPayload = 1500;
constexpr uint32_t kLifePerMonster = 500;
constexpr int32_t kLowestAdjustedValue = -999;
struct PayloadHalfword {
  uint8_t unknown00[20];
  uint16_t unknown20;
};
static_assert(offsetof(PayloadHalfword, unknown20) == 20);
static_assert(sizeof(PayloadHalfword) == 22);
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
// Both native operands are masked owners, so multiplication is nonnegative
// and fits in one word. Its HI/LO residues remain observable after return.
uint32_t ownerRecordOffset(SwapCtx &x, uint32_t owner) {
  x.c->hi = 0;
  x.c->lo = owner * kPlayerRecordStride;
  return x.c->lo;
}
/** Accept owner query +395C >=2 signed immediately. Otherwise accept
 * reloaded-owner LP below 1001 signed or context halfword +20 at least 1500.
 * Preserve s0=payload address and s1=context across the only native call. */
void ownerQueryOrLowLifeOrPayload(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<2> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[17] = context;
  x.c->r[16] = context + offsetof(PayloadHalfword, unknown20);
  x.c->r[31] = x.addr(offsetOf(0x09E776A0));
  if (ctx::signedValue(ctx::first(x, life_fn::OwnerQuery, x.c->r[2] & 1u)) >= 2)
    return x.ret(1);
  const auto owner = ctx::owner(x, context);
  x.c->r[4] = owner;
  x.c->r[3] = ownerRecordOffset(x, owner);
  if (ctx::signedValue(players::record(x, owner).lifePoints) <
      int32_t(kMinimumLifePoints))
    return x.ret(1);
  x.ret(x.at<PayloadHalfword>(context).unknown20 >= kMinimumPayload);
}
/** Require own LP >=1001 signed. If the opposite side has less,
 * return one without counting. Otherwise require own occupied count >=3.
 * Native r1, r3-r6 and the final signed multiplication residues are retained.
 */
void lifeThresholdOrThreeOccupied(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  const auto owner = ctx::owner(x, context);
  x.c->r[4] = owner;
  x.c->r[5] = x.addr(players::kPlayerRecords);
  x.c->r[6] = kPlayerRecordStride;
  ownerRecordOffset(x, owner);
  x.c->r[1] = ctx::signedValue(players::record(x, owner).lifePoints) <
              int32_t(kMinimumLifePoints);
  if (x.c->r[1])
    return x.ret(0);
  x.ret(1);
  const auto other = 1u - owner;
  ownerRecordOffset(x, other);
  x.c->r[3] = players::record(x, other).lifePoints;
  x.c->r[1] = ctx::signedValue(x.c->r[3]) < int32_t(kMinimumLifePoints);
  if (x.c->r[1])
    return;
  x.c->r[31] = x.addr(offsetOf(0x09E77BA0));
  x.ret(ctx::signedValue(ctx::call(x, life_fn::Count)) >= 3);
}
/** Multiply the opposite occupied count by 500 modulo 2^32. Accept when
 * this signed cost is at least opposite LP. Otherwise recount that same
 * saved side and require at least two signed. Ownership is intentionally
 * not reloaded after the first callee for this saved-side contract. */
void otherCountCostOrTwoOccupied(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  const auto other = 1u - x.c->r[3];
  x.c->r[16] = other;
  x.c->r[31] = x.addr(offsetOf(0x09E77BD8));
  const auto count = ctx::first(x, life_fn::Count, other);
  const auto cost = count * kLifePerMonster;
  x.c->r[4] = cost;
  x.c->r[3] = ownerRecordOffset(x, other);
  x.ret(ctx::signedValue(cost) <
        ctx::signedValue(players::record(x, other).lifePoints));
  if (!x.c->r[2])
    return x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E77C28));
  x.ret(ctx::signedValue(ctx::first(x, life_fn::Count, other)) >= 2);
}
/** Compare twice +EA3BC(owner), with 32-bit wraparound, against the new
 * owner's unsigned hand count after the callee. Return whether doubled query
 * >= hand count. Keep the final owner*record-stride HI/LO and r3 residues. */
void doubledSourceQueryAtLeastHandCount(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E78BA4));
  const auto value = ctx::first(x, life_fn::SourceQuery, x.c->r[2] & 1u);
  const auto owner = ctx::owner(x, context);
  const auto doubled = value * 2u;
  x.c->r[4] = doubled;
  x.c->r[3] = ownerRecordOffset(x, owner);
  x.ret(doubled >= players::record(x, owner).handCount);
}
/** Have +786FC fill a guest-stack pair, then select the opposite owner's
 * signed adjustment. Values below -999 immediately accept without changing
 * callee HI/LO. Otherwise add LP modulo 2^32 and accept a signed sum <=0.
 * The 32-byte frame and untouched output bytes persist exactly as guest data.
 */
void otherAdjustedLifeNonpositive(SwapCtx &x) {
  const auto context = x.arg(0);
  PairQueryFrame frame(x);
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E78C4C));
  ctx::pair(x, life_fn::FillPair, context, frame.outputAddress());
  const auto other = 1u - ctx::owner(x, context);
  x.ret(1);
  x.c->r[5] = other;
  x.c->r[3] = x.c->r[29] + other * sizeof(uint32_t);
  const auto adjustment = frame.layout().results[other];
  x.c->r[4] = adjustment;
  x.c->r[1] = ctx::signedValue(adjustment) < kLowestAdjustedValue;
  if (x.c->r[1])
    return;
  x.c->r[3] = ownerRecordOffset(x, other);
  const auto sum = players::record(x, other).lifePoints + adjustment;
  x.ret(ctx::signedValue(sum) <= 0);
}
SwapReg a({"libduel_eng.OwnerQueryOrLowLifeOrPayload", "libduel_eng",
           offsetOf(0x09E7767C), ownerQueryOrLowLifeOrPayload});
SwapReg b({"libduel_eng.LifeThresholdOrThreeOccupied", "libduel_eng",
           offsetOf(0x09E77B28), lifeThresholdOrThreeOccupied});
SwapReg c({"libduel_eng.OtherCountCostOrTwoOccupied", "libduel_eng",
           offsetOf(0x09E77BB4), otherCountCostOrTwoOccupied});
SwapReg d({"libduel_eng.DoubledSourceQueryAtLeastHandCount", "libduel_eng",
           offsetOf(0x09E78B88), doubledSourceQueryAtLeastHandCount});
SwapReg e({"libduel_eng.OtherAdjustedLifeNonpositive", "libduel_eng",
           offsetOf(0x09E78C34), otherAdjustedLifeNonpositive});
} // namespace

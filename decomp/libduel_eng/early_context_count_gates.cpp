/* EU phase-dependent opposite-side count and source query gates. */
#include "callback_frame.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace gate_fn {
constexpr uint32_t PhaseCount = offsetOf(0x09E773D8);
constexpr uint32_t OwnerCount = offsetOf(0x09E78BE8);
constexpr uint32_t OwnerTurn = offsetOf(0x09E78D24);
constexpr uint32_t OccupiedMonsters = offsetOf(0x09F4DB54);
constexpr uint32_t OppositeQuery = offsetOf(0x09F4DD80);
constexpr uint32_t Query15EC = offsetOf(0x09E715EC);
constexpr uint32_t PhaseCountReturn = offsetOf(0x09E77408);
constexpr uint32_t OtherCountReturn = offsetOf(0x09E77424);
constexpr uint32_t OwnerQueryReturn = offsetOf(0x09E78C04);
constexpr uint32_t OwnerCountReturn = offsetOf(0x09E78C1C);
constexpr uint32_t TurnReturn = offsetOf(0x09E78D6C);
} // namespace gate_fn
void phaseDependentOpponentCountPositive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  x.c->r[3] = ctx::word(x, ctx::kPhase);
  if (x.c->r[3] == 3) {
    x.c->r[3] = ctx::owner(x, context);
    x.ret(1);
    x.c->r[31] = x.addr(gate_fn::PhaseCountReturn);
    x.ret(ctx::signedValue(
              ctx::first(x, gate_fn::OccupiedMonsters, 1u - x.c->r[3])) > 0);
  } else {
    x.ret(ctx::owner(x, context));
    x.c->r[31] = x.addr(gate_fn::OtherCountReturn);
    x.ret(ctx::signedValue(ctx::invoke(x, gate_fn::OppositeQuery,
                                       1u - x.c->r[2], 1, 0, x.arg(3))) > 0);
  }
}
void owner15ECNonnegativeAndTwoMonsters(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(gate_fn::OwnerQueryReturn);
  if (ctx::signedValue(ctx::first(x, gate_fn::Query15EC, x.c->r[2] & 1u)) < 0)
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(gate_fn::OwnerCountReturn);
  x.ret(ctx::signedValue(
            ctx::first(x, gate_fn::OccupiedMonsters, x.c->r[2] & 1u)) >= 2);
}
void ownerTurnEarlyPhase15ECNegative(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  x.c->r[3] = ctx::source(x, context);
  x.c->r[4] = x.c->r[3] & 1u;
  if (ctx::word(x, ctx::kTurnPlayer) != x.c->r[4])
    return x.ret(0);
  const auto phase = ctx::word(x, ctx::kPhase);
  x.ret(phase);
  x.c->r[1] = phase < 2;
  if (!x.c->r[1])
    return x.ret(0);
  x.c->r[31] = x.addr(gate_fn::TurnReturn);
  x.ret(ctx::signedValue(ctx::call(x, gate_fn::Query15EC)) < 0);
}
SwapReg a({"libduel_eng.PhaseDependentOpponentCountPositive", "libduel_eng",
           gate_fn::PhaseCount, phaseDependentOpponentCountPositive});
SwapReg b({"libduel_eng.Owner15ECNonnegativeAndTwoMonsters", "libduel_eng",
           gate_fn::OwnerCount, owner15ECNonnegativeAndTwoMonsters});
SwapReg c({"libduel_eng.OwnerTurnEarlyPhase15ECNegative", "libduel_eng",
           gate_fn::OwnerTurn, ownerTurnEarlyPhase15ECNegative});
} // namespace

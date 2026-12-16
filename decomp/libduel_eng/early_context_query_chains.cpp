/* Complete EU context query chains; unresolved helpers retain address names. */
#include "callback_frame.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace chain_fn {
constexpr uint32_t OwnerQuery = offsetOf(0x09E715EC);
constexpr uint32_t ContextQuery = offsetOf(0x09EB49C8);
constexpr uint32_t Gate = offsetOf(0x09E76EDC);
constexpr uint32_t CardQuery = offsetOf(0x09F4F91C);
constexpr uint32_t ContextValue = offsetOf(0x09EB47D8);
constexpr uint32_t SourceQuery = offsetOf(0x09E7CF14);
constexpr uint32_t Count = offsetOf(0x09F4DB54);
constexpr uint32_t OwnerCountQuery = offsetOf(0x09E6F15C);
constexpr uint32_t OwnerGate = offsetOf(0x09E727F8);
constexpr uint32_t ContextOwnerQuery = offsetOf(0x09EB4C80);
constexpr uint32_t OwnerValueQuery = offsetOf(0x09E6EC80);
constexpr uint32_t ResolvePair = offsetOf(0x09F5A204);
constexpr uint32_t OtherQuery = offsetOf(0x09F4DD80);
} // namespace chain_fn
constexpr uint32_t kContextQueryData = offsetOf(0x09EC53C0);
constexpr uint32_t kSourceQueryData = offsetOf(0x09E7E82C);
constexpr uint32_t kExcludedCardId = 5791;
// The two written fields are not assigned a speculative game meaning.
struct QueryResultContext {
  uint8_t unknown00[7];
  uint8_t unknown07;
  uint16_t unknown08;
};
static_assert(offsetof(QueryResultContext, unknown07) == 7);
static_assert(offsetof(QueryResultContext, unknown08) == 8);
static_assert(sizeof(QueryResultContext) == 10);

/** Accept a nonnegative owner query followed by a context query at least two
 * signed. The second argument is relocated module data, not a host pointer.
 * Both calls retain live remaining arguments and their scratch residues. */
void ownerQueryAndContextThreshold(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E774EC));
  if (ctx::signedValue(ctx::first(x, chain_fn::OwnerQuery, x.c->r[2] & 1u)) < 0)
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E77508));
  x.ret(ctx::signedValue(ctx::pair(x, chain_fn::ContextQuery, context,
                                   x.addr(kContextQueryData))) >= 2);
}
/** On the opposite player's turn and phase zero, require an owner query at
 * most zero signed, then a nonzero +E2580(otherOwner,1,1) result. Ownership
 * is reloaded after the query. This callback saves s0 and a 16-byte frame. */
void otherTurnPhaseZeroAndQuery(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[4] = ctx::source(x, context);
  x.c->r[3] = ctx::word(x, ctx::kTurnPlayer);
  x.c->r[4] &= 1u;
  x.ret(1u - x.c->r[4]);
  if (x.c->r[3] != x.c->r[2])
    return x.ret(0);
  x.ret(ctx::word(x, ctx::kPhase));
  if (x.c->r[2])
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E7774C));
  if (ctx::signedValue(ctx::call(x, chain_fn::OwnerQuery)) > 0)
    return x.ret(0);
  x.ret(ctx::owner(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E77774));
  x.ret(ctx::invoke(x, chain_fn::OtherQuery, 1u - x.c->r[2], 1, 1, x.arg(3)) !=
        0);
}
/** Require the initial gate, reject a nonzero query for card 5791, derive a
 * context value and pass it with reloaded owner and relocated +1302C data.
 * Accept a nonnegative signed final result. No card-effect rule is inferred. */
void gatedCardAbsentAndSourceQuery(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E77AC8));
  if (!ctx::call(x, chain_fn::Gate))
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E77AE0));
  if (ctx::first(x, chain_fn::CardQuery, kExcludedCardId))
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E77AF8));
  const auto value = ctx::first(x, chain_fn::ContextValue, context);
  x.c->r[3] = ctx::source(x, context);
  x.c->r[31] = x.addr(offsetOf(0x09E77B10));
  x.ret(ctx::signedValue(ctx::invoke(x, chain_fn::SourceQuery, x.c->r[3] & 1u,
                                     value, x.addr(kSourceQueryData),
                                     x.arg(3))) >= 0);
}
/** Sum opposite and reloaded-own occupied counts with 32-bit wraparound.
 * Below three signed return zero, otherwise return +395C(owner) unchanged.
 * s1 retains the opposite count while s0 retains context across both calls. */
void combinedCountThenOwnerQuery(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<2> frame(x);
  x.c->r[16] = context;
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E77C68));
  x.c->r[17] = ctx::first(x, chain_fn::Count, 1u - x.c->r[3]);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E77C78));
  const auto own = ctx::first(x, chain_fn::Count, x.c->r[2] & 1u);
  x.ret(x.c->r[17] + own);
  x.c->r[1] = ctx::signedValue(x.c->r[2]) < 3;
  if (x.c->r[1])
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E77C94));
  ctx::first(x, chain_fn::OwnerCountQuery, x.c->r[2] & 1u);
}
/** Resolve a context value through +3480(owner,0,value). Negative results
 * reject without stores. Otherwise mark unknown07, resolve its low two bytes,
 * store the returned low halfword at unknown08, and test the opposite query
 * positive signed. Stores happen before subsequent native calls. */
void resolveContextPairAndOtherPositive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E78934));
  const auto value = ctx::call(x, chain_fn::ContextValue);
  x.c->r[3] = ctx::source(x, context);
  x.c->r[31] = x.addr(offsetOf(0x09E78948));
  const auto pair = ctx::invoke(x, chain_fn::OwnerValueQuery, x.c->r[3] & 1u, 0,
                                value, x.arg(3));
  if (ctx::signedValue(pair) < 0)
    return x.ret(0);
  x.c->r[4] = pair & 255u;
  x.c->r[3] = 1;
  x.ret(pair & 65535u);
  x.at<QueryResultContext>(context).unknown07 = 1;
  x.c->r[31] = x.addr(offsetOf(0x09E7896C));
  const auto resolved =
      ctx::pair(x, chain_fn::ResolvePair, x.c->r[4], (pair >> 8) & 255u);
  x.at<QueryResultContext>(context).unknown08 = static_cast<uint16_t>(resolved);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E78988));
  x.ret(ctx::signedValue(ctx::pair(x, chain_fn::ContextOwnerQuery, context,
                                   1u - x.c->r[3])) > 0);
}
/** Require the owner gate, then compare own and opposite +49480 context
 * queries signed. Reload ownership between calls and retain the first result
 * in s1. This is a query comparison, without an inferred monster-count rule. */
void gatedContextOwnerQueryLess(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<2> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E78CD4));
  if (!ctx::first(x, chain_fn::OwnerGate, x.c->r[2] & 1u))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E78CF8));
  x.c->r[17] =
      ctx::pair(x, chain_fn::ContextOwnerQuery, context, 1u - x.c->r[3]);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E78D0C));
  const auto own =
      ctx::pair(x, chain_fn::ContextOwnerQuery, context, x.c->r[2] & 1u);
  x.ret(ctx::signedValue(own) < ctx::signedValue(x.c->r[17]));
}
SwapReg a({"libduel_eng.OwnerQueryAndContextThreshold", "libduel_eng",
           offsetOf(0x09E774D0), ownerQueryAndContextThreshold});
SwapReg b({"libduel_eng.OtherTurnPhaseZeroAndQuery", "libduel_eng",
           offsetOf(0x09E77704), otherTurnPhaseZeroAndQuery});
SwapReg c({"libduel_eng.GatedCardAbsentAndSourceQuery", "libduel_eng",
           offsetOf(0x09E77AB4), gatedCardAbsentAndSourceQuery});
SwapReg d({"libduel_eng.CombinedCountThenOwnerQuery", "libduel_eng",
           offsetOf(0x09E77C40), combinedCountThenOwnerQuery});
SwapReg e({"libduel_eng.ResolveContextPairAndOtherPositive", "libduel_eng",
           offsetOf(0x09E78920), resolveContextPairAndOtherPositive});
SwapReg f({"libduel_eng.GatedContextOwnerQueryLess", "libduel_eng",
           offsetOf(0x09E78CB4), gatedContextOwnerQueryLess});
} // namespace

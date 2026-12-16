/* EU owner/zone query chains with verified numeric filters. */
#include "callback_frame.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace owner_fn {
constexpr uint32_t CardQuery = offsetOf(0x09F55A98);
constexpr uint32_t OwnerGate = offsetOf(0x09E9D5DC);
constexpr uint32_t Count = offsetOf(0x09F4DB54);
constexpr uint32_t OwnerZoneQuery = offsetOf(0x09F50820);
constexpr uint32_t OtherThresholdQuery = offsetOf(0x09F4EE6C);
constexpr uint32_t ResolveOwnerZone = offsetOf(0x09F4AAF8);
constexpr uint32_t ContextDelegate = offsetOf(0x09E81344);
constexpr uint32_t OtherModeQuery = offsetOf(0x09F4EE7C);
constexpr uint32_t OtherQuery = offsetOf(0x09F4DD80);
constexpr uint32_t OwnerCardQuery = offsetOf(0x09E726F0);
constexpr uint32_t FilterQuery = offsetOf(0x09F4DC3C);
} // namespace owner_fn
constexpr uint32_t kFirstCard = 4481, kSecondCard = 6042;
constexpr uint32_t kOwnerQueryCard = 6542, kFilterCard = 6653;
constexpr uint32_t kFilterFC368 = offsetOf(0x09F67B68);
struct ResolvedContext {
  uint8_t unknown00[12];
  uint16_t unknown12;
};
static_assert(offsetof(ResolvedContext, unknown12) == 12);
static_assert(sizeof(ResolvedContext) == 14);
/** Query +EA298(owner,4481), accepting nonzero. Only on zero reload owner
 * and query card 6042. Return canonical unsigned nonzero of the second query.
 * Full source bytes remain in r2 at both boundaries. */
void card4481Or6042QueryNonzero(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E8571C));
  if (ctx::pair(x, owner_fn::CardQuery, x.c->r[2] & 1u, kFirstCard))
    return x.ret(1);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E85734));
  x.ret(ctx::pair(x, owner_fn::CardQuery, x.c->r[2] & 1u, kSecondCard) != 0);
}
/** Require owner gate, then opposite occupied count exactly zero. Negative
 * counts are nonzero and reject. The counter sees r2=1 and r3=new owner. */
void ownerGateAndOtherCountZero(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E86118));
  if (!ctx::first(x, owner_fn::OwnerGate, x.c->r[2] & 1u))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E86138));
  x.ret(ctx::first(x, owner_fn::Count, 1u - x.c->r[3]) == 0);
}
/** Require owner gate, then +E5020(newOwner,newZone,1) nonzero. Preserve the
 * original shifted source in r2 and unchanged first-callee r3 at this call.
 * Owner and zone come from the same reloaded byte. */
void ownerGateAndZoneQueryNonzero(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E861EC));
  if (!ctx::first(x, owner_fn::OwnerGate, x.c->r[2] & 1u))
    return x.ret(0);
  const auto source = ctx::source(x, context);
  const auto owner = source & 1u;
  x.ret(source << 26);
  x.c->r[31] = x.addr(offsetOf(0x09E86210));
  x.ret(ctx::invoke(x, owner_fn::OwnerZoneQuery, owner, x.c->r[2] >> 27, 1,
                    x.arg(3)) != 0);
}
/** Require +E366C(oppositeOwner) >=2 signed, recording its comparison in
 * r1, then query +31DDC on the reloaded owner and return unsigned nonzero. */
void otherThresholdThenOwnerGate(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[3] = ctx::owner(x, context);
  x.c->r[16] = context;
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E86304));
  const auto count =
      ctx::first(x, owner_fn::OtherThresholdQuery, 1u - x.c->r[3]);
  x.c->r[1] = ctx::signedValue(count) < 2;
  if (x.c->r[1])
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E86320));
  x.ret(ctx::first(x, owner_fn::OwnerGate, x.c->r[2] & 1u) != 0);
}
/** Resolve +DF2F8(owner,zone), store its low halfword in context unknown12,
 * then delegate +15B44 on the saved original pair. The store precedes the
 * delegate even when its raw return rejects. s1/context and s0/arg1 survive. */
void resolveOwnerZoneThenContextDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  const auto source = ctx::source(x, context);
  x.c->r[17] = context;
  x.c->r[16] = second;
  x.ret(source << 26);
  x.c->r[31] = x.addr(offsetOf(0x09E86548));
  const auto resolved =
      ctx::pair(x, owner_fn::ResolveOwnerZone, source & 1u, x.c->r[2] >> 27);
  x.c->r[5] = second;
  x.at<ResolvedContext>(context).unknown12 = static_cast<uint16_t>(resolved);
  x.c->r[31] = x.addr(offsetOf(0x09E86558));
  ctx::pair(x, owner_fn::ContextDelegate, context, second);
}
/** Require +15B44(original arguments), then +E367C(otherOwner,1,0,1)
 * signed positive. Source ownership reloads only after the first call. */
void contextGateOtherMode101Positive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E867C4));
  if (!ctx::call(x, owner_fn::ContextDelegate))
    return x.ret(0);
  x.ret(ctx::owner(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E867E8));
  x.ret(ctx::signedValue(ctx::invoke(x, owner_fn::OtherModeQuery,
                                     1u - x.c->r[2], 1, 0, 1)) > 0);
}
/** Require opposite occupied count nonzero, including negative values,
 * then return unsigned nonzero of +31DDC(reloadedOwner). */
void otherCountNonzeroThenOwnerGate(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[3] = ctx::owner(x, context);
  x.c->r[16] = context;
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E86B98));
  if (!ctx::first(x, owner_fn::Count, 1u - x.c->r[3]))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E86BB0));
  x.ret(ctx::first(x, owner_fn::OwnerGate, x.c->r[2] & 1u) != 0);
}
/** Require +E2580(otherOwner,1,0) nonzero, then +6EF0(newOwner,6542)
 * signed positive. Preserve the masked-owner r2 at the first call and full
 * reloaded source r2 at the second, retaining other live arguments. */
void otherQueryAndOwnerCard6542Positive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::owner(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E86C44));
  if (!ctx::invoke(x, owner_fn::OtherQuery, 1u - x.c->r[2], 1, 0, x.arg(3)))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E86C5C));
  x.ret(ctx::signedValue(ctx::pair(x, owner_fn::OwnerCardQuery, x.c->r[2] & 1u,
                                   kOwnerQueryCard)) > 0);
}
/** Require +EA298(owner,6653) nonzero, then +E243C(newOwner,module+FC368)
 * signed positive. The filter remains a relocated guest address. */
void card6653ThenFilterPositive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E87210));
  if (!ctx::pair(x, owner_fn::CardQuery, x.c->r[2] & 1u, kFilterCard))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E8722C));
  x.ret(ctx::signedValue(ctx::pair(x, owner_fn::FilterQuery, x.c->r[2] & 1u,
                                   x.addr(kFilterFC368))) > 0);
}
SwapReg a({"libduel_eng.Card4481Or6042QueryNonzero", "libduel_eng",
           offsetOf(0x09E856FC), card4481Or6042QueryNonzero});
SwapReg b({"libduel_eng.OwnerGateAndOtherCountZero", "libduel_eng",
           offsetOf(0x09E860FC), ownerGateAndOtherCountZero});
SwapReg c({"libduel_eng.OwnerGateAndZoneQueryNonzero", "libduel_eng",
           offsetOf(0x09E861D0), ownerGateAndZoneQueryNonzero});
SwapReg d({"libduel_eng.OtherThresholdThenOwnerGate", "libduel_eng",
           offsetOf(0x09E862E0), otherThresholdThenOwnerGate});
SwapReg e({"libduel_eng.ResolveOwnerZoneThenContextDelegate", "libduel_eng",
           offsetOf(0x09E8651C), resolveOwnerZoneThenContextDelegate});
SwapReg f({"libduel_eng.ContextGateOtherMode101Positive", "libduel_eng",
           offsetOf(0x09E867B0), contextGateOtherMode101Positive});
SwapReg g({"libduel_eng.OtherCountNonzeroThenOwnerGate", "libduel_eng",
           offsetOf(0x09E86B74), otherCountNonzeroThenOwnerGate});
SwapReg h({"libduel_eng.OtherQueryAndOwnerCard6542Positive", "libduel_eng",
           offsetOf(0x09E86C1C), otherQueryAndOwnerCard6542Positive});
SwapReg i({"libduel_eng.Card6653ThenFilterPositive", "libduel_eng",
           offsetOf(0x09E871F0), card6653ThenFilterPositive});
} // namespace

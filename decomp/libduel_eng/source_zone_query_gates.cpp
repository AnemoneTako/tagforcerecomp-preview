/* EU source-zone gates and focused query/delegate chains. */
#include "callback_frame.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace zone_fn {
constexpr uint32_t SourceCount = offsetOf(0x09F4D840);
constexpr uint32_t SourceZoneGate = offsetOf(0x09E81394);
constexpr uint32_t OwnerGate = offsetOf(0x09E727F8);
constexpr uint32_t Delegate15B44 = offsetOf(0x09E81344);
constexpr uint32_t OtherQuery = offsetOf(0x09F4DD80);
constexpr uint32_t FilterQuery = offsetOf(0x09F4DC3C);
constexpr uint32_t ContextOwnerQuery = offsetOf(0x09ED2FA4);
constexpr uint32_t OwnerQuery = offsetOf(0x09E6EC40);
constexpr uint32_t ZoneQuery = offsetOf(0x09F4D758);
constexpr uint32_t Count = offsetOf(0x09F4DB54);
constexpr uint32_t SignedOwnerQuery = offsetOf(0x09E715EC);
constexpr uint32_t Delegate17C38 = offsetOf(0x09E83438);
constexpr uint32_t Delegate1905C = offsetOf(0x09E8485C);
constexpr uint32_t Gate31DDC = offsetOf(0x09E9D5DC);
constexpr uint32_t Delegate15BE0 = offsetOf(0x09E813E0);
constexpr uint32_t Delegate190BC = offsetOf(0x09E848BC);
} // namespace zone_fn
constexpr uint32_t kFilterFC170 = offsetOf(0x09F67970);
constexpr uint32_t kFilterFC188 = offsetOf(0x09F67988);
constexpr uint32_t kSourceCard4284 = 4284;
constexpr uint32_t kOtherZone10 = 10;
/** Query +E2040(owner,fullCardId), subtract one modulo 2^32 only if the
 * reloaded source zone is below 11, and accept a signed adjusted result <=0.
 * This is a threshold after wrapped subtraction, not a widened comparison. */
void sourceZoneAdjustedCountNonpositive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E813B4));
  const auto count =
      ctx::pair(x, zone_fn::SourceCount, x.c->r[2] & 1u, ctx::card(x, context));
  x.c->r[3] = ((ctx::source(x, context) >> 1) & 31u) < 11;
  x.ret(ctx::signedValue(count - x.c->r[3]) <= 0);
}
/** Require +6FF8(owner), then return raw +15B44(firstContext,originalArg1).
 * s1 and s0 preserve the original pair across the gate's argument clobbers. */
void ownerGateThenContextDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[17] = context;
  x.c->r[16] = second;
  x.c->r[31] = x.addr(offsetOf(0x09E81464));
  if (!ctx::first(x, zone_fn::OwnerGate, x.c->r[2] & 1u))
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E81478));
  ctx::pair(x, zone_fn::Delegate15B44, context, second);
}
/** Require source-zone gate, then query +E2580(otherOwner,0,1). Reload
 * owner and leave its masked value in r2. Accept signed positive only. */
void sourceGateOtherMode01Positive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E820E4));
  if (!ctx::call(x, zone_fn::SourceZoneGate))
    return x.ret(0);
  x.ret(ctx::owner(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E82108));
  x.ret(ctx::signedValue(ctx::invoke(x, zone_fn::OtherQuery, 1u - x.c->r[2], 0,
                                     1, x.arg(3))) > 0);
}
/** Require +E243C(owner,module+FC170), then query +677A4(context,newOwner).
 * Return signed result >=2. The filter argument is a relocated guest address.
 */
void filterThenContextOwnerAtLeastTwo(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E82234));
  if (!ctx::pair(x, zone_fn::FilterQuery, x.c->r[2] & 1u, x.addr(kFilterFC170)))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E8224C));
  x.ret(ctx::signedValue(ctx::pair(x, zone_fn::ContextOwnerQuery, context,
                                   x.c->r[2] & 1u)) >= 2);
}
/** Zero source-group bits route to the source-zone gate, returning its raw
 * result. Nonzero groups query +3440(owner,0), accepting signed nonnegative.
 * This callback saves ra only and preserves r3 until a callee changes it. */
void sourceGroupQueryOrZoneGate(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  x.ret((ctx::sourceHigh(x, context) >> 4) & 3u);
  if (!x.c->r[2]) {
    x.c->r[31] = x.addr(offsetOf(0x09E822AC));
    ctx::call(x, zone_fn::SourceZoneGate);
    return;
  }
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E822C0));
  x.ret(ctx::signedValue(
            ctx::pair(x, zone_fn::OwnerQuery, x.c->r[2] & 1u, 0)) >= 0);
}
/** Require source-zone gate, then +E1F58(otherOwner,10) signed positive.
 * The latter call sees r2=1 and r3=reloaded owner, distinct from +168D0. */
void sourceGateOtherZone10Positive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E82390));
  if (!ctx::call(x, zone_fn::SourceZoneGate))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E823B4));
  x.ret(ctx::signedValue(ctx::pair(x, zone_fn::ZoneQuery, 1u - x.c->r[3],
                                   kOtherZone10)) > 0);
}
/** Require +E2040(owner,4284) exactly zero, then +3440(newOwner,0)
 * signed nonnegative. Nonzero first results reject, including negatives. */
void source4284AbsentAndOwnerQuery(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E826A4));
  if (ctx::pair(x, zone_fn::SourceCount, x.c->r[2] & 1u, kSourceCard4284))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E826C0));
  x.ret(ctx::signedValue(
            ctx::pair(x, zone_fn::OwnerQuery, x.c->r[2] & 1u, 0)) >= 0);
}
/** Require owner gate, then +E2580(otherOwner,1,0) signed positive.
 * Ownership reload and masked r2 setup match this callback's native boundary.
 */
void ownerGateOtherMode10Positive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E82BA0));
  if (!ctx::first(x, zone_fn::OwnerGate, x.c->r[2] & 1u))
    return x.ret(0);
  x.ret(ctx::owner(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E82BC0));
  x.ret(ctx::signedValue(ctx::invoke(x, zone_fn::OtherQuery, 1u - x.c->r[2], 1,
                                     0, x.arg(3))) > 0);
}
/** Compare opposite and reloaded-own occupied counts signed. Accept own
 * greater than opposite. Move the first count into s0 only after loading
 * the source byte for the second count, as observed by the native callees. */
void ownOccupiedCountGreater(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[3] = ctx::owner(x, context);
  x.c->r[16] = context;
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E833C8));
  const auto other = ctx::first(x, zone_fn::Count, 1u - x.c->r[3]);
  x.c->r[3] = ctx::source(x, context);
  x.c->r[16] = other;
  x.c->r[31] = x.addr(offsetOf(0x09E833D8));
  const auto own = ctx::first(x, zone_fn::Count, x.c->r[3] & 1u);
  x.ret(ctx::signedValue(other) < ctx::signedValue(own));
}
/** Require +5DEC(owner) signed <=0, then occupied count of reloaded owner
 * >=2 signed. The initial result zero proceeds; a positive result rejects. */
void ownerQueryNonpositiveAndTwoOccupied(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E83408));
  if (ctx::signedValue(
          ctx::first(x, zone_fn::SignedOwnerQuery, x.c->r[2] & 1u)) > 0)
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E83420));
  x.ret(ctx::signedValue(ctx::first(x, zone_fn::Count, x.c->r[2] & 1u)) >= 2);
}
/** Require relocated filter +FC188, then return raw +17C38 on the saved
 * original argument pair. Never retain callee-clobbered r4/r5 as that pair. */
void filteredContextDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = second;
  x.c->r[17] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E83584));
  if (!ctx::pair(x, zone_fn::FilterQuery, x.c->r[2] & 1u, x.addr(kFilterFC188)))
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E83598));
  ctx::pair(x, zone_fn::Delegate17C38, context, second);
}
/** Both native wrappers require source-zone gate then a saved-pair delegate.
 * They canonicalize each result as unsigned nonzero and differ only in
 * delegate and native return addresses. Saved s0/s1 retain the pair. */
template <uint32_t Delegate, uint32_t GateReturn, uint32_t DelegateReturn>
void sourceGateBooleanDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.c->r[17] = context;
  x.c->r[16] = second;
  x.c->r[31] = x.addr(GateReturn);
  if (!ctx::call(x, zone_fn::SourceZoneGate))
    return x.ret(0);
  x.ret(1);
  x.c->r[31] = x.addr(DelegateReturn);
  x.ret(ctx::pair(x, Delegate, context, second) != 0);
}
void sourceGate1905CNonzero(SwapCtx &x) {
  sourceGateBooleanDelegate<zone_fn::Delegate1905C, offsetOf(0x09E84908),
                            offsetOf(0x09E84920)>(x);
}
/** Require +31DDC(owner), then +E2580(reloadedOwner,1,1) positive signed.
 * The second call uses the full reloaded source byte as residual r2. */
void ownerGateOwnMode11Positive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E84B08));
  if (!ctx::first(x, zone_fn::Gate31DDC, x.c->r[2] & 1u))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E84B24));
  x.ret(ctx::signedValue(ctx::invoke(x, zone_fn::OtherQuery, x.c->r[2] & 1u, 1,
                                     1, x.arg(3))) > 0);
}
/** Require nonzero opposite occupied count, then return +15BE0 on the
 * saved original context/argument pair. Signed-negative counts proceed. */
void otherOccupiedThenContextDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.c->r[3] = ctx::owner(x, context);
  x.c->r[17] = context;
  x.ret(1);
  x.c->r[16] = second;
  x.c->r[31] = x.addr(offsetOf(0x09E85310));
  if (!ctx::first(x, zone_fn::Count, 1u - x.c->r[3]))
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E85324));
  ctx::pair(x, zone_fn::Delegate15BE0, context, second);
}
void sourceGate190BCNonzero(SwapCtx &x) {
  sourceGateBooleanDelegate<zone_fn::Delegate190BC, offsetOf(0x09E854D8),
                            offsetOf(0x09E854F0)>(x);
}
SwapReg a({"libduel_eng.SourceZoneAdjustedCountNonpositive", "libduel_eng",
           offsetOf(0x09E81394), sourceZoneAdjustedCountNonpositive});
SwapReg b({"libduel_eng.OwnerGateThenContextDelegate", "libduel_eng",
           offsetOf(0x09E81440), ownerGateThenContextDelegate});
SwapReg c({"libduel_eng.SourceGateOtherMode01Positive", "libduel_eng",
           offsetOf(0x09E820D0), sourceGateOtherMode01Positive});
SwapReg d({"libduel_eng.FilterThenContextOwnerAtLeastTwo", "libduel_eng",
           offsetOf(0x09E82210), filterThenContextOwnerAtLeastTwo});
SwapReg e({"libduel_eng.SourceGroupQueryOrZoneGate", "libduel_eng",
           offsetOf(0x09E82288), sourceGroupQueryOrZoneGate});
SwapReg f({"libduel_eng.SourceGateOtherZone10Positive", "libduel_eng",
           offsetOf(0x09E8237C), sourceGateOtherZone10Positive});
SwapReg g({"libduel_eng.Source4284AbsentAndOwnerQuery", "libduel_eng",
           offsetOf(0x09E82684), source4284AbsentAndOwnerQuery});
SwapReg h({"libduel_eng.OwnerGateOtherMode10Positive", "libduel_eng",
           offsetOf(0x09E82B84), ownerGateOtherMode10Positive});
SwapReg i({"libduel_eng.OwnOccupiedCountGreater", "libduel_eng",
           offsetOf(0x09E833A4), ownOccupiedCountGreater});
SwapReg j({"libduel_eng.OwnerQueryNonpositiveAndTwoOccupied", "libduel_eng",
           offsetOf(0x09E833EC), ownerQueryNonpositiveAndTwoOccupied});
SwapReg k({"libduel_eng.FilteredContextDelegate", "libduel_eng",
           offsetOf(0x09E83558), filteredContextDelegate});
SwapReg l({"libduel_eng.SourceGate1905CNonzero", "libduel_eng",
           offsetOf(0x09E848EC), sourceGate1905CNonzero});
SwapReg m({"libduel_eng.OwnerGateOwnMode11Positive", "libduel_eng",
           offsetOf(0x09E84AEC), ownerGateOwnMode11Positive});
SwapReg n({"libduel_eng.OtherOccupiedThenContextDelegate", "libduel_eng",
           offsetOf(0x09E852E4), otherOccupiedThenContextDelegate});
SwapReg o({"libduel_eng.SourceGate190BCNonzero", "libduel_eng",
           offsetOf(0x09E854BC), sourceGate190BCNonzero});
} // namespace

/* EU saved-context delegation and player/selection query contracts. */
#include "callback_frame.h"
#include "next_callbacks.h"
#include "pair_query_frame.h"
#include "player_gates.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace players = duel_eng::player_gates;
namespace select_fn {
constexpr uint32_t ContextOwner = offsetOf(0x09EB4C80),
                   Delegate103F4 = offsetOf(0x09E7BBF4);
constexpr uint32_t Delegate15BE0 = offsetOf(0x09E813E0),
                   FillPair = offsetOf(0x09EE3EFC);
constexpr uint32_t GateB6DC = offsetOf(0x09E76EDC),
                   OtherQuery = offsetOf(0x09F4DE28);
constexpr uint32_t SourceGate = offsetOf(0x09E81394),
                   ZoneCardQuery = offsetOf(0x09F465C0);
constexpr uint32_t Query677A4 = offsetOf(0x09ED2FA4),
                   SourceQuery = offsetOf(0x09F55BBC);
constexpr uint32_t FilterQuery = offsetOf(0x09F4DC3C),
                   OwnerQuery = offsetOf(0x09E715EC);
constexpr uint32_t OtherThreshold = offsetOf(0x09F4EE6C),
                   Gate11234 = offsetOf(0x09E7CA34);
constexpr uint32_t LocateCard = offsetOf(0x09E71218),
                   CurrentDescriptor = offsetOf(0x09EB2B34);
constexpr uint32_t ImportedQuery = offsetOf(0x09F67928),
                   LowLifeQuery = offsetOf(0x09F24428);
constexpr uint32_t FlagQuery = offsetOf(0x09F43ADC),
                   SelectQuery = offsetOf(0x09E71C6C);
constexpr uint32_t ResolveQuery = offsetOf(0x09F5A204);
} // namespace select_fn
constexpr uint32_t kFilterFC2F0 = offsetOf(0x09F67AF0);
struct PlayerQueryFields {
  uint8_t unknown00[0xF8];
  uint16_t unknownF8;
};
static_assert(offsetof(PlayerQueryFields, unknownF8) == 0xF8);
static_assert(sizeof(PlayerQueryFields) == 0xFA);
uint32_t multiplyOwnerStride(SwapCtx &x, uint32_t owner) {
  x.c->hi = 0;
  x.c->lo = owner * kPlayerRecordStride;
  return x.c->lo;
}
/** Null second context rejects. Require a nonzero +49480(first,ownOwner),
 * then delegate +103F4 on the saved pair, returning its complete raw result. */
void ownQueryThenSavedPairDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.c->r[16] = second;
  x.c->r[17] = context;
  if (!second)
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E7BEC4));
  if (!ctx::pair(x, select_fn::ContextOwner, context, x.c->r[2] & 1u))
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E7BED8));
  ctx::pair(x, select_fn::Delegate103F4, context, second);
}
/** As above, query the opposite owner instead, retaining r2=1/r3=owner
 * at that boundary. The final delegate still receives the original pair. */
void otherQueryThenSavedPairDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.c->r[16] = second;
  x.c->r[17] = context;
  if (!second)
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E7BF2C));
  if (!ctx::pair(x, select_fn::ContextOwner, context, 1u - x.c->r[3]))
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E7BF40));
  ctx::pair(x, select_fn::Delegate103F4, context, second);
}
/** Null second context rejects. Require +15BE0 on original arguments,
 * then return raw +103F4(savedFirst,savedSecond), preserving saved s0/s1. */
void contextGateThenSavedPairDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.c->r[16] = second;
  x.c->r[17] = context;
  if (!second)
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E7BF88));
  if (!ctx::call(x, select_fn::Delegate15BE0))
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E7BF9C));
  ctx::pair(x, select_fn::Delegate103F4, context, second);
}
/** Null second context rejects. Fill a pair from that context into guest
 * frame+24, then select the new first-context owner's signed-negative word.
 * This function has a 32-byte frame, saved ra/s0 at +12/+8, and two outputs. */
void targetPairOwnAdjustmentNegative(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  PairQueryFrame frame(x);
  x.c->r[16] = context;
  if (!second)
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E7C304));
  ctx::pair(x, select_fn::FillPair, second, frame.outputAddress());
  x.ret(ctx::signedValue(frame.layout().results[ctx::owner(x, context)]) < 0);
}
/** Require +B6DC, then nonzero +E2628(otherOwner,1,1). The latter receives
 * masked owner in r2, unlike callbacks retaining the full source byte. */
void contextGateOtherMode11Nonzero(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E7C3DC));
  if (!ctx::call(x, select_fn::GateB6DC))
    return x.ret(0);
  x.ret(ctx::owner(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E7C3FC));
  x.ret(ctx::invoke(x, select_fn::OtherQuery, 1u - x.c->r[2], 1, 1, x.arg(3)) !=
        0);
}
/** Require source gate, then unsigned hand count >=6 for the reloaded owner.
 * Preserve native owner*stride HI/LO and r3 residues even without a later call.
 */
void sourceGateAndHandAtLeastSix(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E821C4));
  if (!ctx::call(x, select_fn::SourceGate))
    return x.ret(0);
  const auto owner = ctx::owner(x, context);
  x.c->r[4] = owner;
  x.c->r[3] = multiplyOwnerStride(x, owner);
  x.ret(players::record(x, owner).handCount >= 6);
}
/** Require +DADC0(owner,11,fullCardId) zero, then signed +677A4(context,
 * reloadedOwner) >=7. Both native calls see the full current source in r2. */
void zone11AbsentAndContextQuerySeven(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E824B8));
  if (ctx::invoke(x, select_fn::ZoneCardQuery, x.c->r[2] & 1u, 11,
                  ctx::card(x, context), x.arg(3)))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E824D4));
  x.ret(ctx::signedValue(
            ctx::pair(x, select_fn::Query677A4, context, x.c->r[2] & 1u)) >= 7);
}
/** Require unsigned hand count >=3, then signed +EA3BC(owner) <3.
 * Keep owner in r4/r5, hand count in r2, r1=0 and native stride residues
 * at the query. A hand-count failure leaves r1=1 and returns zero. */
void handAtLeastThreeAndSourceQueryBelowThree(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const auto owner = ctx::owner(x, x.arg(0));
  x.c->r[4] = owner;
  x.c->r[5] = owner;
  x.c->r[3] = multiplyOwnerStride(x, owner);
  x.ret(players::record(x, owner).handCount);
  x.c->r[1] = x.c->r[2] < 3;
  if (x.c->r[1])
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E82538));
  x.ret(ctx::signedValue(ctx::call(x, select_fn::SourceQuery)) < 3);
}
/** Require relocated filter and signed-positive owner query, then return
 * raw source gate on the original saved pair. Ownership reloads after filter.
 */
void filterAndPositiveOwnerThenSourceGate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = second;
  x.c->r[17] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E829EC));
  if (!ctx::pair(x, select_fn::FilterQuery, x.c->r[2] & 1u,
                 x.addr(kFilterFC2F0)))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E82A04));
  if (ctx::signedValue(ctx::first(x, select_fn::OwnerQuery, x.c->r[2] & 1u)) <=
      0)
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E82A1C));
  ctx::pair(x, select_fn::SourceGate, context, second);
}
/** Require nonzero +E366C(oppositeOwner), then inspect the reloaded owner's
 * unsigned unknownF8 halfword. Accept when its low 13-bit card field is zero.
 */
void otherThresholdAndPlayerF8Empty(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[3] = ctx::owner(x, context);
  x.c->r[16] = context;
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E82B08));
  if (!ctx::first(x, select_fn::OtherThreshold, 1u - x.c->r[3]))
    return x.ret(0);
  const auto owner = ctx::owner(x, context);
  x.c->r[4] = owner;
  x.c->r[3] = multiplyOwnerStride(x, owner);
  x.ret((x.at<PlayerQueryFields>(
              x.addr(players::kPlayerRecords + owner * kPlayerRecordStride))
             .unknownF8 &
         0x1FFFu) == 0);
}
/** Accept a nonzero owner gate or negative signed owner query immediately.
 * Otherwise require signed +49480(context,newOppositeOwner) >=2, preserving
 * r2=1/r3=owner setup. Each dependent query reloads the changed source. */
void ownerGateOrNegativeQueryOrOtherThreshold(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E82D10));
  if (ctx::first(x, select_fn::Gate11234, x.c->r[2] & 1u))
    return x.ret(1);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E82D28));
  if (ctx::signedValue(ctx::first(x, select_fn::OwnerQuery, x.c->r[2] & 1u)) <
      0)
    return x.ret(1);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E82D4C));
  x.ret(ctx::signedValue(ctx::pair(x, select_fn::ContextOwner, context,
                                   1u - x.c->r[3])) >= 2);
}
/** Require +5A18(owner,fullCardId,0) nonnegative, resolve the native current
 * descriptor pointer, then query its low 13-bit card id. Accept signed result
 * >=1801, retaining that comparison in r1. No host pointer replaces the guest.
 */
void selectedDescriptorQueryAtLeast1801(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E83780));
  if (ctx::signedValue(ctx::invoke(x, select_fn::LocateCard, x.c->r[2] & 1u,
                                   ctx::card(x, context), 0, x.arg(3))) < 0)
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E83790));
  const auto descriptor = ctx::call(x, select_fn::CurrentDescriptor);
  x.ret(ctx::card(x, descriptor));
  x.c->r[31] = x.addr(offsetOf(0x09E8379C));
  const auto result =
      ctx::first(x, select_fn::ImportedQuery, x.c->r[2] & 0x1FFFu);
  x.c->r[1] = ctx::signedValue(result) < 1801;
  x.ret(!x.c->r[1]);
}
/** Require signed own LP <4001, then +B8C28(owner,fullCardId,0,owner)
 * signed positive. Retain LP in r2, stride in r3/HI/LO, and r1=1 at the call.
 */
void lowLifeCardQueryPositive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  const auto owner = ctx::owner(x, context);
  x.c->r[5] = owner;
  x.c->r[7] = owner;
  x.c->r[3] = multiplyOwnerStride(x, owner);
  x.ret(players::record(x, owner).lifePoints);
  x.c->r[1] = ctx::signedValue(x.c->r[2]) < 4001;
  if (!x.c->r[1])
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E83B6C));
  x.ret(ctx::signedValue(ctx::invoke(x, select_fn::LowLifeQuery, owner,
                                     ctx::card(x, context), 0, owner)) > 0);
}
/** Reject player-state flag bit 17, otherwise return unsigned nonzero
 * +D82DC(owner,owner). Preserve r2=0 and native multiply residues at that call.
 */
void playerFlag17ClearAndQuery(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const auto owner = ctx::owner(x, x.arg(0));
  x.c->r[4] = owner;
  x.c->r[5] = owner;
  x.c->r[3] = multiplyOwnerStride(x, owner);
  x.ret((x.at<DuelPlayerStateFlags>(
              x.addr(players::kPlayerRecords + owner * kPlayerRecordStride))
             .flags >>
         17) &
        1u);
  if (x.c->r[2])
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E83D00));
  x.ret(ctx::call(x, select_fn::FlagQuery) != 0);
}
/** Select +646C(context,owner,UINT_MAX,0). Negative rejects in both r2/r3.
 * Otherwise resolve +EEA04(newOwner,selection) and require signed >=1300,
 * returning the final boolean in both r2 and r3. */
void selectedOwnerQueryAtLeast1300(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E84880));
  const auto selected = ctx::invoke(x, select_fn::SelectQuery, context,
                                    x.c->r[2] & 1u, UINT32_MAX, 0);
  x.c->r[3] = ctx::signedValue(selected) >= 0;
  if (!x.c->r[3])
    return x.ret(0);
  x.c->r[3] = ctx::source(x, context);
  x.c->r[31] = x.addr(offsetOf(0x09E848A0));
  const auto result =
      ctx::pair(x, select_fn::ResolveQuery, x.c->r[3] & 1u, selected);
  x.c->r[3] = ctx::signedValue(result) >= 1300;
  x.ret(x.c->r[3]);
}

SwapReg reg0({"libduel_eng.OwnQueryThenSavedPairDelegate", "libduel_eng",
              offsetOf(0x09E7BE94), ownQueryThenSavedPairDelegate});
SwapReg reg1({"libduel_eng.OtherQueryThenSavedPairDelegate", "libduel_eng",
              offsetOf(0x09E7BEF4), otherQueryThenSavedPairDelegate});
SwapReg reg2({"libduel_eng.ContextGateThenSavedPairDelegate", "libduel_eng",
              offsetOf(0x09E7BF5C), contextGateThenSavedPairDelegate});
SwapReg reg3({"libduel_eng.TargetPairOwnAdjustmentNegative", "libduel_eng",
              offsetOf(0x09E7C2DC), targetPairOwnAdjustmentNegative});
SwapReg reg4({"libduel_eng.ContextGateOtherMode11Nonzero", "libduel_eng",
              offsetOf(0x09E7C3C8), contextGateOtherMode11Nonzero});
SwapReg reg5({"libduel_eng.SourceGateAndHandAtLeastSix", "libduel_eng",
              offsetOf(0x09E821B0), sourceGateAndHandAtLeastSix});
SwapReg reg6({"libduel_eng.Zone11AbsentAndContextQuerySeven", "libduel_eng",
              offsetOf(0x09E82494), zone11AbsentAndContextQuerySeven});
SwapReg reg7({"libduel_eng.HandAtLeastThreeAndSourceQueryBelowThree",
              "libduel_eng", offsetOf(0x09E824EC),
              handAtLeastThreeAndSourceQueryBelowThree});
SwapReg reg8({"libduel_eng.FilterAndPositiveOwnerThenSourceGate", "libduel_eng",
              offsetOf(0x09E829C0), filterAndPositiveOwnerThenSourceGate});
SwapReg reg9({"libduel_eng.OtherThresholdAndPlayerF8Empty", "libduel_eng",
              offsetOf(0x09E82AE4), otherThresholdAndPlayerF8Empty});
SwapReg reg10({"libduel_eng.OwnerGateOrNegativeQueryOrOtherThreshold",
               "libduel_eng", offsetOf(0x09E82CF4),
               ownerGateOrNegativeQueryOrOtherThreshold});
SwapReg reg11({"libduel_eng.SelectedDescriptorQueryAtLeast1801", "libduel_eng",
               offsetOf(0x09E83764), selectedDescriptorQueryAtLeast1801});
SwapReg reg12({"libduel_eng.LowLifeCardQueryPositive", "libduel_eng",
               offsetOf(0x09E83B1C), lowLifeCardQueryPositive});
SwapReg reg13({"libduel_eng.PlayerFlag17ClearAndQuery", "libduel_eng",
               offsetOf(0x09E83CB4), playerFlag17ClearAndQuery});
SwapReg reg14({"libduel_eng.SelectedOwnerQueryAtLeast1300", "libduel_eng",
               offsetOf(0x09E8485C), selectedOwnerQueryAtLeast1300});
} // namespace

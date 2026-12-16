/* EU selection, descriptor and owner-threshold chains. */
#include "callback_frame.h"
#include "next_callbacks.h"
#include "player_gates.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace players = duel_eng::player_gates;
namespace threshold_fn {
constexpr uint32_t Select = offsetOf(0x09E71C6C),
                   Resolve = offsetOf(0x09F5A204);
constexpr uint32_t SourceGate = offsetOf(0x09E81394),
                   CardFilter = offsetOf(0x09F4C490);
constexpr uint32_t OwnerQuery = offsetOf(0x09E715EC),
                   CardQuery = offsetOf(0x09F24428);
constexpr uint32_t ContextQuery = offsetOf(0x09EB4918),
                   SourceQuery = offsetOf(0x09F55BBC);
constexpr uint32_t LocateCard = offsetOf(0x09E71218),
                   Descriptor = offsetOf(0x09EB2B34);
constexpr uint32_t ImportedQuery = offsetOf(0x09F67900),
                   SerialQuery = offsetOf(0x09F46A38);
constexpr uint32_t Delegate15BE0 = offsetOf(0x09E813E0),
                   Count = offsetOf(0x09F4DB54);
constexpr uint32_t OwnerGate = offsetOf(0x09E9D5DC),
                   Query6064 = offsetOf(0x09E71864);
constexpr uint32_t Gate6B2C = offsetOf(0x09E7232C),
                   OtherQuery = offsetOf(0x09F4DE28);
constexpr uint32_t ContextOwner = offsetOf(0x09EB4C80),
                   CardIndexQuery = offsetOf(0x09F4B01C);
constexpr uint32_t OwnerCardQuery = offsetOf(0x09E726F0);
} // namespace threshold_fn
constexpr uint32_t kFilterCard5134 = 5134, kQueryCard4837 = 4837;
/** Select on context/owner with -1,0, rejecting negative. Resolve the saved
 * selection for the reloaded owner; only signed results below 1300 proceed
 * to source gate on the original pair. Final boolean lives in r2 and r3. */
void selectedBelow1300ThenSourceGate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = second;
  x.c->r[17] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E84A0C));
  const auto selection = ctx::invoke(x, threshold_fn::Select, context,
                                     x.c->r[2] & 1u, UINT32_MAX, 0);
  x.c->r[3] = ctx::signedValue(selection) >= 0;
  if (!x.c->r[3])
    return x.ret(0);
  x.c->r[3] = ctx::source(x, context);
  x.c->r[31] = x.addr(offsetOf(0x09E84A2C));
  const auto value =
      ctx::pair(x, threshold_fn::Resolve, x.c->r[3] & 1u, selection);
  x.c->r[3] = ctx::signedValue(value) < 1300;
  if (!x.c->r[3])
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E84A44));
  x.c->r[3] = ctx::pair(x, threshold_fn::SourceGate, context, second) != 0;
  x.ret(x.c->r[3]);
}
/** Group zero returns raw source gate; other groups compare unsigned deck
 * count <20. Nonzero-group path retains owner and record-stride residues. */
void sourceGroupGateOrDeckBelowTwenty(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  x.ret((ctx::sourceHigh(x, context) >> 4) & 3u);
  if (!x.c->r[2]) {
    x.c->r[31] = x.addr(offsetOf(0x09E84B5C));
    ctx::call(x, threshold_fn::SourceGate);
    return;
  }
  const auto owner = ctx::owner(x, context);
  x.c->r[4] = owner;
  x.c->hi = 0;
  x.c->lo = owner * kPlayerRecordStride;
  x.c->r[3] = x.c->lo;
  x.ret(players::record(x, owner).deckCount < 20);
}
/** Require +E0C90(owner,5134,-1) zero and owner query signed <=0, then
 * return raw source gate on the saved pair. Ownership reloads after filter. */
void card5134AbsentAndOwnerNonpositiveSourceGate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[17] = context;
  x.c->r[16] = second;
  x.c->r[31] = x.addr(offsetOf(0x09E84EC8));
  if (ctx::invoke(x, threshold_fn::CardFilter, x.c->r[2] & 1u, kFilterCard5134,
                  UINT32_MAX, x.arg(3)))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E84EE0));
  if (ctx::signedValue(
          ctx::first(x, threshold_fn::OwnerQuery, x.c->r[2] & 1u)) > 0)
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E84EF8));
  ctx::pair(x, threshold_fn::SourceGate, context, second);
}
/** Require negative owner query, then compare signed +B8C28(owner,card,0)
 * against +49118(context). Save the first raw value in s0 before the latter
 * call. Accept first >= second, retaining context until the native save point.
 */
void negativeOwnerAndCardValueAtLeastContextValue(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E84F28));
  if (ctx::signedValue(
          ctx::first(x, threshold_fn::OwnerQuery, x.c->r[2] & 1u)) >= 0)
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E84F48));
  const auto first = ctx::invoke(x, threshold_fn::CardQuery, x.c->r[2] & 1u,
                                 ctx::card(x, context), 0, x.arg(3));
  x.c->r[16] = first;
  x.c->r[31] = x.addr(offsetOf(0x09E84F54));
  x.ret(ctx::signedValue(first) >=
        ctx::signedValue(ctx::first(x, threshold_fn::ContextQuery, context)));
}
/** Require unsigned hand count below three, then +EA3BC(owner) exactly
 * zero. The query sees owner in r4/r5, hand count in r2 and r1=1. */
void handBelowThreeAndSourceQueryZero(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const auto owner = ctx::owner(x, x.arg(0));
  x.c->r[4] = owner;
  x.c->r[5] = owner;
  x.c->hi = 0;
  x.c->lo = owner * kPlayerRecordStride;
  x.c->r[3] = x.c->lo;
  x.ret(players::record(x, owner).handCount);
  x.c->r[1] = x.c->r[2] < 3;
  if (!x.c->r[1])
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E84FB8));
  x.ret(ctx::call(x, threshold_fn::SourceQuery) == 0);
}
/** Nonnegative +5A18(owner,fullCardId,0) permits a native current-descriptor
 * lookup. Query its low 13-bit card id and require signed result >=5. */
void selectedDescriptorQueryAtLeastFive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E84FE8));
  if (ctx::signedValue(ctx::invoke(x, threshold_fn::LocateCard, x.c->r[2] & 1u,
                                   ctx::card(x, context), 0, x.arg(3))) < 0)
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E84FF8));
  const auto descriptor = ctx::call(x, threshold_fn::Descriptor);
  x.ret(ctx::card(x, descriptor));
  x.c->r[31] = x.addr(offsetOf(0x09E85004));
  x.ret(ctx::signedValue(ctx::first(x, threshold_fn::ImportedQuery,
                                    x.c->r[2] & 0x1FFFu)) >= 5);
}
/** Query the physical serial bits 6..14 and full card halfword. Signed
 * result <3 routes to raw saved-pair delegate; otherwise require opposite
 * occupied count >=2. Preserve r1 and shifted serial word at call boundaries.
 */
void serialQueryThenDelegateOrOtherCount(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.c->r[16] = second;
  x.c->r[17] = context;
  x.ret(uint32_t(x.at<ctx::SourceHeader>(context).serialFlags) << 17);
  x.c->r[31] = x.addr(offsetOf(0x09E85534));
  const auto value = ctx::pair(x, threshold_fn::SerialQuery, x.c->r[2] >> 23,
                               ctx::card(x, context));
  x.c->r[1] = ctx::signedValue(value) < 3;
  if (x.c->r[1]) {
    x.c->r[31] = x.addr(offsetOf(0x09E8554C));
    ctx::pair(x, threshold_fn::Delegate15BE0, context, second);
    return;
  }
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E85564));
  x.ret(ctx::signedValue(ctx::first(x, threshold_fn::Count, 1u - x.c->r[3])) >=
        2);
}
/** Require owner gate, nonzero opposite count and +6064(owner,owner,-1,1,0)
 * signed >=1000. The final explicit zero is r8; r9-r11 remain live. */
void ownerGateOtherCountAndQuery1000(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E85A48));
  if (!ctx::first(x, threshold_fn::OwnerGate, x.c->r[2] & 1u))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E85A68));
  if (!ctx::first(x, threshold_fn::Count, 1u - x.c->r[3]))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  const auto owner = x.c->r[2] & 1u;
  x.c->r[31] = x.addr(offsetOf(0x09E85A90));
  x.ret(ctx::signedValue(x.callLocal(threshold_fn::Query6064, owner, owner,
                                     UINT32_MAX, 1, 0, x.arg(5), x.arg(6),
                                     x.arg(7))) >= 1000);
}
/** Query +49118(context,owner) while s0 retains the original opposite
 * player's guest record. Accept wrapped result*500 >= that record's signed
 * LP after the call. Preserve native (result*31*4) r4 scratch and LP in r3. */
void contextValueCostAtLeastSavedOtherLife(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  const auto owner = ctx::owner(x, context), other = 1u - owner;
  x.c->r[5] = owner;
  x.c->hi = 0;
  x.c->lo = other * kPlayerRecordStride;
  x.c->r[3] = x.c->lo;
  x.ret(x.addr(players::kPlayerRecords));
  x.c->r[16] = x.addr(players::kPlayerRecords + other * kPlayerRecordStride);
  x.c->r[31] = x.addr(offsetOf(0x09E85E40));
  const auto value = ctx::call(x, threshold_fn::ContextQuery);
  x.c->r[3] = players::record(x, other).lifePoints;
  x.c->r[4] = value * 124u;
  x.ret(ctx::signedValue(value * 500u) >= ctx::signedValue(x.c->r[3]));
}
/** Opposite LP below 1201 accepts without counting and leaves r2=1.
 * Otherwise require own signed occupied count >=3. Keep r3=opposite LP,
 * r5=opposite record offset and r1 from the signed LP comparison. */
void lowOtherLifeOrThreeOwnOccupied(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const auto owner = ctx::owner(x, x.arg(0)), other = 1u - owner;
  x.c->r[4] = owner;
  x.ret(1);
  x.c->hi = 0;
  x.c->lo = other * kPlayerRecordStride;
  x.c->r[5] = x.c->lo;
  x.c->r[3] = players::record(x, other).lifePoints;
  x.c->r[1] = ctx::signedValue(x.c->r[3]) < 1201;
  if (x.c->r[1])
    return;
  x.c->r[31] = x.addr(offsetOf(0x09E85F14));
  x.ret(ctx::signedValue(ctx::call(x, threshold_fn::Count)) >= 3);
}
/** Require owner gate, opposite count below two signed, then rejection by
 * +6B2C(context,newOtherOwner,0). Each dependent source access reloads owner.
 */
void ownerGateOtherCountBelowTwoAndMode0Rejected(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E8616C));
  if (!ctx::first(x, threshold_fn::OwnerGate, x.c->r[2] & 1u))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E8618C));
  if (ctx::signedValue(ctx::first(x, threshold_fn::Count, 1u - x.c->r[3])) >= 2)
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E861B8));
  x.ret(ctx::invoke(x, threshold_fn::Gate6B2C, context, 1u - x.c->r[3], 0,
                    x.arg(3)) == 0);
}
/** Require +E2628(otherOwner,0,1) nonzero and then +49480(context,
 * newOtherOwner) nonzero. Preserve masked r2 first and r2=1/r3=owner second. */
void otherMode01AndContextOtherNonzero(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::owner(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E863E4));
  if (!ctx::invoke(x, threshold_fn::OtherQuery, 1u - x.c->r[2], 0, 1, x.arg(3)))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E86408));
  x.ret(ctx::pair(x, threshold_fn::ContextOwner, context, 1u - x.c->r[3]) != 0);
}
/** Require +DF81C(owner,4837) nonnegative and +6EF0(newOwner,4837) zero,
 * then signed wrapped sum of own occupied count and +EA3BC(newOwner) >=3.
 * Save count in s0 only after the next source read, retaining native timing. */
void card4837QueriesAndCombinedCountThree(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E8689C));
  if (ctx::signedValue(ctx::pair(x, threshold_fn::CardIndexQuery,
                                 x.c->r[2] & 1u, kQueryCard4837)) < 0)
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E868B8));
  if (ctx::pair(x, threshold_fn::OwnerCardQuery, x.c->r[2] & 1u,
                kQueryCard4837))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E868D0));
  const auto count = ctx::first(x, threshold_fn::Count, x.c->r[2] & 1u);
  x.c->r[3] = ctx::source(x, context);
  x.c->r[16] = count;
  x.c->r[31] = x.addr(offsetOf(0x09E868E0));
  const auto value = ctx::first(x, threshold_fn::SourceQuery, x.c->r[3] & 1u);
  x.ret(ctx::signedValue(count + value) >= 3);
}
/** Require owner gate and signed-positive owner query, then opposite
 * occupied count >=3. First gate is unsigned nonzero; the middle is signed. */
void ownerGatePositiveQueryAndThreeOtherOccupied(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E86A90));
  if (!ctx::first(x, threshold_fn::OwnerGate, x.c->r[2] & 1u))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E86AA8));
  if (ctx::signedValue(
          ctx::first(x, threshold_fn::OwnerQuery, x.c->r[2] & 1u)) <= 0)
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E86AC8));
  x.ret(ctx::signedValue(ctx::first(x, threshold_fn::Count, 1u - x.c->r[3])) >=
        3);
}
/** Negative owner query accepts immediately; otherwise return nonzero
 * +6B2C(context,newOtherOwner,0), preserving r2=1/r3=owner at the final call.
 */
void negativeOwnerQueryOrMode0Accepted(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E86BE0));
  if (ctx::signedValue(
          ctx::first(x, threshold_fn::OwnerQuery, x.c->r[2] & 1u)) < 0)
    return x.ret(1);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E86C08));
  x.ret(ctx::invoke(x, threshold_fn::Gate6B2C, context, 1u - x.c->r[3], 0,
                    x.arg(3)) != 0);
}

SwapReg reg0({"libduel_eng.SelectedBelow1300ThenSourceGate", "libduel_eng",
              offsetOf(0x09E849E0), selectedBelow1300ThenSourceGate});
SwapReg reg1({"libduel_eng.SourceGroupGateOrDeckBelowTwenty", "libduel_eng",
              offsetOf(0x09E84B38), sourceGroupGateOrDeckBelowTwenty});
SwapReg reg2({"libduel_eng.Card5134AbsentAndOwnerNonpositiveSourceGate",
              "libduel_eng", offsetOf(0x09E84E9C),
              card5134AbsentAndOwnerNonpositiveSourceGate});
SwapReg reg3({"libduel_eng.NegativeOwnerAndCardValueAtLeastContextValue",
              "libduel_eng", offsetOf(0x09E84F0C),
              negativeOwnerAndCardValueAtLeastContextValue});
SwapReg reg4({"libduel_eng.HandBelowThreeAndSourceQueryZero", "libduel_eng",
              offsetOf(0x09E84F6C), handBelowThreeAndSourceQueryZero});
SwapReg reg5({"libduel_eng.SelectedDescriptorQueryAtLeastFive", "libduel_eng",
              offsetOf(0x09E84FCC), selectedDescriptorQueryAtLeastFive});
SwapReg reg6({"libduel_eng.SerialQueryThenDelegateOrOtherCount", "libduel_eng",
              offsetOf(0x09E85508), serialQueryThenDelegateOrOtherCount});
SwapReg reg7({"libduel_eng.OwnerGateOtherCountAndQuery1000", "libduel_eng",
              offsetOf(0x09E85A2C), ownerGateOtherCountAndQuery1000});
SwapReg reg8({"libduel_eng.ContextValueCostAtLeastSavedOtherLife",
              "libduel_eng", offsetOf(0x09E85E04),
              contextValueCostAtLeastSavedOtherLife});
SwapReg reg9({"libduel_eng.LowOtherLifeOrThreeOwnOccupied", "libduel_eng",
              offsetOf(0x09E85EC0), lowOtherLifeOrThreeOwnOccupied});
SwapReg reg10({"libduel_eng.OwnerGateOtherCountBelowTwoAndMode0Rejected",
               "libduel_eng", offsetOf(0x09E86150),
               ownerGateOtherCountBelowTwoAndMode0Rejected});
SwapReg reg11({"libduel_eng.OtherMode01AndContextOtherNonzero", "libduel_eng",
               offsetOf(0x09E863BC), otherMode01AndContextOtherNonzero});
SwapReg reg12({"libduel_eng.Card4837QueriesAndCombinedCountThree",
               "libduel_eng", offsetOf(0x09E8687C),
               card4837QueriesAndCombinedCountThree});
SwapReg reg13({"libduel_eng.OwnerGatePositiveQueryAndThreeOtherOccupied",
               "libduel_eng", offsetOf(0x09E86A74),
               ownerGatePositiveQueryAndThreeOtherOccupied});
SwapReg reg14({"libduel_eng.NegativeOwnerQueryOrMode0Accepted", "libduel_eng",
               offsetOf(0x09E86BC4), negativeOwnerQueryOrMode0Accepted});
} // namespace

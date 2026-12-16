/* EU bounded zone scans and related owner/context query gates. */
#include "callback_frame.h"
#include "next_callbacks.h"
#include "player_gates.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace players = duel_eng::player_gates;
namespace scan_fn {
constexpr uint32_t ContextZone = offsetOf(0x09EB471C),
                   ResolveZone = offsetOf(0x09F5A284);
constexpr uint32_t CardQuery = offsetOf(0x09F24428),
                   OtherMode = offsetOf(0x09F4EE7C);
constexpr uint32_t Count = offsetOf(0x09F4DB54),
                   SourceGate = offsetOf(0x09E81394);
constexpr uint32_t SourceCount = offsetOf(0x09F4D840),
                   CardFilter = offsetOf(0x09F55A98);
constexpr uint32_t OwnerQuery = offsetOf(0x09E715EC),
                   OwnerGate = offsetOf(0x09E9D5DC);
constexpr uint32_t ZoneQuery = offsetOf(0x09F506D0),
                   Select = offsetOf(0x09E71C6C);
constexpr uint32_t Resolve = offsetOf(0x09F5A204),
                   OtherThreshold = offsetOf(0x09F4EE6C);
constexpr uint32_t OtherCardFilter = offsetOf(0x09F4C490),
                   Delegate15C1C = offsetOf(0x09E8141C);
constexpr uint32_t ModeGate = offsetOf(0x09E7232C),
                   ContextOwner = offsetOf(0x09EB4C80);
constexpr uint32_t ContextValue = offsetOf(0x09EB47D8),
                   Query12214 = offsetOf(0x09E7DA14);
constexpr uint32_t Delegate15BE0 = offsetOf(0x09E813E0),
                   Query1478 = offsetOf(0x09E6CC78);
} // namespace scan_fn
constexpr uint32_t kZoneCount = 5, kCard5792 = 5792, kCard6346 = 6346,
                   kCard6292 = 6292;
constexpr uint32_t kFirstOtherCard = 5652, kSecondOtherCard = 6082,
                   kExcludedCard6540 = 6540;
/** Scan five indices in order. Nonzero +48F1C(context,owner,index) permits
 * +EEA84(newOwner,index), then +B8C28(newOwner,fullCardId,resolvedIndex).
 * Return one on first nonzero final result; otherwise exhaust all five.
 * Reload source between calls and preserve index in s0, context in s1. */
void anyZoneResolvedCardQueryNonzero(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<2> frame(x);
  x.c->r[17] = context;
  x.c->r[16] = 0;
  for (uint32_t index = 0; index < kZoneCount; ++index) {
    x.ret(ctx::source(x, context));
    x.c->r[31] = x.addr(offsetOf(0x09E82704));
    const auto candidate = ctx::invoke(x, scan_fn::ContextZone, context,
                                       x.c->r[2] & 1u, index, x.arg(3));
    if (candidate) {
      x.ret(ctx::source(x, context));
      x.c->r[31] = x.addr(offsetOf(0x09E8271C));
      const auto resolved =
          ctx::pair(x, scan_fn::ResolveZone, x.c->r[2] & 1u, index);
      x.c->r[3] = ctx::source(x, context);
      x.c->r[31] = x.addr(offsetOf(0x09E82730));
      if (ctx::invoke(x, scan_fn::CardQuery, x.c->r[3] & 1u,
                      ctx::card(x, context), resolved, x.arg(3)))
        return x.ret(1);
    }
    x.c->r[16] = index + 1u;
  }
  x.ret(0);
}
/** Group zero returns raw source gate. Other groups require +E367C(other,
 * 1,0,0) zero and opposite occupied count exactly zero, reloading owner
 * between queries. Signed negatives remain nonzero for both rejection tests. */
void sourceGroupGateOrOtherModeAndCountZero(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret((ctx::sourceHigh(x, context) >> 4) & 3u);
  x.c->r[16] = context;
  if (!x.c->r[2]) {
    x.c->r[31] = x.addr(offsetOf(0x09E828B0));
    ctx::call(x, scan_fn::SourceGate);
    return;
  }
  x.ret(ctx::owner(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E8287C));
  if (ctx::invoke(x, scan_fn::OtherMode, 1u - x.c->r[2], 1, 0, 0))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E8289C));
  x.ret(ctx::first(x, scan_fn::Count, 1u - x.c->r[3]) == 0);
}
/** Accept nonzero source count for card 5792 immediately. Otherwise require
 * own occupied count nonzero, then accept card-6346 query nonzero or signed
 * owner query positive. Every dependent owner is reloaded after the callee. */
void source5792OrOccupiedAndCard6346OrPositiveOwner(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E835CC));
  if (ctx::pair(x, scan_fn::SourceCount, x.c->r[2] & 1u, kCard5792))
    return x.ret(1);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E835E4));
  if (!ctx::first(x, scan_fn::Count, x.c->r[2] & 1u))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E835FC));
  if (ctx::pair(x, scan_fn::CardFilter, x.c->r[2] & 1u, kCard6346))
    return x.ret(1);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E83614));
  x.ret(ctx::signedValue(ctx::first(x, scan_fn::OwnerQuery, x.c->r[2] & 1u)) >
        0);
}
/** Require owner gate, then query all five zones with +E4ED0(owner,index,1)
 * and sum complete results modulo 2^32, without early exit. Accept signed
 * sum >=2. s2 holds context, s0 holds sum and s1 holds the next zone index.
 * The final loop comparison leaves r1=0, including wraparound sum cases. */
void ownerGateFiveZoneSumAtLeastTwo(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<3> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[18] = context;
  x.c->r[16] = 0;
  x.c->r[31] = x.addr(offsetOf(0x09E83ED4));
  if (!ctx::first(x, scan_fn::OwnerGate, x.c->r[2] & 1u))
    return x.ret(0);
  x.c->r[17] = 0;
  for (uint32_t index = 0; index < kZoneCount; ++index) {
    x.ret(ctx::source(x, context));
    x.c->r[31] = x.addr(offsetOf(0x09E83EF8));
    const auto value =
        ctx::invoke(x, scan_fn::ZoneQuery, x.c->r[2] & 1u, index, 1, x.arg(3));
    x.c->r[17] = index + 1u;
    x.c->r[1] = (index + 1u) < kZoneCount;
    x.c->r[16] += value;
  }
  x.ret(ctx::signedValue(x.c->r[16]) >= 2);
}
/** Require negative owner query, nonnegative opposite-side selection,
 * then signed opposite-owner resolution >=1300. The final boolean is in
 * both r2/r3; the resolution sees r2=current owner and r3=1. */
void negativeOwnerAndOtherSelectionAtLeast1300(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E84A7C));
  if (ctx::signedValue(ctx::first(x, scan_fn::OwnerQuery, x.c->r[2] & 1u)) >= 0)
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E84AA8));
  const auto selected =
      ctx::invoke(x, scan_fn::Select, context, 1u - x.c->r[3], UINT32_MAX, 0);
  x.c->r[3] = ctx::signedValue(selected) >= 0;
  if (!x.c->r[3])
    return x.ret(0);
  x.ret(ctx::owner(x, context));
  x.c->r[3] = 1;
  x.c->r[31] = x.addr(offsetOf(0x09E84AD0));
  const auto value = ctx::pair(x, scan_fn::Resolve, 1u - x.c->r[2], selected);
  x.c->r[3] = ctx::signedValue(value) >= 1300;
  x.ret(x.c->r[3]);
}
/** Opposite LP below 2401 accepts immediately. Otherwise accept nonzero
 * own card-6292 query or signed-positive opposite threshold query. Preserve
 * r2=1 and multiply residues at the first card-query boundary. */
void lowOtherLifeOrCard6292OrOtherPositive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  const auto owner = ctx::owner(x, context), other = 1u - owner;
  x.c->r[4] = owner;
  x.ret(1);
  x.c->hi = 0;
  x.c->lo = other * kPlayerRecordStride;
  x.c->r[5] = x.c->lo;
  x.c->r[3] = players::record(x, other).lifePoints;
  x.c->r[1] = ctx::signedValue(x.c->r[3]) < 2401;
  if (x.c->r[1])
    return;
  x.c->r[31] = x.addr(offsetOf(0x09E85394));
  if (ctx::pair(x, scan_fn::CardFilter, owner, kCard6292))
    return x.ret(1);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E853B4));
  x.ret(ctx::signedValue(
            ctx::first(x, scan_fn::OtherThreshold, 1u - x.c->r[3])) > 0);
}
/** Both opposite-owner +E0C90 filters, cards 5652 then 6082 with -1,
 * must return zero before raw +15C1C(savedPair). Each filter reloads owner;
 * nonzero negatives also reject and never reach the delegate. */
void otherCard5652And6082AbsentThenDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.c->r[3] = ctx::owner(x, context);
  x.c->r[16] = second;
  x.c->r[17] = context;
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E86368));
  if (ctx::invoke(x, scan_fn::OtherCardFilter, 1u - x.c->r[3], kFirstOtherCard,
                  UINT32_MAX, x.arg(3)))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E86390));
  if (ctx::invoke(x, scan_fn::OtherCardFilter, 1u - x.c->r[3], kSecondOtherCard,
                  UINT32_MAX, x.arg(3)))
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E863A8));
  ctx::pair(x, scan_fn::Delegate15C1C, context, second);
}
/** Require own card-6540 query zero, then accept mode-one gate or signed
 * opposite context-owner query >=2. Mode-one call retains previous r3 and
 * masked owner in r2; fallback call instead has r2=1/r3=new owner. */
void card6540AbsentAndMode1OrOtherThreshold(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E86CBC));
  if (ctx::pair(x, scan_fn::CardFilter, x.c->r[2] & 1u, kExcludedCard6540))
    return x.ret(0);
  x.ret(ctx::owner(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E86CE0));
  if (ctx::invoke(x, scan_fn::ModeGate, context, 1u - x.c->r[2], 1, x.arg(3)))
    return x.ret(1);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E86D04));
  x.ret(ctx::signedValue(
            ctx::pair(x, scan_fn::ContextOwner, context, 1u - x.c->r[3])) >= 2);
}
/** Accept mode-one gate or signed opposite-context query >=2, preserving
 * incoming r3 at the first call and reloading owner before the fallback.
 * A negative nonzero mode-gate result is acceptance. */
void mode1OrOtherContextThreshold(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.ret(ctx::owner(x, context));
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E86D40));
  if (ctx::invoke(x, scan_fn::ModeGate, context, 1u - x.c->r[2], 1, x.arg(3)))
    return x.ret(1);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E86D64));
  x.ret(ctx::signedValue(
            ctx::pair(x, scan_fn::ContextOwner, context, 1u - x.c->r[3])) >= 2);
}
/** Derive a context value and require +12214(newOwner,value,1) nonnegative.
 * On success return raw +15BE0 on the saved original pair. r3 retains the
 * full reloaded source and r2 retains the context value at the middle call. */
void contextValueQueryNonnegativeThenDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.c->r[16] = second;
  x.c->r[17] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E86ED0));
  const auto value = ctx::call(x, scan_fn::ContextValue);
  x.c->r[3] = ctx::source(x, context);
  x.c->r[31] = x.addr(offsetOf(0x09E86EE4));
  if (ctx::signedValue(ctx::invoke(x, scan_fn::Query12214, x.c->r[3] & 1u,
                                   value, 1, x.arg(3))) < 0)
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E86EFC));
  ctx::pair(x, scan_fn::Delegate15BE0, context, second);
}
/** Require signed +1478(owner,-1,0) >=2000, setting r1 from that comparison,
 * then return raw +15C1C on the saved pair. Source stays full in initial r2. */
void ownerQuery2000ThenSavedPairDelegate(SwapCtx &x) {
  const auto context = x.arg(0), second = x.arg(1);
  CallbackFrame<2> frame(x);
  x.ret(ctx::source(x, context));
  x.c->r[17] = context;
  x.c->r[16] = second;
  x.c->r[31] = x.addr(offsetOf(0x09E871C0));
  const auto value = ctx::invoke(x, scan_fn::Query1478, x.c->r[2] & 1u,
                                 UINT32_MAX, 0, x.arg(3));
  x.c->r[1] = ctx::signedValue(value) < 2000;
  if (x.c->r[1])
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E871DC));
  ctx::pair(x, scan_fn::Delegate15C1C, context, second);
}

SwapReg reg0({"libduel_eng.AnyZoneResolvedCardQueryNonzero", "libduel_eng",
              offsetOf(0x09E826D8), anyZoneResolvedCardQueryNonzero});
SwapReg reg1({"libduel_eng.SourceGroupGateOrOtherModeAndCountZero",
              "libduel_eng", offsetOf(0x09E82840),
              sourceGroupGateOrOtherModeAndCountZero});
SwapReg reg2({"libduel_eng.Source5792OrOccupiedAndCard6346OrPositiveOwner",
              "libduel_eng", offsetOf(0x09E835AC),
              source5792OrOccupiedAndCard6346OrPositiveOwner});
SwapReg reg3({"libduel_eng.OwnerGateFiveZoneSumAtLeastTwo", "libduel_eng",
              offsetOf(0x09E83EAC), ownerGateFiveZoneSumAtLeastTwo});
SwapReg reg4({"libduel_eng.NegativeOwnerAndOtherSelectionAtLeast1300",
              "libduel_eng", offsetOf(0x09E84A60),
              negativeOwnerAndOtherSelectionAtLeast1300});
SwapReg reg5({"libduel_eng.LowOtherLifeOrCard6292OrOtherPositive",
              "libduel_eng", offsetOf(0x09E85338),
              lowOtherLifeOrCard6292OrOtherPositive});
SwapReg reg6({"libduel_eng.OtherCard5652And6082AbsentThenDelegate",
              "libduel_eng", offsetOf(0x09E86334),
              otherCard5652And6082AbsentThenDelegate});
SwapReg reg7({"libduel_eng.Card6540AbsentAndMode1OrOtherThreshold",
              "libduel_eng", offsetOf(0x09E86C9C),
              card6540AbsentAndMode1OrOtherThreshold});
SwapReg reg8({"libduel_eng.Mode1OrOtherContextThreshold", "libduel_eng",
              offsetOf(0x09E86D1C), mode1OrOtherContextThreshold});
SwapReg reg9({"libduel_eng.ContextValueQueryNonnegativeThenDelegate",
              "libduel_eng", offsetOf(0x09E86EB4),
              contextValueQueryNonnegativeThenDelegate});
SwapReg reg10({"libduel_eng.OwnerQuery2000ThenSavedPairDelegate", "libduel_eng",
               offsetOf(0x09E87194), ownerQuery2000ThenSavedPairDelegate});
} // namespace

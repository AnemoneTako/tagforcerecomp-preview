/* EU event, descriptor and hand-query caller contracts. */
#include "callback_frame.h"
#include "card_descriptor.h"
#include "next_callbacks.h"
#include "player_gates.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace players = duel_eng::player_gates;
namespace query_fn {
constexpr uint32_t OtherQuery = offsetOf(0x09F4DE28);
constexpr uint32_t IndexedQuery = offsetOf(0x09F67920);
constexpr uint32_t IndexedGate = offsetOf(0x09F67AC0);
constexpr uint32_t ContextPair = offsetOf(0x09E7B004);
constexpr uint32_t TargetContext = offsetOf(0x09E7B030);
constexpr uint32_t OwnerScan = offsetOf(0x09E780D0);
constexpr uint32_t DescriptorPair = offsetOf(0x09F0E8AC);
constexpr uint32_t ContextBytes = offsetOf(0x09EB471C);
constexpr uint32_t DescriptorQuery = offsetOf(0x09F4735C);
constexpr uint32_t HandQuery = offsetOf(0x09E6F1E0);
} // namespace query_fn
constexpr uint32_t kEvent3 = 3, kEvent22 = 22;
constexpr uint32_t kIndexedMinimum = 1500, kAcceptedCardId = 6588;
constexpr uint32_t kClassification22 = 22, kClassification23 = 23;
constexpr uint32_t kLowLifeLimit = 2501;
constexpr uint32_t kPending = 0x10CFB0;
struct PendingCodeView {
  uint32_t count;
  uint8_t unknown04[4];
  uint8_t code;
};
static_assert(offsetof(PendingCodeView, code) == 8);
struct PayloadIndex {
  uint8_t unknown00[20];
  uint16_t unknown20;
};
static_assert(offsetof(PayloadIndex, unknown20) == 20);
struct CardListHalfwords {
  uint16_t cardAndFlags, unknown02;
};
static_assert(sizeof(CardListHalfwords) == sizeof(DuelCardUidEntry));
uint32_t indexedCardWord(SwapCtx &x, uint32_t context) {
  const auto index = x.at<PayloadIndex>(context).unknown20 & kContextSerialMask;
  x.c->r[3] = index * sizeof(CardListHalfwords);
  return x.at<CardListHalfwords>(x.moved(kCardIdList, kModuleBase) + x.c->r[3])
      .cardAndFlags;
}
/** Only event three queries +E2628(oppositeOwner,1,0). Return a strictly
 * positive signed result, preserving the event in r3 and masked owner in r2
 * at the call. Other event codes reject without calling a helper. */
void event3OtherQueryPositive(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  x.c->r[3] = ctx::event(x, context);
  if (x.c->r[3] != kEvent3)
    return x.ret(0);
  x.ret(ctx::owner(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E78F8C));
  x.ret(ctx::signedValue(ctx::invoke(x, query_fn::OtherQuery, 1u - x.c->r[2], 1,
                                     0, x.arg(3))) > 0);
}
/** Only event 22 resolves payload's low nine bits in the shared card-id
 * list. Query the low 13-bit card id and require its signed result >=1500.
 * The raw list halfword remains r2 at the native imported-query boundary. */
void event22IndexedQueryAtLeast1500(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  x.c->r[3] = ctx::event(x, context);
  if (x.c->r[3] != kEvent22)
    return x.ret(0);
  const auto raw = indexedCardWord(x, context);
  x.ret(raw);
  x.c->r[31] = x.addr(offsetOf(0x09E79108));
  x.ret(ctx::signedValue(
            ctx::first(x, query_fn::IndexedQuery, raw & kDescriptorIdMask)) >=
        int32_t(kIndexedMinimum));
}
/** Resolve the same payload-indexed card id without an event condition.
 * Accept nonzero +FC2C0(cardId), or card id 6588 even when that query rejects.
 * s0 retains the masked id across the query and is restored from the frame. */
void indexedQueryOrCard6588(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  const auto raw = indexedCardWord(x, context);
  x.ret(raw);
  const auto id = raw & kDescriptorIdMask;
  x.c->r[16] = id;
  x.c->r[31] = x.addr(offsetOf(0x09E79150));
  const auto accepted = ctx::first(x, query_fn::IndexedGate, id);
  x.ret(accepted != 0 || id == kAcceptedCardId);
}
/** The two native callbacks differ only in classification and return sites.
 * Null second context rejects before a load. Query its full card halfword,
 * require the exact classification, then delegate with both saved contexts.
 * Preserve raw delegate results, including noncanonical and negative values. */
template <uint32_t Classification, uint32_t QueryReturn,
          uint32_t DelegateReturn>
void classifiedContextDelegate(SwapCtx &x) {
  const auto context = x.arg(0), target = x.arg(1);
  CallbackFrame<2> frame(x);
  x.c->r[16] = target;
  x.c->r[17] = context;
  if (!target)
    return x.ret(0);
  x.c->r[31] = x.addr(QueryReturn);
  const auto classification =
      ctx::first(x, descriptor_fn::ClassifyId, ctx::card(x, target));
  x.c->r[3] = Classification;
  if (classification != Classification)
    return x.ret(0);
  x.c->r[31] = x.addr(DelegateReturn);
  ctx::pair(x, query_fn::ContextPair, context, target);
}
void classification22ContextDelegate(SwapCtx &x) {
  classifiedContextDelegate<kClassification22, offsetOf(0x09E7B1EC),
                            offsetOf(0x09E7B208)>(x);
}
void classification23ContextDelegate(SwapCtx &x) {
  classifiedContextDelegate<kClassification23, offsetOf(0x09E7B248),
                            offsetOf(0x09E7B264)>(x);
}
/** Require own signed LP below 2501. A nonzero second argument delegates
 * unchanged to +F830; a zero argument delegates to +C8D0. Both calls see
 * masked owner in r6, record stride in HI/LO and r3, LP in r2 and r1=1. */
void lowLifeTargetOrOwnerScan(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<0> frame(x);
  const auto owner = ctx::owner(x, context);
  x.c->r[6] = owner;
  x.c->hi = 0;
  x.c->lo = owner * kPlayerRecordStride;
  x.c->r[3] = x.c->lo;
  x.ret(players::record(x, owner).lifePoints);
  x.c->r[1] = ctx::signedValue(x.c->r[2]) < int32_t(kLowLifeLimit);
  if (!x.c->r[1])
    return x.ret(0);
  const bool hasTarget = x.arg(1) != 0;
  x.c->r[31] = x.addr(offsetOf(hasTarget ? 0x09E7B2CC : 0x09E7B2DC));
  ctx::call(x, hasTarget ? query_fn::TargetContext : query_fn::OwnerScan);
}
/** Require pending count nonzero and first code at least six, excluding
 * 18 and 19. Delegate to +F830 with original arguments, r2=18, r3=code,
 * r1=0. Count zero leaves caller r1/r3 untouched. No queue entry is removed. */
void pendingCodeContextDelegate(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const auto &pending = x.at<PendingCodeView>(x.addr(kPending));
  if (!pending.count)
    return x.ret(0);
  const auto code = pending.code;
  x.c->r[3] = code;
  x.c->r[1] = code < 6;
  if (x.c->r[1] || code == 19 || code == 18)
    return x.ret(0);
  x.ret(18);
  x.c->r[31] = x.addr(offsetOf(0x09E7B378));
  ctx::call(x, query_fn::TargetContext);
}
/** Require nonnull second context of a different owner. Resolve +A30AC on
 * that context with argument one zero, then pass its low/high bytes to
 * +48F1C(firstContext,lowByte,highByte). Return the raw final result. */
void otherOwnerPairContextDelegate(SwapCtx &x) {
  const auto context = x.arg(0), target = x.arg(1);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  if (!target)
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, target);
  x.ret(ctx::owner(x, context));
  if (x.c->r[3] == x.c->r[2])
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E7B3C8));
  const auto pair = ctx::pair(x, query_fn::DescriptorPair, target, 0);
  x.ret(pair & 65535u);
  x.c->r[31] = x.addr(offsetOf(0x09E7B3DC));
  ctx::invoke(x, query_fn::ContextBytes, context, pair & 255u,
              (pair >> 8) & 255u, x.arg(3));
}
/** Require nonnull opposite-owner second context, call +DBB5C with that
 * pointer and the original remaining arguments, then return unsigned nonzero.
 * Same-owner and null paths do not call the helper. */
void otherOwnerDescriptorQueryNonzero(SwapCtx &x) {
  const auto context = x.arg(0), target = x.arg(1);
  CallbackFrame<0> frame(x);
  if (!target)
    return x.ret(0);
  x.ret(ctx::owner(x, context));
  x.c->r[3] = ctx::owner(x, target);
  if (x.c->r[3] == x.c->r[2])
    return x.ret(0);
  x.c->r[31] = x.addr(offsetOf(0x09E7B428));
  x.ret(ctx::first(x, query_fn::DescriptorQuery, target) != 0);
}
/** Scan this owner's hand in native order. Re-read owner and hand count
 * after every rejected +39E0(cardId,0,1) query, allowing source mutations.
 * Stop at the first nonzero result and return one, or return zero at count.
 * Preserve each loop boundary's integer and multiply residues. */
void anyHandDescriptorQuery(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<2> frame(x);
  x.c->r[17] = context;
  x.c->r[16] = 0;
  for (uint32_t index = 0;; ++index) {
    const auto owner = ctx::owner(x, context);
    x.c->r[4] = owner;
    x.c->hi = 0;
    x.c->lo = owner * kPlayerRecordStride;
    const auto record = descriptorPlayerRecord(x, owner);
    x.c->r[3] = record;
    if (index >= players::record(x, owner).handCount)
      return x.ret(0);
    const auto address = descriptorAddress(record, kHandStorage, index);
    const auto raw = x.at<CardListHalfwords>(address).cardAndFlags;
    x.ret(raw);
    x.c->r[31] = x.addr(offsetOf(0x09E7B46C));
    if (ctx::invoke(x, query_fn::HandQuery, raw & kDescriptorIdMask, 0, 1,
                    x.arg(3)))
      return x.ret(1);
    x.c->r[16] = index + 1u;
  }
}
SwapReg a({"libduel_eng.Event3OtherQueryPositive", "libduel_eng",
           offsetOf(0x09E78F50), event3OtherQueryPositive});
SwapReg b({"libduel_eng.Event22IndexedQueryAtLeast1500", "libduel_eng",
           offsetOf(0x09E790C4), event22IndexedQueryAtLeast1500});
SwapReg c({"libduel_eng.IndexedQueryOrCard6588", "libduel_eng",
           offsetOf(0x09E7911C), indexedQueryOrCard6588});
SwapReg d({"libduel_eng.Classification22ContextDelegate", "libduel_eng",
           offsetOf(0x09E7B1C0), classification22ContextDelegate});
SwapReg e({"libduel_eng.Classification23ContextDelegate", "libduel_eng",
           offsetOf(0x09E7B21C), classification23ContextDelegate});
SwapReg f({"libduel_eng.LowLifeTargetOrOwnerScan", "libduel_eng",
           offsetOf(0x09E7B278), lowLifeTargetOrOwnerScan});
SwapReg g({"libduel_eng.PendingCodeContextDelegate", "libduel_eng",
           offsetOf(0x09E7B310), pendingCodeContextDelegate});
SwapReg h({"libduel_eng.OtherOwnerPairContextDelegate", "libduel_eng",
           offsetOf(0x09E7B384), otherOwnerPairContextDelegate});
SwapReg i({"libduel_eng.OtherOwnerDescriptorQueryNonzero", "libduel_eng",
           offsetOf(0x09E7B3EC), otherOwnerDescriptorQueryNonzero});
SwapReg j({"libduel_eng.AnyHandDescriptorQuery", "libduel_eng",
           offsetOf(0x09E7B438), anyHandDescriptorQuery});
} // namespace

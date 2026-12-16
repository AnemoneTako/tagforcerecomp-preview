/* EU early context filter gates. Unresolved callees retain address names. */
#include "callback_frame.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace filter_fn {
constexpr uint32_t Mode0 = 0, Mode1 = 1, SourceQueryKind = 4, Zone11 = 11;
constexpr uint32_t Count = offsetOf(0x09F4DB54),
                   Query15EC = offsetOf(0x09E715EC);
constexpr uint32_t Query3440 = offsetOf(0x09E6EC40),
                   QueryEA444 = offsetOf(0x09F55C44);
constexpr uint32_t GateB6DC = offsetOf(0x09E76EDC),
                   Gate6FF8 = offsetOf(0x09E727F8);
constexpr uint32_t Gate6B2C = offsetOf(0x09E7232C),
                   QueryDADC0 = offsetOf(0x09F465C0);
} // namespace filter_fn
/** Require a nonzero opposite-side occupied count, nonnegative source query
 * +3440(owner, 0), and nonzero source query +EA444(owner, 4).
 * Reload source ownership after every call because native callees may change
 * it. Negative occupied counts satisfy the first nonzero check. Preserve live
 * arguments, callee scratch residues, guest frame bytes, HI/LO and saved s0/ra.
 */
void opponentOccupiedAndSourceQueryNonzero(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E77544));
  if (!ctx::first(x, filter_fn::Count, 1u - x.c->r[3]))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E77560));
  if (ctx::signedValue(ctx::pair(x, filter_fn::Query3440, x.c->r[2] & 1u, 0)) <
      0)
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E7757C));
  x.ret(ctx::pair(x, filter_fn::QueryEA444, x.c->r[2] & 1u,
                  filter_fn::SourceQueryKind) != 0);
}
/** After +B6DC accepts, compare this owner's occupied count with the other
 * owner's count using signed ordering. The owner is reloaded between counts.
 * Keep the first count in guest s0 only after reading the context for the
 * second call. The native oracle observes this timing and both call frames. */
void gatedOwnerHasFewerMonsters(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[31] = x.addr(offsetOf(0x09E777A8));
  if (!ctx::call(x, filter_fn::GateB6DC))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E777C4));
  const auto other = ctx::first(x, filter_fn::Count, 1u - x.c->r[3]);
  x.c->r[3] = ctx::source(x, context);
  x.c->r[16] = other;
  x.c->r[31] = x.addr(offsetOf(0x09E777D4));
  const auto own = ctx::first(x, filter_fn::Count, x.c->r[3] & 1u);
  x.ret(ctx::signedValue(own) < ctx::signedValue(other));
}
/** Require +6FF8(owner), then accept +6B2C(context, otherOwner, 1) or a
 * negative +5DEC(owner) result. The second call retains the first callee's
 * r3 residue and receives the masked owner in r2. Context loads occur only
 * on native paths that need them, including branch-likely delay-slot effects.
 */
void mode1GateOrOwnerQueryNegative(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E789B8));
  if (!ctx::first(x, filter_fn::Gate6FF8, x.c->r[2] & 1u))
    return x.ret(0);
  x.ret(ctx::owner(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E789DC));
  if (ctx::invoke(x, filter_fn::Gate6B2C, context, 1u - x.c->r[2],
                  filter_fn::Mode1, x.arg(3)))
    return x.ret(1);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E789F4));
  x.ret(ctx::signedValue(ctx::first(x, filter_fn::Query15EC, x.c->r[2] & 1u)) <
        0);
}
/** Require +6FF8(owner), then accept +6B2C(context, otherOwner, 0) or a
 * negative +5DEC(owner) result. Before the second call retain owner in r3
 * and one in r2. The mode-one callback has a different residual-register
 * contract, so their caller setup stays explicit. */
void mode0GateOrOwnerQueryNegative(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E78A24));
  if (!ctx::first(x, filter_fn::Gate6FF8, x.c->r[2] & 1u))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E78A4C));
  if (ctx::invoke(x, filter_fn::Gate6B2C, context, 1u - x.c->r[3],
                  filter_fn::Mode0, x.arg(3)))
    return x.ret(1);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E78A64));
  x.ret(ctx::signedValue(ctx::first(x, filter_fn::Query15EC, x.c->r[2] & 1u)) <
        0);
}
/** Require zero from +DADC0(otherOwner, 11, fullCardId), then a negative
 * +5DEC(reloadedOwner) result. Card id is an unsigned halfword, distinct
 * from serial/context ownership bits. Zone 11 is the verified numeric
 * argument; the unresolved helper's higher-level meaning is not inferred. */
void otherZone11QueryZeroAndOwnerQueryNegative(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E78AA4));
  if (ctx::invoke(x, filter_fn::QueryDADC0, 1u - x.c->r[3], filter_fn::Zone11,
                  ctx::card(x, context), x.arg(3)))
    return x.ret(0);
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E78ABC));
  x.ret(ctx::signedValue(ctx::first(x, filter_fn::Query15EC, x.c->r[2] & 1u)) <
        0);
}
/** Require +6FF8(owner), reject when +6B2C(context, otherOwner, 0) accepts,
 * and otherwise require the opposite owner's occupied count below two
 * using signed comparison. Reload owner before each dependent call and
 * preserve the final callee's remaining volatile integer and HI/LO state. */
void mode0RejectedAndOtherCountBelowTwo(SwapCtx &x) {
  const auto context = x.arg(0);
  CallbackFrame<1> frame(x);
  x.c->r[16] = context;
  x.ret(ctx::source(x, context));
  x.c->r[31] = x.addr(offsetOf(0x09E78B2C));
  if (!ctx::first(x, filter_fn::Gate6FF8, x.c->r[2] & 1u))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E78B54));
  if (ctx::invoke(x, filter_fn::Gate6B2C, context, 1u - x.c->r[3],
                  filter_fn::Mode0, x.arg(3)))
    return x.ret(0);
  x.c->r[3] = ctx::owner(x, context);
  x.ret(1);
  x.c->r[31] = x.addr(offsetOf(0x09E78B74));
  x.ret(ctx::signedValue(ctx::first(x, filter_fn::Count, 1u - x.c->r[3])) < 2);
}
SwapReg a({"libduel_eng.OpponentOccupiedAndSourceQueryNonzero", "libduel_eng",
           offsetOf(0x09E77520), opponentOccupiedAndSourceQueryNonzero});
SwapReg b({"libduel_eng.GatedOwnerHasFewerMonsters", "libduel_eng",
           offsetOf(0x09E77794), gatedOwnerHasFewerMonsters});
SwapReg c({"libduel_eng.Mode1GateOrOwnerQueryNegative", "libduel_eng",
           offsetOf(0x09E7899C), mode1GateOrOwnerQueryNegative});
SwapReg d({"libduel_eng.Mode0GateOrOwnerQueryNegative", "libduel_eng",
           offsetOf(0x09E78A08), mode0GateOrOwnerQueryNegative});
SwapReg e({"libduel_eng.OtherZone11QueryZeroAndOwnerQueryNegative",
           "libduel_eng", offsetOf(0x09E78A78),
           otherZone11QueryZeroAndOwnerQueryNegative});
SwapReg f({"libduel_eng.Mode0RejectedAndOtherCountBelowTwo", "libduel_eng",
           offsetOf(0x09E78B10), mode0RejectedAndOtherCountBelowTwo});
} // namespace

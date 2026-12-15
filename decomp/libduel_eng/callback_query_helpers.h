/* Shared EU callback queries; the original callees remain policy boundaries. */
#pragma once
#include "effect_context.h"

namespace duel_eng::callback_query {
enum class Result { Zero, Nonzero, Positive, Negative, NotPositive, Nonnegative,
                    LessThanTwo, AtLeastTwo, AtLeastThree, SignedChoice, TwiceBoolean, AlwaysZero, AlwaysOne };
enum class OwnerArg { First, Second };
inline uint32_t evaluate(uint32_t value, Result policy) {
    const int32_t signedValue = static_cast<int32_t>(value);
    switch (policy) {
    case Result::Zero: return value == 0;
    case Result::Nonzero: return value != 0;
    case Result::Positive: return signedValue > 0;
    case Result::Negative: return signedValue < 0;
    case Result::NotPositive: return signedValue <= 0;
    case Result::Nonnegative: return signedValue >= 0;
    case Result::LessThanTwo: return signedValue < 2;
    case Result::AtLeastTwo: return signedValue >= 2;
    case Result::AtLeastThree: return signedValue >= 3;
    case Result::SignedChoice: return value ? 1u : 0xFFFFFFFFu;
    case Result::TwiceBoolean: return value ? 2u : 0u;
    case Result::AlwaysZero: return 0;
    case Result::AlwaysOne: return 1;
    }
    return 0;
}
inline uint32_t sourceByte(SwapCtx &x) { return x.at<uint8_t>(x.arg(0)+2); }
inline uint32_t owner(SwapCtx &x) { return sourceByte(x)&1u; }
inline bool sourceOwnerMatchesTurn(SwapCtx &x) {
    return owner(x)==x.at<uint32_t>(x.addr(offsetOf(kDuelTurnPlayer)));
}
inline void sourceOwnerDifferent(SwapCtx &x) { x.ret(!sourceOwnerMatchesTurn(x)); }

/* These queries deliberately preserve the raw source byte in r2 at the
 * native call boundary; only the selected argument is reduced to bit 0. */
template<uint32_t Fn, OwnerArg Where, Result Policy> void ownerQuery(SwapCtx &x) {
    GuestStack frame(x,16);
    const uint32_t source=sourceByte(x);
    x.ret(source);
    const uint32_t value=contextCall(x,Fn,Where==OwnerArg::First?source&1u:x.arg(0),
        Where==OwnerArg::Second?source&1u:x.arg(1),x.arg(2),x.arg(3));
    x.ret(evaluate(value,Policy));
}
template<uint32_t Fn, uint32_t Criterion, Result Policy> void ownerCriterion(SwapCtx &x) {
    GuestStack frame(x,16);
    const uint32_t source=sourceByte(x);
    x.ret(source);
    x.ret(evaluate(contextCall(x,Fn,source&1u,Criterion,x.arg(2),x.arg(3)),Policy));
}
template<uint32_t Fn, Result Policy> void plainQuery(SwapCtx &x) {
    GuestStack frame(x,16);
    x.ret(evaluate(contextCall(x,Fn,x.arg(0),x.arg(1),x.arg(2),x.arg(3)),Policy));
}
template<uint32_t Fn, uint32_t Criterion, Result Policy> void fixedFirstQuery(SwapCtx &x) {
    GuestStack frame(x,16);
    x.ret(evaluate(contextCall(x,Fn,Criterion,x.arg(1),x.arg(2),x.arg(3)),Policy));
}
/* The criterion is a guest code address, not a host callback pointer. */
template<uint32_t Callback, Result Policy> void callbackQuery(SwapCtx &x) {
    GuestStack frame(x,16);
    x.ret(evaluate(contextCall(x,0x491C8,x.arg(0),x.addr(Callback),x.arg(2),x.arg(3)),Policy));
}
} // namespace duel_eng::callback_query

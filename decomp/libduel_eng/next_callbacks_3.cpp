#include "next_callbacks.h"
namespace {
using namespace duel_eng::next_callbacks;
constexpr const char *MODULE="libduel_eng";

void QueryOpposingPayloadOwnerOnEventSixOrSeven(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), e = event(x, a);
    if ((e != 6 && e != 7) || ((payload21(x, a) >> 1)&1u) == owner(x, a)){
        x.ret(0);
        return;
    }
    x.ret(owner(x, a));
    x.ret(call(x, Gate678B8));
}


void CheckCoordinateSentinelThenNonnegativeOwnerQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), s = source(x, a);
    x.ret(s << 26);
    const auto v = invoke(x, QueryDA7EC, s&1u, (s >> 1)&31u, 0, x.arg(3));
    if ((v&65535u) != 65535u){
        x.ret(0);
        return;
    }
    const auto raw = source(x, a);
    x.ret(raw);
    x.ret(signedValue(first(x, QueryE381C, raw&1u)) >= 0);
}


void CompareOwnerAndContextQueriesUnlessEvent35(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0);
    if (event(x, a) == 35){
        x.ret(1);
        return;
    }
    const auto s = source(x, a);
    x.ret(s);
    const auto v = first(x, QueryE8818, s&1u);
    x.ret(signedValue(v) >= signedValue(first(x, Query5BEB4, a)));
}


void CheckOwnerHandCardThenDispatch(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), b = x.arg(1), s = source(x, a);
    x.ret(s);
    if (!invoke(x, QueryDADC0, s&1u, 11, card(x, a), x.arg(3))){
        x.ret(0);
        return;
    }
    x.ret(pair(x, Gate678B8, a, b));
}


void CheckOwnerThenOpponentContextCount(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), s = source(x, a);
    x.ret(s);
    if (!first(x, QueryD8574, s&1u)){
        x.ret(0);
        return;
    }
    x.ret(1);
    x.ret(signedValue(pair(x, Gate6779C, a, 1-owner(x, a))) >= 3);
}


void CheckOpponentCountThenOwnerCountBelowSix(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), p = owner(x, a);
    x.ret(1);
    if (signedValue(first(x, QueryE2290, 1-p)) >= 6){
        x.ret(0);
        return;
    }
    const auto s = source(x, a);
    x.ret(s);
    x.ret(signedValue(first(x, QueryE2290, s&1u))<6);
}


void CheckOwnerCardResultThreeThenContextCount(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), s = source(x, a);
    x.ret(s);
    if (pair(x, QueryE1AB0, s&1u, card(x, a)) != 3){
        x.ret(0);
        return;
    }
    x.ret(signedValue(first(x, Query49118, a)) >= 2);
}


void CheckFixedCoordinateCardThenDispatch(SwapCtx &x) {
    GuestStack frame(x, 16);
    coordinateCardGate<QueryDADC0, Dispatch7263C, 6098>(x);
}


void CheckFixedCoordinateCardThenDispatchAlternate(SwapCtx &x) {
    GuestStack frame(x, 16);
    coordinateCardGate<QueryDAFF0, Dispatch7263C, 6164>(x);
}


void CheckOwnerThenQueryOwnCoordinate(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), s = source(x, a);
    x.ret(s);
    if (!first(x, QueryD8574, s&1u)){
        x.ret(0);
        return;
    }
    const auto raw = source(x, a), p = raw&1u;
    x.ret(raw << 26);
    x.ret(invoke(x, QueryE2F08, p, p, (raw >> 1)&31u, x.arg(3)) != 0);
}

SwapReg reg_QueryOpposingPayloadOwnerOnEventSixOrSeven({"libduel_eng.QueryOpposingPayloadOwnerOnEventSixOrSeven",MODULE,0x6F0E0,QueryOpposingPayloadOwnerOnEventSixOrSeven});
SwapReg reg_CheckCoordinateSentinelThenNonnegativeOwnerQuery({"libduel_eng.CheckCoordinateSentinelThenNonnegativeOwnerQuery",MODULE,0x6F258,CheckCoordinateSentinelThenNonnegativeOwnerQuery});
SwapReg reg_CompareOwnerAndContextQueriesUnlessEvent35({"libduel_eng.CompareOwnerAndContextQueriesUnlessEvent35",MODULE,0x6FC8C,CompareOwnerAndContextQueriesUnlessEvent35});
SwapReg reg_CheckOwnerHandCardThenDispatch({"libduel_eng.CheckOwnerHandCardThenDispatch",MODULE,0x6FF1C,CheckOwnerHandCardThenDispatch});
SwapReg reg_CheckOwnerThenOpponentContextCount({"libduel_eng.CheckOwnerThenOpponentContextCount",MODULE,0x70158,CheckOwnerThenOpponentContextCount});
SwapReg reg_CheckOpponentCountThenOwnerCountBelowSix({"libduel_eng.CheckOpponentCountThenOwnerCountBelowSix",MODULE,0x70E98,CheckOpponentCountThenOwnerCountBelowSix});
SwapReg reg_CheckOwnerCardResultThreeThenContextCount({"libduel_eng.CheckOwnerCardResultThreeThenContextCount",MODULE,0x71E28,CheckOwnerCardResultThreeThenContextCount});
SwapReg reg_CheckFixedCoordinateCardThenDispatch({"libduel_eng.CheckFixedCoordinateCardThenDispatch",MODULE,0x7256C,CheckFixedCoordinateCardThenDispatch});
SwapReg reg_CheckFixedCoordinateCardThenDispatchAlternate({"libduel_eng.CheckFixedCoordinateCardThenDispatchAlternate",MODULE,0x72E2C,CheckFixedCoordinateCardThenDispatchAlternate});
SwapReg reg_CheckOwnerThenQueryOwnCoordinate({"libduel_eng.CheckOwnerThenQueryOwnCoordinate",MODULE,0x73A4C,CheckOwnerThenQueryOwnCoordinate});
} // namespace

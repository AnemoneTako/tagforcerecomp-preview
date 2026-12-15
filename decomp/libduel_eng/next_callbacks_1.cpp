#include "next_callbacks.h"
namespace {
using namespace duel_eng::next_callbacks;
constexpr const char *MODULE="libduel_eng";

void CheckGateThenQueryWithZeroFourth(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), b = x.arg(1), c = x.arg(2);
    if (!call(x, Gate5A540)){
        x.ret(0);
        return;
    }
    x.ret(invoke(x, QueryE8290, a, b, c, 0) != 0);
}


void CheckGateThenRestoreThreeArguments(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), b = x.arg(1), c = x.arg(2);
    if (!call(x, GateE80AC)){
        x.ret(0);
        return;
    }
    x.ret(invoke(x, Dispatch5887C, a, b, c, x.arg(3)));
}


void RequestPositiveOwnerCountUnlessEvent35(SwapCtx &x) {
    GuestStack frame(x, 16);
    requestPositiveCount<Gate5BAB8, Request2DD64, 0>(x);
}


void DispatchResolvedSerialToC388C(SwapCtx &x) {
    GuestStack frame(x, 16);
    dispatchResolvedSerial<RequestC388C>(x);
}


void RequestCardWhenGateIsNegative(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), result = call(x, Gate5C4D8);
    if (signedValue(result)<0){
        const auto s = source(x, a);
        x.ret(s);
        invoke(x, RequestC04EC, s&1u, card(x, a), 1, 0);
    }
    x.ret(result);
}


void RequestCoordinateCardThenDispatch(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), b = x.arg(1), s = source(x, a);
    x.ret(s << 26);
    x.c->r[8] = 0;
    invoke(x, RequestC14B4, s&1u, (s >> 1)&31u, card(x, a), 4);
    x.ret(pair(x, Dispatch5C3F8, a, b));
}


void RequestCoordinateOrHandCard(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), s = source(x, a);
    if (((sourceHigh(x, a) >> 4)&3u) == 2){
        x.ret(s);
        invoke(x, RequestC16C8, s&1u, 11, card(x, a), 0);
    } else {
        x.ret(s << 26);
        pair(x, RequestCA7A4, s&1u, (s >> 1)&31u);
    }
    x.ret(1);
}


void RequestPositiveOwnerCountUnlessEvent35FlagOne(SwapCtx &x) {
    GuestStack frame(x, 16);
    requestPositiveCount<Gate5BE3C, Request2DDDC, 1>(x);
}


void DispatchResolvedSerialToC3B18(SwapCtx &x) {
    GuestStack frame(x, 16);
    dispatchResolvedSerial<RequestC3B18>(x);
}


void RequestFixedCardOnExactGateOne(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), v = call(x, Gate5C4D8);
    if (v == 1){
        const auto s = source(x, a);
        x.ret(s << 26);
        x.c->r[8] = 0;
        invoke(x, RequestC14B4, s&1u, (s >> 1)&31u, 5835, 2);
    }
    x.ret(v);
}

SwapReg reg_CheckGateThenQueryWithZeroFourth({"libduel_eng.CheckGateThenQueryWithZeroFourth",MODULE,0x57BC0,CheckGateThenQueryWithZeroFourth});
SwapReg reg_CheckGateThenRestoreThreeArguments({"libduel_eng.CheckGateThenRestoreThreeArguments",MODULE,0x58828,CheckGateThenRestoreThreeArguments});
SwapReg reg_RequestPositiveOwnerCountUnlessEvent35({"libduel_eng.RequestPositiveOwnerCountUnlessEvent35",MODULE,0x5C440,RequestPositiveOwnerCountUnlessEvent35});
SwapReg reg_DispatchResolvedSerialToC388C({"libduel_eng.DispatchResolvedSerialToC388C",MODULE,0x5C6D4,DispatchResolvedSerialToC388C});
SwapReg reg_RequestCardWhenGateIsNegative({"libduel_eng.RequestCardWhenGateIsNegative",MODULE,0x5CADC,RequestCardWhenGateIsNegative});
SwapReg reg_RequestCoordinateCardThenDispatch({"libduel_eng.RequestCoordinateCardThenDispatch",MODULE,0x5DBAC,RequestCoordinateCardThenDispatch});
SwapReg reg_RequestCoordinateOrHandCard({"libduel_eng.RequestCoordinateOrHandCard",MODULE,0x5DF90,RequestCoordinateOrHandCard});
SwapReg reg_RequestPositiveOwnerCountUnlessEvent35FlagOne({"libduel_eng.RequestPositiveOwnerCountUnlessEvent35FlagOne",MODULE,0x5EF44,RequestPositiveOwnerCountUnlessEvent35FlagOne});
SwapReg reg_DispatchResolvedSerialToC3B18({"libduel_eng.DispatchResolvedSerialToC3B18",MODULE,0x5FF9C,DispatchResolvedSerialToC3B18});
SwapReg reg_RequestFixedCardOnExactGateOne({"libduel_eng.RequestFixedCardOnExactGateOne",MODULE,0x602A4,RequestFixedCardOnExactGateOne});
} // namespace

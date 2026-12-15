#include "next_callbacks.h"
namespace {
using namespace duel_eng::next_callbacks;
constexpr const char *MODULE="libduel_eng";

void QueryOwnerAdjustedBySourceBit(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), p = owner(x, a)^((sourceHigh(x, a) >> 6)&1u);
    x.ret((sourceHigh(x, a) >> 6)&1u);
    if (!pair(x, Gate6779C, a, p)){
        x.ret(0);
        return;
    }
    x.ret(first(x, QueryD8574, p) != 0);
}


void QueryCoordinateCardOnEventTwo(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0);
    if (event(x, a) == 2){
        const auto s = source(x, a);
        x.ret(s << 26);
        x.ret(invoke(x, QueryDAFF0, s&1u, (s >> 1)&31u, card(x, a), x.arg(3)));
    } else {
        x.ret(2);
        x.ret(call(x, Query6C8C0));
    }
}


void CheckBothOwnersThenPositiveCardQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), p = owner(x, a);
    x.ret(1);
    if (!pair(x, QueryD8914, p, 1-p)){
        x.ret(0);
        return;
    }
    const auto s = source(x, a);
    x.ret(s);
    x.ret(signedValue(invoke(x, QueryB8C28, s&1u, card(x, a), 0, x.arg(3)))>0);
}


void CheckOwnerCountThenCardQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), s = source(x, a);
    x.ret(s);
    if (signedValue(first(x, QueryE98CC, s&1u))<5){
        x.ret(0);
        return;
    }
    const auto raw = source(x, a);
    x.ret(raw);
    x.ret(invoke(x, QueryB8C28, raw&1u, card(x, a), 0, x.arg(3)) != 0);
}


void CheckFixedCardNonpositiveUnlessEvent35(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0);
    if (event(x, a) == 35){
        x.ret(0);
        return;
    }
    x.ret(35);
    if (signedValue(first(x, QueryE0F04, 5106))>0){
        x.ret(0);
        return;
    }
    const auto s = source(x, a);
    x.ret(s);
    x.ret(first(x, QueryD8574, s&1u) != 0);
}


void QueryOpponentThenOwnerForDoubleResult(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), p = owner(x, a);
    x.ret(1);
    if (!pair(x, Query49480, a, 1-p)){
        x.ret(0);
        return;
    }
    const auto s = source(x, a);
    x.ret(s);
    x.ret(pair(x, Query49480, a, s&1u)?2:0);
}


void QueryOwnerThenContextForDoubleResult(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), b = x.arg(1), s = source(x, a);
    x.ret(s);
    if (!first(x, QueryD8574, s&1u)){
        x.ret(0);
        return;
    }
    x.ret(pair(x, Gate67A50, a, b)?2:0);
}


void QueryCoordinateCountAtLeastTwoThenDispatch(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0), b = x.arg(1), s = source(x, a);
    x.ret(s << 26);
    if (signedValue(pair(x, QueryDF1D4, s&1u, (s >> 1)&31u))<2){
        x.ret(0);
        return;
    }
    x.ret(pair(x, Dispatch6F2FC, a, b));
}


void CheckPayloadBitsAfterContextQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0);
    if (!call(x, Gate6E984)){
        x.ret(0);
        return;
    }
    const auto high = payload22(x, a), low = payload21(x, a);
    x.ret(((high >> 1)&1u) && !((low >> 6)&1u));
}


void QueryOwnerDuringStandby(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto a = x.arg(0);
    if (word(x, kTurnPlayer) != owner(x, a) || word(x, kPhase) != 1){
        x.ret(0);
        return;
    }
    x.ret(1);
    x.ret(call(x, Gate67844));
}

SwapReg reg_QueryOwnerAdjustedBySourceBit({"libduel_eng.QueryOwnerAdjustedBySourceBit",MODULE,0x678B8,QueryOwnerAdjustedBySourceBit});
SwapReg reg_QueryCoordinateCardOnEventTwo({"libduel_eng.QueryCoordinateCardOnEventTwo",MODULE,0x68764,QueryCoordinateCardOnEventTwo});
SwapReg reg_CheckBothOwnersThenPositiveCardQuery({"libduel_eng.CheckBothOwnersThenPositiveCardQuery",MODULE,0x68FB8,CheckBothOwnersThenPositiveCardQuery});
SwapReg reg_CheckOwnerCountThenCardQuery({"libduel_eng.CheckOwnerCountThenCardQuery",MODULE,0x6AAB4,CheckOwnerCountThenCardQuery});
SwapReg reg_CheckFixedCardNonpositiveUnlessEvent35({"libduel_eng.CheckFixedCardNonpositiveUnlessEvent35",MODULE,0x6BCB0,CheckFixedCardNonpositiveUnlessEvent35});
SwapReg reg_QueryOpponentThenOwnerForDoubleResult({"libduel_eng.QueryOpponentThenOwnerForDoubleResult",MODULE,0x6C1B8,QueryOpponentThenOwnerForDoubleResult});
SwapReg reg_QueryOwnerThenContextForDoubleResult({"libduel_eng.QueryOwnerThenContextForDoubleResult",MODULE,0x6D150,QueryOwnerThenContextForDoubleResult});
SwapReg reg_QueryCoordinateCountAtLeastTwoThenDispatch({"libduel_eng.QueryCoordinateCountAtLeastTwoThenDispatch",MODULE,0x6DEC4,QueryCoordinateCountAtLeastTwoThenDispatch});
SwapReg reg_CheckPayloadBitsAfterContextQuery({"libduel_eng.CheckPayloadBitsAfterContextQuery",MODULE,0x6EA50,CheckPayloadBitsAfterContextQuery});
SwapReg reg_QueryOwnerDuringStandby({"libduel_eng.QueryOwnerDuringStandby",MODULE,0x6EDC0,QueryOwnerDuringStandby});
} // namespace

#include "player_gates.h"
namespace {
using namespace duel_eng::player_gates;
constexpr const char *MODULE="libduel_eng";
void requestWhenGroupClear(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0);
    if(!call(x,Gate5D938)){x.ret(0);return;}
    if((x.at<SourceBytes>(a).high>>4)&3u){x.ret(1);return;}
    const auto s=low(x,a); x.ret(s<<26);
    invoke(x,RequestC4F70,s&1u,(s>>1)&31u,3,x.arg(3)); x.ret(1);
}
SwapReg r5fc98({"libduel_eng.RequestWhenGroupClear",MODULE,0x5FC98,requestWhenGroupClear});
void acceptEventUnlessListedCard(SwapCtx &x){
    const auto a=x.arg(0); if(event(x,a)!=35){x.ret(1);return;}
    const auto id=card(x,a); x.ret(id!=6346&&id!=5792&&id!=5350);
}
SwapReg r6b414({"libduel_eng.AcceptEventUnlessListedCard",MODULE,0x6B414,acceptEventUnlessListedCard});
void acceptEventOrOpponentLifePoints(SwapCtx &x){
    const auto a=x.arg(0); x.ret(event(x,a)==35||signedValue(record(x,1u-owner(x,a)).lifePoints)>=3001);
}
SwapReg r6c668({"libduel_eng.AcceptEventOrOpponentLifePoints",MODULE,0x6C668,acceptEventOrOpponentLifePoints});
void queryOwnerWithHand(SwapCtx &x){
    GuestStack frame(x,16); const auto p=owner(x,x.arg(0)),count=record(x,p).handCount;
    if(!count){x.ret(0);return;} x.ret(count); x.ret(pair(x,QueryD8878,p,1)!=0);
}
SwapReg r6c94c({"libduel_eng.QueryOwnerWithHand",MODULE,0x6C94C,queryOwnerWithHand});
void dispatchAfterOwnerCriterion(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0),b=x.arg(1),s=low(x,a); x.ret(s);
    if(!pair(x,QueryE243C,s&1u,x.addr(kCriterionFC1A0))){x.ret(0);return;}
    x.ret(pair(x,Dispatch6A070,a,b));
}
SwapReg r6ce3c({"libduel_eng.DispatchAfterOwnerCriterion",MODULE,0x6CE3C,dispatchAfterOwnerCriterion});
void isOpponentTurnEvent25ClearPayload(SwapCtx &x){
    const auto a=x.arg(0); x.ret(word(x,kTurn)==1u-owner(x,a)&&event(x,a)==25&&!(payload(x,a)&4u));
}
SwapReg r6dcc4({"libduel_eng.IsOpponentTurnEvent25ClearPayload",MODULE,0x6DCC4,isOpponentTurnEvent25ClearPayload});
void queryOpponentGraveyard(SwapCtx &x){
    GuestStack frame(x,16); const auto p=owner(x,x.arg(0)),count=record(x,1u-p).graveyardCount;
    if(!count){x.ret(0);return;} x.ret(count); x.ret(pair(x,QueryD8914,p,1u-p)!=0);
}
SwapReg r6dd1c({"libduel_eng.QueryOpponentGraveyard",MODULE,0x6DD1C,queryOpponentGraveyard});
void lowLifePointsOutsideOwnerTurn(SwapCtx &x){
    const auto p=owner(x,x.arg(0)); x.ret(signedValue(record(x,p).lifePoints)<=1000&&word(x,kTurn)!=p?2:0);
}
SwapReg r6dd7c({"libduel_eng.LowLifePointsOutsideOwnerTurn",MODULE,0x6DD7C,lowLifePointsOutsideOwnerTurn});
SwapReg r6f9d8({"libduel_eng.DispatchWithNonemptyOwnerDeck",MODULE,0x6F9D8,deckGate<1,Dispatch6F990>});
void queryMissingCardWhenDeckNonempty(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0),p=owner(x,a),count=record(x,p).deckCount;
    if(!count){x.ret(0);return;} x.ret(count); x.ret(invoke(x,QueryDADC0,p,11,card(x,a),p)==0);
}
SwapReg r6fb30({"libduel_eng.QueryMissingCardWhenDeckNonempty",MODULE,0x6FB30,queryMissingCardWhenDeckNonempty});
}

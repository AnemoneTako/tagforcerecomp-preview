#include "player_gates.h"
namespace {
using namespace duel_eng::player_gates;
constexpr const char *MODULE="libduel_eng";
SwapReg r757e8({"libduel_eng.DispatchWithTwoOpponentDeckCards",MODULE,0x757E8,deckGate<2,Dispatch67910,true>});
void dispatchAfterCriterionAtLeastThree(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0),b=x.arg(1),s=low(x,a); x.ret(s);
    if(signedValue(pair(x,QueryE243C,s&1u,x.addr(kCriterionFC328)))<3){x.ret(0);return;}
    x.ret(pair(x,Dispatch67810,a,b));
}
SwapReg r771e0({"libduel_eng.DispatchAfterCriterionAtLeastThree",MODULE,0x771E0,dispatchAfterCriterionAtLeastThree});
void dispatchAfterSerialQuery(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0),b=x.arg(1),flags=serialFlags(x,a); x.ret(flags<<17);
    if(signedValue(pair(x,QueryDEFA0,owner(x,a),(flags>>6)&511u))<0){x.ret(0);return;}
    x.ret(pair(x,Dispatch67910,a,b));
}
SwapReg r77510({"libduel_eng.DispatchAfterSerialQuery",MODULE,0x77510,dispatchAfterSerialQuery});
SwapReg r77bb0({"libduel_eng.DispatchWhenCoordinateCardPresent",MODULE,0x77BB0,coordinateGate<Dispatch709BC,true>});
void queryBothCriteria(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0);
    if(!pair(x,Query491C8,a,x.addr(kCriterion54AF4))){x.ret(0);return;}
    x.ret(pair(x,Query491C8,a,x.addr(kCriterion52BA8))!=0);
}
SwapReg r77cc8({"libduel_eng.QueryBothCriteria",MODULE,0x77CC8,queryBothCriteria});
SwapReg r77d14({"libduel_eng.DispatchWhenCoordinateCardAbsent",MODULE,0x77D14,coordinateGate<Dispatch67810,false>});
void dispatchEvent8OpposingPayload(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0),p=owner(x,a);
    if(event(x,a)!=8||((payload(x,a)>>1)&1u)==p){x.ret(0);return;}
    x.ret(p); x.ret(call(x,Dispatch6799C));
}
SwapReg r77d70({"libduel_eng.DispatchEvent8OpposingPayload",MODULE,0x77D70,dispatchEvent8OpposingPayload});
void queryOwnerEndPhase(SwapCtx &x){
    GuestStack frame(x,16); const auto p=owner(x,x.arg(0));
    if(word(x,kTurn)!=p||word(x,kPhase)!=5){x.ret(0);return;}
    x.ret(5); x.ret(signedValue(pair(x,QueryE1B00,p,6823))>0);
}
SwapReg r77dc8({"libduel_eng.QueryOwnerEndPhase",MODULE,0x77DC8,queryOwnerEndPhase});
void requestCardWithOptionalSerial(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0),id=card(x,a),s=low(x,a);
    const auto serial=id==5346?(serialFlags(x,a)>>6)&511u:0u;
    x.ret(s); invoke(x,RequestC04EC,s&1u,id,1,serial); x.ret(0);
}
SwapReg r8bca0({"libduel_eng.RequestCardWithOptionalSerial",MODULE,0x8BCA0,requestCardWithOptionalSerial});
void dispatchThenRequestCoordinateCard(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0); call(x,Dispatch79CE4);
    const auto s=low(x,a); x.ret(s<<26); invoke(x,RequestC16C8,s&1u,(s>>1)&31u,card(x,a),1); x.ret(0);
}
SwapReg r9b318({"libduel_eng.DispatchThenRequestCoordinateCard",MODULE,0x9B318,dispatchThenRequestCoordinateCard});
}

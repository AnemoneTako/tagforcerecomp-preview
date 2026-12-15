#include "player_gates.h"
namespace {
using namespace duel_eng::player_gates;
constexpr const char *MODULE="libduel_eng";
SwapReg r70450({"libduel_eng.OpponentLifePointsLead2000",MODULE,0x70450,lifePointGap<2000>});
void acceptEventOrRecordCount(SwapCtx &x){
    const auto a=x.arg(0); x.ret(event(x,a)==35||record(x,owner(x,a)).unknown1C>=7);
}
SwapReg r70b64({"libduel_eng.AcceptEventOrRecordCount",MODULE,0x70B64,acceptEventOrRecordCount});
void graveyardMeetsCardThreshold(SwapCtx &x){
    const auto a=x.arg(0),id=card(x,a); const auto threshold=id==5852?30u:id==5360?15u:1u;
    x.ret(record(x,owner(x,a)).graveyardCount>=threshold);
}
SwapReg r70e3c({"libduel_eng.GraveyardMeetsCardThreshold",MODULE,0x70E3C,graveyardMeetsCardThreshold});
SwapReg r715e8({"libduel_eng.OpponentLifePointsLead7000",MODULE,0x715E8,lifePointGap<7000>});
SwapReg r717c8({"libduel_eng.DispatchWithThreeOwnerDeckCards",MODULE,0x717C8,deckGate<3,Dispatch71864>});
SwapReg r7204c({"libduel_eng.DispatchWithFourOwnerDeckCards",MODULE,0x7204C,deckGate<4,Dispatch678B8>});
void opponentHasHandOrDeck(SwapCtx &x){
    const auto &r=record(x,1u-owner(x,x.arg(0))); x.ret(r.handCount||r.deckCount);
}
SwapReg r72ae4({"libduel_eng.OpponentHasHandOrDeck",MODULE,0x72AE4,opponentHasHandOrDeck});
void queryOpponentBattleCoordinate(SwapCtx &x){
    GuestStack frame(x,16); const auto s=low(x,x.arg(0)),p=s&1u;
    if(word(x,kTurn)==p||word(x,kPhase)!=3){x.ret(0);return;}
    x.ret(s<<26); x.ret(invoke(x,QueryE2F08,p,p,(s>>1)&31u,x.arg(3)));
}
SwapReg r74cc8({"libduel_eng.QueryOpponentBattleCoordinate",MODULE,0x74CC8,queryOpponentBattleCoordinate});
void dispatchAfterNonnegativeOwnerQuery(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0),b=x.arg(1),s=low(x,a); x.ret(s);
    if(signedValue(pair(x,QueryE93F0,s&1u,4837))<0){x.ret(0);return;}
    x.ret(pair(x,Dispatch67A50,a,b));
}
SwapReg r74f9c({"libduel_eng.DispatchAfterNonnegativeOwnerQuery",MODULE,0x74F9C,dispatchAfterNonnegativeOwnerQuery});
void queryOwnerWithOpponentDeck(SwapCtx &x){
    GuestStack frame(x,16); const auto p=owner(x,x.arg(0)),count=record(x,1u-p).deckCount;
    if(!count){x.ret(0);return;} x.ret(count); x.ret(invoke(x,QueryD8574,p,x.arg(1),x.arg(2),x.arg(3))!=0);
}
SwapReg r7522c({"libduel_eng.QueryOwnerWithOpponentDeck",MODULE,0x7522C,queryOwnerWithOpponentDeck});
}

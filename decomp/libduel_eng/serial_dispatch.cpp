/* EU callback dispatch: original instruction contracts in SERIAL_DISPATCH.md. */
#include "effect_context.h"
#include <stddef.h>
namespace {
using duel_eng::contextCall;
constexpr const char *MODULE = "libduel_eng";
struct DispatchContext {
    uint16_t cardId, source, serialFlags;
    uint8_t unknown06[4];
    uint16_t selector10, selector12;
};
static_assert(offsetof(DispatchContext,selector10)==10 && offsetof(DispatchContext,selector12)==12);
constexpr uint32_t kTurn = 0x111C60;
// Native names describe caller-side contracts, not full callee semantics.
constexpr uint32_t kSelector5894=0x508A8,kSelector5897=0x52BA8,kSelectorOther=0x51340;
constexpr uint32_t kSelectorOne=0x79CE4,kSelectorTwo=0x7835C;
constexpr uint32_t kSerialQuery=0xDEFA0,kSerialDispatchA=0x79CE4,kSerialDispatchB=0x7B33C;
constexpr uint32_t kRequestCard=0xC04EC,kQueryContext=0x4901C,kRequestContext=0xCA528;
constexpr uint32_t kOwnerRequest=0xBD2B0,kOwnerQuery=0xE366C,kOwnerDispatch=0x93D38;
constexpr uint32_t kEventFiveDispatch=0xF4460,kOtherEventDispatch=0x79EA0;
const DispatchContext &context(SwapCtx &x,uint32_t a){return x.at<DispatchContext>(a);}
uint32_t owner(const DispatchContext &c){return c.source&1u;}
uint32_t event(const DispatchContext &c){return (c.source>>6)&63u;}
uint32_t call(SwapCtx &x,uint32_t fn){return contextCall(x,fn,x.arg(0),x.arg(1),x.arg(2),x.arg(3));}
uint32_t pair(SwapCtx &x,uint32_t fn,uint32_t a,uint32_t b){return contextCall(x,fn,a,b,x.arg(2),x.arg(3));}
void dispatchByCardSelector(SwapCtx &x){
    GuestStack frame(x,16);
    const auto selector=context(x,x.arg(0)).selector10;
    if(selector==5897){x.ret(5897);x.ret(call(x,kSelector5897));}
    else {x.ret(5894);x.ret(call(x,selector==5894?kSelector5894:kSelectorOther));}
}
void dispatchByStoredChoice(SwapCtx &x){
    GuestStack frame(x,16);
    const auto choice=context(x,x.arg(0)).selector12;
    if(choice==2){x.ret(2);x.ret(call(x,kSelectorTwo));}
    else if(choice==1){x.ret(1);x.ret(call(x,kSelectorOne));}
    else x.ret(0);
}
template<uint32_t Next> void dispatchAfterSerialQuery(SwapCtx &x){
    GuestStack frame(x,16);
    const auto a=x.arg(0),b=x.arg(1); const auto &c=context(x,a);
    x.ret(uint32_t(c.serialFlags)<<17);
    if(static_cast<int32_t>(pair(x,kSerialQuery,owner(c),(c.serialFlags>>6)&511u))<0){x.ret(0);return;}
    x.ret(pair(x,Next,a,b));
}
// Mode field depends on whether the opposing/current owner matches the turn.
template<bool MatchOpponent> void requestOpposingCardForTurn(SwapCtx &x){
    GuestStack frame(x,16);
    const auto &c=context(x,x.arg(0)); const auto p=owner(c),opponent=1u-p;
    const auto turn=x.at<uint32_t>(x.addr(kTurn));
    const uint32_t mode=(((MatchOpponent?1u:2u)+uint32_t(turn==(MatchOpponent?opponent:p)))<<4)|1u;
    x.ret(mode);contextCall(x,kRequestCard,opponent,c.cardId,mode,0);x.ret(0);
}
void requestWhenSerialFlagClear(SwapCtx &x){
    GuestStack frame(x,16);
    const auto a=x.arg(0);
    const bool active=(context(x,a).serialFlags&4u)!=0;
    if(active){x.ret(0);return;}
    x.ret(0);const auto value=call(x,kQueryContext);
    contextCall(x,kRequestContext,a,value,0,x.arg(3));x.ret(0);
}
void requestForBothOwners(SwapCtx &x){
    GuestStack frame(x,16);
    const auto a=x.arg(0); const auto first=uint32_t(context(x,a).source&255u);
    x.ret(first);pair(x,kOwnerRequest,first&1u,0);
    x.ret(1);pair(x,kOwnerRequest,1u-owner(context(x,a)),0);x.ret(0);
}
void dispatchWhenOwnerQueryZero(SwapCtx &x){
    GuestStack frame(x,16);
    const auto a=x.arg(0),b=x.arg(1),source=uint32_t(context(x,a).source&255u);
    x.ret(source);
    if(contextCall(x,kOwnerQuery,source&1u,b,x.arg(2),x.arg(3))!=0){x.ret(0);return;}
    x.ret(pair(x,kOwnerDispatch,a,b));
}
void dispatchByEventFive(SwapCtx &x){
    GuestStack frame(x,16);
    const bool five=event(context(x,x.arg(0)))==5;
    x.ret(5);x.ret(call(x,five?kEventFiveDispatch:kOtherEventDispatch));
}
SwapReg r57c20({"libduel_eng.DispatchByCardSelector",MODULE,0x57C20,dispatchByCardSelector});
SwapReg r8d1bc({"libduel_eng.DispatchByStoredChoice",MODULE,0x8D1BC,dispatchByStoredChoice});
SwapReg r898cc({"libduel_eng.DispatchAfterSerialQuery79CE4",MODULE,0x898CC,dispatchAfterSerialQuery<kSerialDispatchA>});
SwapReg r900b8({"libduel_eng.DispatchAfterSerialQuery7B33C",MODULE,0x900B8,dispatchAfterSerialQuery<kSerialDispatchB>});
SwapReg r85ed8({"libduel_eng.RequestOpposingCardForTurnA",MODULE,0x85ED8,requestOpposingCardForTurn<true>});
SwapReg r9de2c({"libduel_eng.RequestOpposingCardForTurnB",MODULE,0x9DE2C,requestOpposingCardForTurn<false>});
SwapReg r96e34({"libduel_eng.RequestWhenSerialFlagClear",MODULE,0x96E34,requestWhenSerialFlagClear});
SwapReg r977a8({"libduel_eng.RequestForBothOwners",MODULE,0x977A8,requestForBothOwners});
SwapReg rf2090({"libduel_eng.DispatchWhenOwnerQueryZero",MODULE,0xF2090,dispatchWhenOwnerQueryZero});
SwapReg rf441c({"libduel_eng.DispatchByEventFiveF441C",MODULE,0xF441C,dispatchByEventFive});
} // namespace

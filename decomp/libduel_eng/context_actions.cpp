/* EU callback context mutation and choice dispatch; see CONTEXT_ACTIONS.md. */
#include "effect_context.h"
#include <stddef.h>
namespace {
using duel_eng::contextCall;
constexpr const char *MODULE = "libduel_eng";
struct ActionContext {
    uint16_t cardId;
    uint8_t sourceLow, sourceHigh;
    uint16_t serialFlags, unknown06;
    uint16_t result08, result10, choice12;
    uint8_t unknown14[6];
    uint32_t payload;
};
static_assert(sizeof(ActionContext)==24 && offsetof(ActionContext,sourceLow)==2);
static_assert(offsetof(ActionContext,result08)==8 && offsetof(ActionContext,result10)==10 && offsetof(ActionContext,choice12)==12 && offsetof(ActionContext,payload)==20);
constexpr uint32_t kQuerySlot=0xDF1D4,kQueryOtherSlot=0xDF368,kRequestSlot=0xCA7A4,kDispatchSlot=0xCA9D0;
constexpr uint32_t kQueryCard=0xDB098,kRequestCard=0xC16C8,kCheckContext=0x49118;
constexpr uint32_t kQueryCardClass=0xFC0F0,kQueryContextFlags=0xDCC04,kResolveOpponent=0xDF088,kRequestOpponent=0xC37E8;
constexpr uint32_t kChoiceA=0x780D8,kChoiceB=0x9D4FC,kOpponentAction=0xBEFEC,kOwnerAction=0xBEBFC,kOtherOpponentAction=0x2DE4C;
ActionContext &context(SwapCtx &x,uint32_t a){return x.at<ActionContext>(a);}
uint32_t source(const ActionContext &c){return c.sourceLow;}
uint32_t owner(const ActionContext &c){return source(c)&1u;}
uint32_t zone(const ActionContext &c){return (source(c)>>1)&31u;}
uint32_t call(SwapCtx &x,uint32_t fn){return contextCall(x,fn,x.arg(0),x.arg(1),x.arg(2),x.arg(3));}
uint32_t querySlot(SwapCtx &x,uint32_t fn,const ActionContext &c){
    x.ret(source(c)<<26);
    return contextCall(x,fn,owner(c),zone(c),x.arg(2),x.arg(3));
}
void storeSlotThenDispatch(SwapCtx &x){
    GuestStack frame(x,16);const auto a=x.arg(0);auto &c=context(x,a);
    c.result10=uint16_t(querySlot(x,kQuerySlot,c));
    x.ret(source(c)<<26);contextCall(x,kDispatchSlot,a,owner(c),zone(c),x.arg(3));x.ret(1);
}
template<uint32_t Query> void requestSlotThenStore(SwapCtx &x){
    GuestStack frame(x,16);auto &c=context(x,x.arg(0));
    querySlot(x,kRequestSlot,c);c.result08=uint16_t(querySlot(x,Query,c));x.ret(1);
}
void storeCardQueryThenRequest(SwapCtx &x){
    GuestStack frame(x,16);auto &c=context(x,x.arg(0));
    x.ret(source(c));c.payload=contextCall(x,kQueryCard,owner(c),11,c.cardId,x.arg(3));
    x.ret(source(c));contextCall(x,kRequestCard,owner(c),11,c.cardId,0);x.ret(1);
}
void checkTwoContextChoices(SwapCtx &x){
    GuestStack frame(x,16);const auto a=x.arg(0);auto &c=context(x,a);
    c.result10=1;x.ret(1);if(!call(x,kCheckContext)){x.ret(0);return;}
    c.result10=0;x.ret(contextCall(x,kCheckContext,a,x.arg(1),x.arg(2),x.arg(3))?2:0);
}
void checkSecondaryCardClass(SwapCtx &x){
    GuestStack frame(x,16);const auto b=x.arg(1);if(!b){x.ret(0);return;}
    if(contextCall(x,kQueryCardClass,context(x,b).cardId,b,x.arg(2),x.arg(3))!=23){x.ret(0);return;}
    x.ret(contextCall(x,kQueryContextFlags,b,x.arg(1),x.arg(2),x.arg(3))!=0);
}
void resolveAndRequestOpponent(SwapCtx &x){
    GuestStack frame(x,16);const auto address=x.arg(0);
    const auto &c=context(x,address);
    const auto payload=x.at<uint16_t>(address+offsetof(ActionContext,payload));
    x.ret(payload);
    const auto result=contextCall(x,kResolveOpponent,1u-owner(c),payload&511u,x.arg(2),x.arg(3));
    if(static_cast<int32_t>(result)>=0){x.ret(owner(c));contextCall(x,kRequestOpponent,1u-owner(c),result,1,x.arg(3));}
    x.ret(0);
}
template<uint32_t ChoiceOne,bool FixedSecond> void dispatchContextChoice(SwapCtx &x){
    GuestStack frame(x,16);const auto &c=context(x,x.arg(0));
    if(c.choice12==1){
        x.ret(1);
        const auto result=contextCall(x,ChoiceOne,x.arg(0),FixedSecond?2u:x.arg(1),x.arg(2),x.arg(3));
        x.ret(FixedSecond?0u:result);
        return;
    }
    else if(c.choice12==2){x.ret(owner(c));contextCall(x,kOpponentAction,1u-owner(c),FixedSecond?2u:1u,1,x.arg(3));}
    x.ret(0);
}
void dispatchOwnerChoice(SwapCtx &x){
    GuestStack frame(x,16);const auto &c=context(x,x.arg(0));
    if(c.choice12==1){x.ret(source(c));contextCall(x,kOwnerAction,owner(c),1,x.arg(2),x.arg(3));}
    else if(c.choice12==2){x.ret(owner(c));contextCall(x,kOtherOpponentAction,1u-owner(c),1,1,x.arg(3));}
    x.ret(0);
}
SwapReg r5fc04({"libduel_eng.StoreSlotThenDispatch",MODULE,0x5FC04,storeSlotThenDispatch});
SwapReg r6160c({"libduel_eng.RequestSlotThenStore",MODULE,0x6160C,requestSlotThenStore<kQuerySlot>});
SwapReg r62990({"libduel_eng.StoreCardQueryThenRequest",MODULE,0x62990,storeCardQueryThenRequest});
SwapReg r63be4({"libduel_eng.RequestSlotThenStoreOther",MODULE,0x63BE4,requestSlotThenStore<kQueryOtherSlot>});
SwapReg r6d640({"libduel_eng.CheckTwoContextChoices",MODULE,0x6D640,checkTwoContextChoices});
SwapReg r7624c({"libduel_eng.CheckSecondaryCardClass",MODULE,0x7624C,checkSecondaryCardClass});
SwapReg r8e950({"libduel_eng.ResolveAndRequestOpponent",MODULE,0x8E950,resolveAndRequestOpponent});
SwapReg r931e4({"libduel_eng.DispatchContextChoiceA",MODULE,0x931E4,dispatchContextChoice<kChoiceA,true>});
SwapReg r94ee8({"libduel_eng.DispatchContextChoiceB",MODULE,0x94EE8,dispatchContextChoice<kChoiceB,false>});
SwapReg r9c0b4({"libduel_eng.DispatchOwnerChoice",MODULE,0x9C0B4,dispatchOwnerChoice});
} // namespace

/* EU callback contracts: record predicates and event dispatch. */
#include "extended_dispatch.h"
namespace {
using namespace duel_eng::extended_dispatch;
constexpr const char *MODULE = "libduel_eng";
void acceptUnlessEventFiveWithEmptyRecord(SwapCtx &x) {
    const auto context=x.arg(0);
    x.ret(event(x,context)!=5 || recordWord(x,kRecordCount,owner(x,context))!=0);
}
void acceptEvent35OrOwnerCardQueryThree(SwapCtx &x) {
    GuestStack frame(x,16); const auto context=x.arg(0);
    if(event(x,context)==35) { x.ret(1); return; }
    const auto s=source(x,context); x.ret(s);
    x.ret(pair(x,native::QueryE1AB0,s&1u,6424)==3);
}
void sourceSlotWordNonzero(SwapCtx &x) {
    const auto context=x.arg(0);
    x.ret(recordWord(x,kSlotWord+zone(x,context)*kSlotStride,owner(x,context))!=0);
}
void requestFixedWhenSerialBitClear(SwapCtx &x) {
    GuestStack frame(x,16); const auto context=x.arg(0);
    if(!(ctx(x,context).serialFlags&4u)) {
        const auto s=source(x,context); x.ret(s);
        invoke(x,native::RequestC0AF4,s&1u,23,1,x.arg(3));
    }
    x.ret(0);
}
void requestPayloadWhenSerialBitClear(SwapCtx &x) {
    GuestStack frame(x,16); const auto context=x.arg(0);
    if(!(ctx(x,context).serialFlags&4u)) {
        const auto s=source(x,context); x.ret(s);
        pair(x,native::RequestBE1CC,s&1u,ctx(x,context).payload&65535u);
    }
    x.ret(0);
}
SwapReg r74ea8({"libduel_eng.AcceptUnlessEventFiveWithEmptyRecord",MODULE,0x74EA8,acceptUnlessEventFiveWithEmptyRecord});
SwapReg r75058({"libduel_eng.AcceptEvent35OrOwnerCardQueryThree",MODULE,0x75058,acceptEvent35OrOwnerCardQueryThree});
SwapReg r76cdc({"libduel_eng.Query67810WhenOwnerRecordGateSet",MODULE,0x76CDC,recordGate<native::Query67810>});
SwapReg r77338({"libduel_eng.IsSourceSlotWordNonzero",MODULE,0x77338,sourceSlotWordNonzero});
SwapReg r81730({"libduel_eng.RequestFixedWhenSerialBitClear",MODULE,0x81730,requestFixedWhenSerialBitClear});
SwapReg r85930({"libduel_eng.RequestPayloadWhenSerialBitClear",MODULE,0x85930,requestPayloadWhenSerialBitClear});
SwapReg r91f64({"libduel_eng.DispatchEvent15OrDefault",MODULE,0x91F64,eventDispatch<15,native::Dispatch7B33C,native::Dispatch7A2DC>});
SwapReg r9aa34({"libduel_eng.DispatchEventTwoOrDefault",MODULE,0x9AA34,eventDispatch<2,native::Dispatch7B748,native::Dispatch79EA0>});
SwapReg r9aa78({"libduel_eng.DispatchEventFiveOrDefault",MODULE,0x9AA78,eventDispatch<5,native::Dispatch7B748,native::Dispatch8EF2C>});
SwapReg r9b4c8({"libduel_eng.DispatchEvent25OrDefault",MODULE,0x9B4C8,eventDispatch<25,native::Dispatch93090,native::Dispatch7B748>});
}

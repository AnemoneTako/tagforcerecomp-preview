/* EU callback contracts: signed and context predicates. */
#include "extended_dispatch.h"
namespace {
using namespace duel_eng::extended_dispatch;
constexpr const char *MODULE = "libduel_eng";
void twoForEvent35OrOwnerQueryFive(SwapCtx &x) {
    GuestStack frame(x,16); const auto context=x.arg(0);
    if(event(x,context)==35) { x.ret(2); return; }
    const auto s=source(x,context); x.ret(s);
    x.ret(pair(x,native::Query49480,context,s&1u)==5?2:0);
}
void opposingRecordCountOneThroughThree(SwapCtx &x) {
    const auto count=recordWord(x,kRecordCount,1u-owner(x,x.arg(0)));
    x.ret(count>=1&&count<=3);
}
void querySerialAfterContextGate(SwapCtx &x) {
    GuestStack frame(x,16); const auto context=x.arg(0);
    if(!call(x,native::Query678B8)) { x.ret(0); return; }
    const auto serial=uint32_t(ctx(x,context).serialFlags); x.ret(serial<<17);
    x.ret(signedValue(pair(x,native::QueryDEFA0,owner(x,context),(serial>>6)&511u))>=0);
}
void queryOpponentCardAbsentInPhaseTwo(SwapCtx &x) {
    GuestStack frame(x,16); const auto context=x.arg(0);
    if(word(x,kPhase)!=2) { x.ret(0); return; }
    x.ret(1); x.ret(pair(x,native::QueryDA28C,1u-owner(x,context),4888)==0);
}
void queryContextAfterMatchingOwnerGate(SwapCtx &x) {
    GuestStack frame(x,16); const auto context=x.arg(0), argument=x.arg(1), s=source(x,context); x.ret(s);
    if(!pair(x,native::QueryD8914,s&1u,s&1u)) { x.ret(0); return; }
    x.ret(pair(x,native::Query67A50,context,argument));
}
void twoWhenContextAndCountAtLeastTwo(SwapCtx &x) {
    GuestStack frame(x,16); const auto context=x.arg(0);
    if(!call(x,native::Query67810)) { x.ret(0); return; }
    x.ret(signedValue(first(x,native::Query49118,context))>=2?2:0);
}
void queryContextAfterOwnerCardGate(SwapCtx &x) {
    GuestStack frame(x,16); const auto context=x.arg(0), argument=x.arg(1), s=source(x,context); x.ret(s);
    if(!pair(x,native::QueryEA298,s&1u,ctx(x,context).cardId)) { x.ret(0); return; }
    x.ret(pair(x,native::Query678B8,context,argument));
}
SwapReg r71284({"libduel_eng.QueryContext6FB8CAfterOwnerGate",MODULE,0x71284,ownerChained<native::QueryD8574,native::Query6FB8C>});
SwapReg r720a4({"libduel_eng.TwoForEvent35OrOwnerQueryFive",MODULE,0x720A4,twoForEvent35OrOwnerQueryFive});
SwapReg r72a94({"libduel_eng.OpposingRecordCountOneThroughThree",MODULE,0x72A94,opposingRecordCountOneThroughThree});
SwapReg r731f0({"libduel_eng.QuerySerialAfterContextGate",MODULE,0x731F0,querySerialAfterContextGate});
SwapReg r74004({"libduel_eng.QueryOpponentCardAbsentInPhaseTwo",MODULE,0x74004,queryOpponentCardAbsentInPhaseTwo});
SwapReg r745c8({"libduel_eng.QueryContextAfterMatchingOwnerGate",MODULE,0x745C8,queryContextAfterMatchingOwnerGate});
SwapReg r74618({"libduel_eng.QueryContext705FCAfterOwnerGate",MODULE,0x74618,ownerChained<native::QueryE2BB0,native::Query705FC>});
SwapReg r74664({"libduel_eng.QueryContext67810ThenPredicate67844",MODULE,0x74664,chained<native::Query67810,native::Query67844,Gate::Nonzero,true>});
SwapReg r74714({"libduel_eng.TwoWhenContextAndCountAtLeastTwo",MODULE,0x74714,twoWhenContextAndCountAtLeastTwo});
SwapReg r74e58({"libduel_eng.QueryContextAfterOwnerCardGate",MODULE,0x74E58,queryContextAfterOwnerCardGate});
}

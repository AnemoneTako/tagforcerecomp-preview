/* EU conditional callback dispatch. Exact event/group/phase gates. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
template<uint32_t Fn> void onlyGroupZero(SwapCtx &x) {
    GuestStack frame(x,16);
    if (x.at<uint8_t>(x.arg(0)+3)&0x30u) { x.ret(1); return; }
    x.ret(0); x.ret(contextCall(x,Fn,x.arg(0),x.arg(1),x.arg(2),x.arg(3)));
}
template<uint32_t Fn,uint32_t Event,bool Equal> void eventGate(SwapCtx &x) {
    GuestStack frame(x,16);
    const uint32_t event=(x.at<uint16_t>(x.arg(0)+2)>>6)&63u;
    if ((event==Event)!=Equal) { x.ret(1); return; }
    x.ret(Event); x.ret(contextCall(x,Fn,x.arg(0),x.arg(1),x.arg(2),x.arg(3)));
}
void onlyEmptyPayload(SwapCtx &x) {
    GuestStack frame(x,16);
    if (x.at<uint32_t>(x.arg(0)+20)) { x.ret(1); return; }
    x.ret(0); x.ret(contextCall(x,0x5C4D8,x.arg(0),x.arg(1),x.arg(2),x.arg(3)));
}
template<uint32_t Fn,uint32_t Phase> void phaseGate(SwapCtx &x) {
    GuestStack frame(x,16);
    if (x.at<uint32_t>(x.addr(offsetOf(kDuelPhase)))!=Phase) { x.ret(0); return; }
    x.ret(Phase); x.ret(contextCall(x,Fn,x.arg(0),x.arg(1),x.arg(2),x.arg(3)));
}
SwapReg reg_GroupZero17230({"libduel_eng.Call17230ForGroupZero", MODULE, 0x17268, onlyGroupZero<0x17230>});
SwapReg reg_GroupZero15B94({"libduel_eng.Call15B94ForGroupZero", MODULE, 0x19DF0, onlyGroupZero<0x15B94>});
SwapReg reg_Event22({"libduel_eng.Call5C820ForEvent22", MODULE, 0x5DD2C, eventGate<0x5C820, 22, true>});
SwapReg reg_UnlessEvent15({"libduel_eng.Call614F0UnlessEvent15", MODULE, 0x5FB84, eventGate<0x614F0, 15, false>});
SwapReg reg_Event2A({"libduel_eng.Call610BCForEvent2", MODULE, 0x6165C, eventGate<0x610BC, 2, true>});
SwapReg reg_Event15({"libduel_eng.Call602A4ForEvent15", MODULE, 0x6309C, eventGate<0x602A4, 15, true>});
SwapReg reg_EmptyPayload({"libduel_eng.Call5C4D8ForZeroPayload", MODULE, 0x63BB4, onlyEmptyPayload});
SwapReg reg_Phase2({"libduel_eng.Call67810ForPhase2", MODULE, 0x687B8, phaseGate<0x67810, 2>});
SwapReg reg_Phase3({"libduel_eng.Call678B8ForPhase3", MODULE, 0x6F47C, phaseGate<0x678B8, 3>});
SwapReg reg_Event2B({"libduel_eng.Call7263CForEvent2", MODULE, 0x725C4, eventGate<0x7263C, 2, true>});
} // namespace

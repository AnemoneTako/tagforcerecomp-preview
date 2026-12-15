/* EU context callbacks; preserve native call and return contracts. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
uint32_t event(SwapCtx &x) { return (x.at<uint16_t>(x.arg(0)+2)>>6)&63u; }
void eventSixOrSeven(SwapCtx &x) { const uint32_t e=event(x); x.ret(e==6||e==7); }
/* Context payload bit1 is compared with the source owner. */
void event29PayloadOwner(SwapCtx &x) { x.ret(event(x)==29 && ((x.at<uint8_t>(x.arg(0)+21)>>1)&1u)==owner(x)); }
void event22DifferentPayloadOwner(SwapCtx &x) { x.ret(event(x)==22 && ((x.at<uint8_t>(x.arg(0)+21)>>1)&1u)!=owner(x)?2:0); }
template<bool Same,uint32_t Phase,bool Below=false,bool ExactOpposite=false> void turnPhase(SwapCtx &x) {
    const bool match=sourceOwnerMatchesTurn(x);
    const bool accepted=ExactOpposite?x.at<uint32_t>(x.addr(offsetOf(kDuelTurnPlayer)))==1u-owner(x):match==Same;
    if (!accepted) { x.ret(0); return; }
    const uint32_t phase=x.at<uint32_t>(x.addr(offsetOf(kDuelPhase)));
    x.ret(Below?phase<Phase:phase==Phase);
}
void compareContextOwners(SwapCtx &x) {
    const uint32_t other=x.arg(1);
    x.ret(other && (x.at<uint8_t>(other+2)&1u)!=owner(x));
}
SwapReg reg_IsEventSixOrSeven({"libduel_eng.IsEventSixOrSeven", MODULE, 0x68E6C, eventSixOrSeven});
SwapReg reg_IsEvent29PayloadOwner({"libduel_eng.IsEvent29PayloadOwner", MODULE, 0x6A980, event29PayloadOwner});
SwapReg reg_MapEvent22DifferentPayloadOwnerToTwo({"libduel_eng.MapEvent22DifferentPayloadOwnerToTwo", MODULE, 0x70904, event22DifferentPayloadOwner});
SwapReg reg_IsOpponentTurnPhaseOne({"libduel_eng.IsOpponentTurnPhaseOne", MODULE, 0x6F5FC, turnPhase<false, 1>});
SwapReg reg_IsOwnerTurnPhaseBelowFour({"libduel_eng.IsOwnerTurnPhaseBelowFour", MODULE, 0x6F630, turnPhase<true, 4, true>});
SwapReg reg_IsOpponentTurnPhaseTwo({"libduel_eng.IsOpponentTurnPhaseTwo", MODULE, 0x72B40, turnPhase<false, 2, false, true>});
SwapReg reg_IsOpponentTurnPhaseBelowFour({"libduel_eng.IsOpponentTurnPhaseBelowFour", MODULE, 0x73E10, turnPhase<false, 4, true, true>});
SwapReg reg_IsOpponentTurnPhaseThree({"libduel_eng.IsOpponentTurnPhaseThree", MODULE, 0x774DC, turnPhase<false, 3>});
SwapReg reg_HaveDifferentContextOwnersAtF754({"libduel_eng.HaveDifferentContextOwnersAtF754", MODULE, 0xF754, compareContextOwners});
SwapReg reg_HaveDifferentContextOwnersAtF804({"libduel_eng.HaveDifferentContextOwnersAtF804", MODULE, 0xF804, compareContextOwners});
} // namespace

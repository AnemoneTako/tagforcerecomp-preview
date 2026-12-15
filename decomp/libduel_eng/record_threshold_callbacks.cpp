/* EU context callbacks; preserve native call and return contracts. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
constexpr uint32_t kRecord=0x10E4EC;
/* Record words have distinct signed/unsigned threshold contracts. */
template<uint32_t Offset,bool Opposite> uint32_t recordWord(SwapCtx &x) {
    return x.at<uint32_t>(x.addr(kRecord+(owner(x)^uint32_t(Opposite))*kPlayerRecordStride+Offset));
}
void opponentWordBelow3001(SwapCtx &x) { x.ret(static_cast<int32_t>(recordWord<0,true>(x))<3001); }
void ownerWordThreshold(SwapCtx &x) { x.ret(static_cast<int32_t>(recordWord<0,false>(x))<2?1:2); }
void ownerDeckNonempty(SwapCtx &x) { x.ret(recordWord<0x10,false>(x)!=0); }
void ownerDeckMode(SwapCtx &x) { x.ret(recordWord<0x10,false>(x)?2:0); }
void opponentHandAtLeastEight(SwapCtx &x) { x.ret(recordWord<0xC,true>(x)>=8); }
void opponentGraveyardNonempty(SwapCtx &x) { x.ret(recordWord<0x14,true>(x)!=0); }
void opponentHandExactlyFour(SwapCtx &x) { x.ret(recordWord<0xC,true>(x)==4); }
void opponentWord1CNonempty(SwapCtx &x) { x.ret(recordWord<0x1C,true>(x)!=0); }
void ownerHandEmpty(SwapCtx &x) { x.ret(recordWord<0xC,false>(x)==0); }
void opponentWord18AtLeastTwo(SwapCtx &x) { x.ret(recordWord<0x18,true>(x)>=2); }
SwapReg reg_IsOpponentRecordWord0Below3001({"libduel_eng.IsOpponentRecordWord0Below3001", MODULE, 0x6A9BC, opponentWordBelow3001});
SwapReg reg_MapOwnerRecordWord0ToOneOrTwo({"libduel_eng.MapOwnerRecordWord0ToOneOrTwo", MODULE, 0x6B068, ownerWordThreshold});
SwapReg reg_IsOwnerDeckNonemptyAt6EB30({"libduel_eng.IsOwnerDeckNonemptyAt6EB30", MODULE, 0x6EB30, ownerDeckNonempty});
SwapReg reg_MapOwnerDeckNonemptyToTwo({"libduel_eng.MapOwnerDeckNonemptyToTwo", MODULE, 0x71CD0, ownerDeckMode});
SwapReg reg_HasOpponentEightHandCards({"libduel_eng.HasOpponentEightHandCards", MODULE, 0x72B7C, opponentHandAtLeastEight});
SwapReg reg_IsOpponentGraveyardNonempty({"libduel_eng.IsOpponentGraveyardNonempty", MODULE, 0x72BE8, opponentGraveyardNonempty});
SwapReg reg_HasOpponentExactlyFourHandCards({"libduel_eng.HasOpponentExactlyFourHandCards", MODULE, 0x73DD4, opponentHandExactlyFour});
SwapReg reg_IsOpponentRecordWord1CNonzero({"libduel_eng.IsOpponentRecordWord1CNonzero", MODULE, 0x73EAC, opponentWord1CNonempty});
SwapReg reg_IsOwnerHandEmpty({"libduel_eng.IsOwnerHandEmpty", MODULE, 0x750F4, ownerHandEmpty});
SwapReg reg_IsOpponentRecordWord18AtLeastTwo({"libduel_eng.IsOpponentRecordWord18AtLeastTwo", MODULE, 0x76B64, opponentWord18AtLeastTwo});
} // namespace

/* EU player-record predicates; do not infer unknown field semantics. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
constexpr uint32_t kRecord = 0x10E4EC;
uint32_t record(SwapCtx &x,uint32_t side) { return x.addr(kRecord+(side&1u)*kPlayerRecordStride); }
template<uint32_t Offset, bool Opposite> uint32_t playerWord(SwapCtx &x) {
    return x.at<uint32_t>(record(x,owner(x)^uint32_t(Opposite))+Offset);
}
void ownerFlag25(SwapCtx &x) { x.ret((playerWord<0x11C,false>(x)>>25)&1u); }
template<uint32_t Id> void fieldIdEquals(SwapCtx &x) {
    x.ret((x.at<uint16_t>(record(x,owner(x))+0xF8)&0x1FFFu)==Id);
}
void ownerHandBelowSeven(SwapCtx &x) { x.ret(playerWord<0xC,false>(x)<7); }
void selectedDeckNonzero(SwapCtx &x) {
    const uint32_t side=owner(x)^((x.at<uint8_t>(x.arg(0)+3)>>6)&1u);
    x.ret(x.at<uint32_t>(record(x,side)+0x10)!=0);
}
void ownerWord18Nonzero(SwapCtx &x) { x.ret(playerWord<0x18,false>(x)!=0); }
void opponentHandNonzero(SwapCtx &x) { x.ret(playerWord<0xC,true>(x)!=0); }
void ownerDeckAtLeastThree(SwapCtx &x) { x.ret(playerWord<0x10,false>(x)>=3); }
void opponentDeckNonzero(SwapCtx &x) { x.ret(playerWord<0x10,true>(x)!=0); }
void opponentHandAtLeastFour(SwapCtx &x) { x.ret(playerWord<0xC,true>(x)>=4); }
SwapReg reg_OwnerFlag25({"libduel_eng.IsOwnerPlayerFlag25Set", MODULE, 0x16E54, ownerFlag25});
SwapReg reg_FieldIdZero({"libduel_eng.IsOwnerFieldOffsetF8IdZero", MODULE, 0x17230, fieldIdEquals<0>});
SwapReg reg_OwnerHandBelowSeven({"libduel_eng.IsOwnerHandBelowSeven", MODULE, 0x199E8, ownerHandBelowSeven});
SwapReg reg_FieldId175E({"libduel_eng.IsOwnerFieldOffsetF8Id175E", MODULE, 0x1B7F4, fieldIdEquals<0x175E>});
SwapReg reg_SelectedDeckNonzero({"libduel_eng.IsSelectedSideDeckNonempty", MODULE, 0x67C00, selectedDeckNonzero});
SwapReg reg_OwnerWord18Nonzero({"libduel_eng.IsOwnerRecordWord18Nonzero", MODULE, 0x67F04, ownerWord18Nonzero});
SwapReg reg_OpponentHandNonzero({"libduel_eng.IsOpponentHandNonempty", MODULE, 0x68B88, opponentHandNonzero});
SwapReg reg_OwnerDeckAtLeastThree({"libduel_eng.HasOwnerThreeDeckCards", MODULE, 0x6C578, ownerDeckAtLeastThree});
SwapReg reg_OpponentDeckNonzero({"libduel_eng.IsOpponentDeckNonempty", MODULE, 0x6DFB8, opponentDeckNonzero});
SwapReg reg_OpponentHandAtLeastFour({"libduel_eng.HasOpponentFourHandCards", MODULE, 0x6E290, opponentHandAtLeastFour});
} // namespace

/* EU-generated eight-byte call-throughs from the first exact-match batch. */
#include "../common/swap.h"
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

uint32_t callLocalWithArgumentOverride(SwapCtx &x, uint32_t function, int argument, uint32_t value) {
    uint32_t args[8];
    for (int i = 0; i < 8; i++) args[i] = x.arg(i);
    args[argument] = value;
    return x.callLocal(function, args[0], args[1], args[2], args[3], args[4], args[5], args[6], args[7]);
}

void swap_RunDuelRoutineWithSecondArgumentZero(SwapCtx &x) {
    x.ret(callLocalWithArgumentOverride(x, fn::RunDuelRoutineWithSecondArgumentZero, 1, 0));
}
SwapReg reg_RunDuelRoutineWithSecondArgumentZero({"libduel_eng.RunDuelRoutineWithSecondArgumentZero (guess)", MODULE,
    fn::RunDuelRoutineWithSecondArgumentZeroWrapper, swap_RunDuelRoutineWithSecondArgumentZero});

void swap_IsRequestFlag49Set(SwapCtx &x) {
    x.ret(callLocalWithArgumentOverride(x, fn::IsDuelRequestFlagSet, 0, 49));
}
SwapReg reg_IsRequestFlag49Set({"libduel_eng.IsRequestFlag49Set", MODULE, fn::IsRequestFlag49Set, swap_IsRequestFlag49Set, true});

void swap_IsRequestFlag50Set(SwapCtx &x) {
    x.ret(callLocalWithArgumentOverride(x, fn::IsDuelRequestFlagSet, 0, 50));
}
SwapReg reg_IsRequestFlag50Set({"libduel_eng.IsRequestFlag50Set", MODULE, fn::IsRequestFlag50Set, swap_IsRequestFlag50Set, true});

void swap_FindDuelCardUseEntry(SwapCtx &x) {
    x.ret(callLocalWithArgumentOverride(x, fn::FindDuelCardUseIndex, 0, x.arg(0)));
}
SwapReg reg_FindDuelCardUseEntry({"libduel_eng.FindDuelCardUseEntry (guess)", MODULE, fn::FindDuelCardUseEntry, swap_FindDuelCardUseEntry, true});

void swap_CountAvailableMonsterZonesForSecondArgument(SwapCtx &x) {
    x.ret(callLocalWithArgumentOverride(x, fn::CountAvailableMonsterZones, 0, x.arg(1)));
}
SwapReg reg_CountAvailableMonsterZonesForSecondArgument({"libduel_eng.CountAvailableMonsterZonesForSecondArgument", MODULE,
    fn::CountAvailableMonsterZonesForSecondArgument, swap_CountAvailableMonsterZonesForSecondArgument, true});

void swap_CountSlotEffectCode0x1513(SwapCtx &x) {
    x.ret(callLocalWithArgumentOverride(x, fn::CountFieldCardEffectEntries, 2, 5395));
}
SwapReg reg_CountSlotEffectCode0x1513({"libduel_eng.CountSlotEffectCode0x1513", MODULE, fn::CountSlotEffectCode0x1513, swap_CountSlotEffectCode0x1513, true});

void swap_CountSlotEffectCode0x1A90(SwapCtx &x) {
    x.ret(callLocalWithArgumentOverride(x, fn::CountFieldCardEffectEntries, 2, 6800));
}
SwapReg reg_CountSlotEffectCode0x1A90({"libduel_eng.CountSlotEffectCode0x1A90", MODULE, fn::CountSlotEffectCode0x1A90, swap_CountSlotEffectCode0x1A90, true});

void swap_CountSlotEffectCode0x1439(SwapCtx &x) {
    x.ret(callLocalWithArgumentOverride(x, fn::CountFieldCardEffectEntries, 2, 5177));
}
SwapReg reg_CountSlotEffectCode0x1439({"libduel_eng.CountSlotEffectCode0x1439", MODULE, fn::CountSlotEffectCode0x1439, swap_CountSlotEffectCode0x1439, true});

void swap_CountFaceUpFieldCardsWithoutExcludedSlot(SwapCtx &x) {
    x.ret(callLocalWithArgumentOverride(x, fn::CountFaceUpFieldCards, 2, 0xFFFFFFFFu));
}
SwapReg reg_CountFaceUpFieldCardsWithoutExcludedSlot({"libduel_eng.CountFaceUpFieldCardsWithoutExcludedSlot (guess)", MODULE,
    fn::CountFaceUpFieldCardsWithoutExcludedSlot, swap_CountFaceUpFieldCardsWithoutExcludedSlot});

void swap_CountMonsterCardsWithAttributeWithoutExcludedSlot(SwapCtx &x) {
    x.ret(callLocalWithArgumentOverride(x, fn::CountMonsterCardsWithAttribute, 2, 0xFFFFFFFFu));
}
SwapReg reg_CountMonsterCardsWithAttributeWithoutExcludedSlot({"libduel_eng.CountMonsterCardsWithAttributeWithoutExcludedSlot (guess)", MODULE,
    fn::CountMonsterCardsWithAttributeWithoutExcludedSlot, swap_CountMonsterCardsWithAttributeWithoutExcludedSlot});

}  // namespace

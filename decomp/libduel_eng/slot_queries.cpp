/* Small lookups into the per-player duel record and field-card slot tables. */
#include "../common/swap.h"
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

constexpr uint32_t kUnknown0184d16dNid = 0x0184D16D;   /* (card id): meaning not mapped; zero means the card is not usable here */

/* Address of one field-card slot: FieldCardSlot[player & 1][slot]. */
void swap_GetFieldCardSlotAddress(SwapCtx &x) {
    const uint32_t address = kFieldCardSlots + (x.arg(0) & 1u) * kPlayerRecordStride + x.arg(1) * kFieldCardSlotStride;
    x.ret(address);
}
SwapReg reg_GetFieldCardSlotAddress({"libduel_eng.GetFieldCardSlotAddress", MODULE, offsetOf(0x09F42DE8), swap_GetFieldCardSlotAddress, true});

/* Returns the slot's unknown0C word, or 0 when the slot's effective card id is rejected by the 0x0184D16D import. */
void swap_GetFieldCardUnknown0C(SwapCtx &x) {
    const uint32_t player = x.arg(0);
    const uint32_t slotIndex = x.arg(1);
    const uint32_t effectiveId = x.callLocal(fn::GetEffectiveFieldCardId, player, slotIndex);
    if (x.callNid(kUnknown0184d16dNid, effectiveId) == 0) {
        x.ret(0);
        return;
    }
    x.ret(fieldCardSlot(x, player, (int32_t)slotIndex).unknown0C);
}
SwapReg reg_GetFieldCardUnknown0C({"libduel_eng.GetFieldCardUnknown0C", MODULE, offsetOf(0x09F4AAF8), swap_GetFieldCardUnknown0C, false});

/* Card count of the extra deck, deck, graveyard or zone-F list for one player; 0 for any other zone. */
void swap_GetCardCountForListZone(SwapCtx &x) {
    const uint32_t record = playerRecord(x.arg(0));
    switch (x.arg(1)) {
    case kZoneExtraDeck: x.ret(x.at<uint32_t>(record + kRecordExtraDeckCount)); return;
    case kZoneDeck: x.ret(x.at<uint32_t>(record + kRecordDeckCount)); return;
    case kZoneGraveyard: x.ret(x.at<uint32_t>(record + kRecordGraveyardCount)); return;
    case kZoneF: x.ret(x.at<uint32_t>(record + kRecordCount1C)); return;
    default: x.ret(0); return;
    }
}
SwapReg reg_GetCardCountForListZone({"libduel_eng.GetCardCountForListZone", MODULE, offsetOf(0x09EB30E8), swap_GetCardCountForListZone, true});
}

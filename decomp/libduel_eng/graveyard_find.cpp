/* Search the packed UID entries for one player's Graveyard. */
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

struct GraveyardUidEntry {
    uint8_t unknown00;
    uint8_t uidLowBit;
    uint16_t uidHighBits;
};
static_assert(sizeof(GraveyardUidEntry) == 4, "Graveyard UID entry layout");

void swap_FindGraveyardIndexByUid(SwapCtx &x) {
    const uint32_t record = playerRecord(x.arg(0));
    const uint32_t requestedUid = x.arg(1);
    const uint32_t count = x.at<uint32_t>(record + kRecordGraveyardCount);

    for (uint32_t index = 0; index < count; ++index) {
        const uint32_t address = record + kRecordGraveyardUidEntries + index * sizeof(GraveyardUidEntry);
        const GraveyardUidEntry &entry = x.at<GraveyardUidEntry>(address);
        const uint32_t uid = ((((uint32_t)entry.uidHighBits >> 6) & 0xFFu) << 1) | (entry.uidLowBit & 1u);
        if (uid == requestedUid) {
            x.ret(index);
            return;
        }
    }

    x.ret(0xFFFFFFFFu);
}
SwapReg reg_FindGraveyardIndexByUid({"libduel_eng.FindGraveyardIndexByUid", MODULE, offsetOf(0x09F4A7A0), swap_FindGraveyardIndexByUid, true});
}

/* libduel_eng: searches for cards by their duel-instance UID. */
#include "../common/swap.h"
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

void swap_FindDeckIndexByUid(SwapCtx &x) {
    const uint32_t player = x.arg(0) & 1u;
    const uint32_t requestedUid = x.arg(1);
    const uint32_t record = playerRecord(player);
    const uint32_t deckCount = x.at<uint32_t>(record + kRecordDeckCount);

    for (uint32_t index = 0; index < deckCount; ++index) {
        const uint32_t entryAddress = record + kRecordDeckUidEntriesOffset + index * (uint32_t)sizeof(DuelDeckUidEntry);
        const DuelDeckUidEntry &entry = x.at<DuelDeckUidEntry>(entryAddress);
        const uint32_t uid = ((((uint32_t)entry.uidHighBits >> 6) & 0xFFu) << 1) | (entry.uidLowBit & 1u);
        if (uid == requestedUid) {
            x.ret(index);
            return;
        }
    }

    x.ret(0xFFFFFFFFu);
}

SwapReg reg_FindDeckIndexByUid({"libduel_eng.FindDeckIndexByUid", MODULE, fn::FindDeckIndexByUid, swap_FindDeckIndexByUid, true});

}  // namespace

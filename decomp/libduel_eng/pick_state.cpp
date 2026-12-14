/* Return the address of a four-byte pick-list entry at the requested index. */
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

void swap_GetDuelPickCardAddressByIndex(SwapCtx &x) {
    x.ret(kDuelPickCardEntries + x.arg(0) * 4u);
}
SwapReg reg_GetDuelPickCardAddressByIndex({"libduel_eng.GetDuelPickCardAddressByIndex", MODULE, fn::GetDuelPickCardAddressByIndex, swap_GetDuelPickCardAddressByIndex, true});

/* FUN_09eb2c34(index): zone code stored in that pick-list entry's location pair. */
void swap_GetDuelPickZoneByIndex(SwapCtx &x) {
    x.ret(x.at<uint8_t>(kDuelPickLocations + x.arg(0) * 2u));
}
SwapReg reg_GetDuelPickZoneByIndex({"libduel_eng.GetDuelPickZoneByIndex", MODULE, fn::GetDuelPickZoneByIndex, swap_GetDuelPickZoneByIndex, true});
}

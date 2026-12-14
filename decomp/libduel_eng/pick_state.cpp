/* Return the address of a four-byte pick-list entry at the requested index. */
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

void swap_GetDuelPickCardAddressByIndex(SwapCtx &x) {
    x.ret(kDuelPickCardEntries + x.arg(0) * 4u);
}
SwapReg reg_GetDuelPickCardAddressByIndex({"libduel_eng.GetDuelPickCardAddressByIndex", MODULE, fn::GetDuelPickCardAddressByIndex, swap_GetDuelPickCardAddressByIndex, true});
}

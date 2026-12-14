/* Store the selected index in the active duel pick list. */
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

void swap_SetDuelPickIndex(SwapCtx &x) {
    x.at<uint32_t>(kDuelPickCurrentIndex) = x.arg(0);
}
void pickIndexRegions(SwapCtx &, Regions &out) { out.push_back({kDuelPickCurrentIndex, 4}); }
SwapReg reg_SetDuelPickIndex({"libduel_eng.SetDuelPickIndex", MODULE, fn::SetDuelPickIndex, swap_SetDuelPickIndex, false, pickIndexRegions});

/* FUN_09eb2b8c(): number of entries in the active duel pick list. */
void swap_GetDuelPickEntryCount(SwapCtx &x) {
    x.ret(x.at<DuelPickStateHeader>(kDuelPickStateHeader).count);
}
SwapReg reg_GetDuelPickEntryCount({"libduel_eng.GetDuelPickEntryCount", MODULE, fn::GetDuelPickEntryCount, swap_GetDuelPickEntryCount, true});
}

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
}

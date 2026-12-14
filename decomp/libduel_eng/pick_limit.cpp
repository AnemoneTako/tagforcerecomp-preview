/* Return the maximum number of entries selectable for the current pick-list kind. */
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

void swap_GetDuelPickLimit(SwapCtx &x) {
    const DuelPickStateHeader &pick = x.at<DuelPickStateHeader>(kDuelPickStateHeader);
    const int32_t kind = pick.kind;
    const uint32_t availableEntries = pick.count;

    if (kind < 6) {
        x.ret(0);
        return;
    }
    if (kind == 0x26 || kind == 0x47 || kind == 0x48) {
        x.ret(availableEntries);
        return;
    }

    uint32_t kindLimit = 1;
    if (kind > 6 && kind < 0x26) kindLimit = (uint32_t)(kind - 6);
    else if (kind > 0x27 && kind < 0x47) kindLimit = (uint32_t)(kind - 0x27);

    x.ret(availableEntries < kindLimit ? availableEntries : kindLimit);
}
SwapReg reg_GetDuelPickLimit({"libduel_eng.GetDuelPickLimit", MODULE, fn::GetDuelPickLimit, swap_GetDuelPickLimit, true});
}

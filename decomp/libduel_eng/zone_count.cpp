/* Count the selectable monster zones for one player. */
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

void swap_CountSelectableMonsterZones(SwapCtx &x) {
    const uint32_t player = x.arg(0);
    uint32_t selectableCount = 0;

    for (int32_t zone = kMonsterZoneFirst; zone < kMonsterZoneEnd; ++zone) {
        if (x.callLocal(fn::CanSelectFieldZone, player, (uint32_t)zone) != 0) {
            ++selectableCount;
        }
    }

    x.ret(selectableCount);
}
SwapReg reg_CountSelectableMonsterZones({"libduel_eng.CountSelectableMonsterZones", MODULE, fn::CountSelectableMonsterZones, swap_CountSelectableMonsterZones, true});
}

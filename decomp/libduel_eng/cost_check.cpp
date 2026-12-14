/* Check whether a player has enough life points for the field's repeated cost. */
#include "duel_data.h"

#define MODULE "libduel_eng"

namespace {
using namespace duel_eng;

void swap_CanPayCardCost(SwapCtx &x) {
    const uint32_t player = x.arg(0) & 1u;
    const uint32_t cardId = x.arg(1);

    if (x.callLocal(fn::IsCardNameRestricted, cardId, kNoRestrictionTarget) == 0) {
        const uint32_t copies = x.callLocal(fn::CountActiveFieldCardsWithId, kCostIncreasingCardId);
        const uint32_t requiredLifePoints = copies * kCostPerCopy;
        const uint32_t lifePoints = x.at<uint32_t>(playerRecord(player) + kRecordLifePoints);
        x.ret((int32_t)requiredLifePoints < (int32_t)lifePoints ? 1u : 0u);
        return;
    }

    x.ret(0);
}
SwapReg reg_CanPayCardCost({"libduel_eng.CanPayCardCost", MODULE, fn::CanPayCardCost, swap_CanPayCardCost, true});
}

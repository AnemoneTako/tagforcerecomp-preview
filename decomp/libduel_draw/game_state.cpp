/* libduel_draw: small reads from duel state, series results, view state, and duel options. */
#include "../common/ehsys.h"
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

/* FUN_09a17cd8(): address of the current pad state used by the duel view. */
static void swap_GetDuelPadState(SwapCtx &x) {
    x.ret(x.callNidKeepRegs(ehsys::nid::GetInput));
}
static SwapReg reg_GetDuelPadState({"libduel_draw.GetDuelPadState", MODULE, offsetOf(0x09A17CD8), swap_GetDuelPadState, true});

/* FUN_09a17ce0(): clears the 32-byte duel-view state and returns its address. */
static void viewStateRegions(SwapCtx &, Regions &out) { out.push_back({kDuelViewState, sizeof(DuelViewState)}); }
static void swap_ClearDuelViewState(SwapCtx &x) {
    x.c->r[4] = kDuelViewState;
    x.c->r[5] = 0;
    x.c->r[6] = sizeof(DuelViewState);
    x.ret(x.callNidKeepRegs(ehsys::nid::MemSet));
}
static SwapReg reg_ClearDuelViewState({"libduel_draw.ClearDuelViewState", MODULE, offsetOf(0x09A17CE0), swap_ClearDuelViewState, false, viewStateRegions});

/* FUN_09a17d14(): true unless game-state byte +0x119 is 2. */
static void swap_IsGameFlag119NotTwo(SwapCtx &x) {
    const uint32_t gameState = x.callNidKeepRegs(ehsys::nid::GetDuelGameState);
    x.ret(x.at<DuelGameState>(gameState).gameFlag119 != 2);
}
static SwapReg reg_IsGameFlag119NotTwo({"libduel_draw.IsGameFlag119NotTwo", MODULE, offsetOf(0x09A17D14), swap_IsGameFlag119NotTwo, true});

/* FUN_09a17d3c(player, duel): the selected player's result in a duel series, or -1 when unavailable. */
static void swap_GetSeriesDuelResult(SwapCtx &x) {
    const int32_t player = (int32_t)x.arg(0);
    const int32_t duel = (int32_t)x.arg(1);
    const uint32_t firstState = x.callNidKeepRegs(ehsys::nid::GetDuelSeriesResults);
    const int32_t duelCount = x.at<DuelSeriesResults>(firstState).duelCount;
    if (duel >= duelCount) { x.ret(UINT32_MAX); return; }

    /* The original asks for the state pointer again before indexing the result array. */
    const uint32_t resultState = x.callNidKeepRegs(ehsys::nid::GetDuelSeriesResults);
    const uint32_t resultAddress = resultState + (uint32_t)offsetof(DuelSeriesResults, results) + (uint32_t)duel * sizeof(uint16_t);
    const uint16_t result = x.at<uint16_t>(resultAddress);
    if (result == 1) x.ret(player != 0);
    else if (result == 2) x.ret(player == 0);
    else if (result == 3) x.ret(2);
    else x.ret(UINT32_MAX);
}
static SwapReg reg_GetSeriesDuelResult({"libduel_draw.GetSeriesDuelResult", MODULE, offsetOf(0x09A17D3C), swap_GetSeriesDuelResult, true});

/* FUN_09a17eb0(slot): address of one character record in the duel game state. */
static void swap_GetDuelCharacterSlot(SwapCtx &x) {
    const uint32_t slot = x.arg(0);
    const uint32_t gameState = x.callNidKeepRegs(ehsys::nid::GetDuelGameState);
    const uint32_t slotOffset = (uint32_t)offsetof(DuelGameState, characterSlots) + slot * sizeof(DuelCharacterSlot);
    x.ret(gameState + slotOffset);
}
static SwapReg reg_GetDuelCharacterSlot({"libduel_draw.GetDuelCharacterSlot", MODULE, offsetOf(0x09A17EB0), swap_GetDuelCharacterSlot, true});

/* FUN_09a18050(): whether game-state byte +0x118 identifies a tag duel. */
static void swap_IsTagDuel(SwapCtx &x) {
    const uint32_t gameState = x.callNidKeepRegs(ehsys::nid::GetDuelGameState);
    x.ret(x.at<DuelGameState>(gameState).tagDuelMode == 2);
}
static SwapReg reg_IsTagDuel({"libduel_draw.IsTagDuel", MODULE, offsetOf(0x09A18050), swap_IsTagDuel, true});

/* FUN_09a18380(): animation speed selected by the duel speed option. */
static void swap_GetDuelAnimationSpeed(SwapCtx &x) {
    const uint32_t option = x.callNidKeepRegs(ehsys::nid::GetDuelSpeedOptionIndex);
    x.c->f[0].u = x.at<uint32_t>(kDuelSpeedOptionTable + option * sizeof(uint32_t));
}
static SwapReg reg_GetDuelAnimationSpeed({"libduel_draw.GetDuelAnimationSpeed", MODULE, offsetOf(0x09A18380), swap_GetDuelAnimationSpeed, true, nullptr, Swap::InF0});

}  // namespace

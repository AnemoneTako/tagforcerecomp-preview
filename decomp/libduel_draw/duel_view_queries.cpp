/* Small duel-view queries forwarded to the duel engine. */
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

/* FUN_09a76404(): forwards the caller's mode-bit query to the duel engine. */
static void swap_GetDuelViewModeBit(SwapCtx &x) {
    x.ret(x.callNidKeepRegs(eng_export::GetDuelViewModeBit));
}
static SwapReg reg_GetDuelViewModeBit({"libduel_draw.GetDuelViewModeBit", MODULE, offsetOf(0x09A76404), swap_GetDuelViewModeBit, true});

/* FUN_09a7640c(): maps the engine's turn player to the current view-side index. */
static void swap_GetTurnViewSide(SwapCtx &x) {
    const uint32_t turnPlayer = x.callNidKeepRegs(eng_export::GetTurnPlayerForView);
    const DuelSideMappings &mappings = x.at<DuelSideMappings>(kSideToDuelPlayer);
    x.ret(mappings.viewSideByDuelPlayer[turnPlayer]);
}
static SwapReg reg_GetTurnViewSide({"libduel_draw.GetTurnViewSide", MODULE, offsetOf(0x09A7640C), swap_GetTurnViewSide, true});

/* FUN_09a7643c(): returns the active duel phase. */
static void swap_GetDuelPhaseForView(SwapCtx &x) {
    x.ret(x.callNidKeepRegs(eng_export::GetDuelPhaseForView));
}
static SwapReg reg_GetDuelPhaseForView({"libduel_draw.GetDuelPhaseForView", MODULE, offsetOf(0x09A7643C), swap_GetDuelPhaseForView, true});

/* FUN_09a76444(): returns the current duel turn number. */
static void swap_GetDuelTurnForView(SwapCtx &x) {
    x.ret(x.callNidKeepRegs(eng_export::GetDuelTurnForView));
}
static SwapReg reg_GetDuelTurnForView({"libduel_draw.GetDuelTurnForView", MODULE, offsetOf(0x09A76444), swap_GetDuelTurnForView, true});

/* FUN_09a7644c(): returns the active card-list id. */
static void swap_GetDuelListIdForView(SwapCtx &x) {
    x.ret(x.callNidKeepRegs(eng_export::GetDuelListIdForView));
}
static SwapReg reg_GetDuelListIdForView({"libduel_draw.GetDuelListIdForView", MODULE, offsetOf(0x09A7644C), swap_GetDuelListIdForView, true});

static uint32_t duelPlayerForViewSide(SwapCtx &x) {
    const uint32_t side = x.arg(0);
    return x.at<DuelSideMappings>(kSideToDuelPlayer).duelPlayerByViewSide[side];
}

/* FUN_09a76454(side): returns the selected player's hand-card UID. */
static void swap_GetHandCardUidForViewSide(SwapCtx &x) {
    x.c->r[4] = duelPlayerForViewSide(x);
    x.ret(x.callNidKeepRegs(eng_export::GetHandCardUidForViewPlayer));
}
static SwapReg reg_GetHandCardUidForViewSide({"libduel_draw.GetHandCardUidForViewSide", MODULE, offsetOf(0x09A76454), swap_GetHandCardUidForViewSide, true});

/* FUN_09a7646c(side): returns the selected player's Zone D card UID. */
static void swap_GetZoneDCardUidForViewSide(SwapCtx &x) {
    x.c->r[4] = duelPlayerForViewSide(x);
    x.ret(x.callNidKeepRegs(eng_export::GetZoneDCardUidForViewPlayer));
}
static SwapReg reg_GetZoneDCardUidForViewSide({"libduel_draw.GetZoneDCardUidForViewSide", MODULE, offsetOf(0x09A7646C), swap_GetZoneDCardUidForViewSide, true});

/* FUN_09a76484(side): returns the selected player's Zone C card UID. */
static void swap_GetZoneCCardUidForViewSide(SwapCtx &x) {
    x.c->r[4] = duelPlayerForViewSide(x);
    x.ret(x.callNidKeepRegs(eng_export::GetZoneCCardUidForViewPlayer));
}
static SwapReg reg_GetZoneCCardUidForViewSide({"libduel_draw.GetZoneCCardUidForViewSide", MODULE, offsetOf(0x09A76484), swap_GetZoneCCardUidForViewSide, true});

/* FUN_09a7649c(side): returns the selected player's graveyard card UID. */
static void swap_GetGraveyardCardUidForViewSide(SwapCtx &x) {
    x.c->r[4] = duelPlayerForViewSide(x);
    x.ret(x.callNidKeepRegs(eng_export::GetGraveyardCardUidForViewPlayer));
}
static SwapReg reg_GetGraveyardCardUidForViewSide({"libduel_draw.GetGraveyardCardUidForViewSide", MODULE, offsetOf(0x09A7649C), swap_GetGraveyardCardUidForViewSide, true});

/* FUN_09a764b4(side): returns the selected player's Zone F card UID. */
static void swap_GetZoneFCardUidForViewSide(SwapCtx &x) {
    x.c->r[4] = duelPlayerForViewSide(x);
    x.ret(x.callNidKeepRegs(eng_export::GetZoneFCardUidForViewPlayer));
}
static SwapReg reg_GetZoneFCardUidForViewSide({"libduel_draw.GetZoneFCardUidForViewSide", MODULE, offsetOf(0x09A764B4), swap_GetZoneFCardUidForViewSide, true});

}  // namespace

/* libduel_draw: small exported API entry points shared by the duel-view host. */
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

constexpr uint32_t kDuelDiskParameters = 0x09E4CB2C;
constexpr uint32_t kDuelSceneActive = 0x09E4CADC;
constexpr uint32_t kSetDuelDisks = offsetOf(0x09A17388);
constexpr uint32_t kStopDuelView = offsetOf(0x09A174F4);
constexpr uint32_t kDuelApiNoop1 = offsetOf(0x09A17528);
constexpr uint32_t kDuelApiNoop2 = offsetOf(0x09A1755C);
constexpr uint32_t kIsCommentaryActive = offsetOf(0x09A2AA24);
constexpr uint32_t kCommentaryNoop = offsetOf(0x09A2AA70);
constexpr uint32_t kCommentaryFlag = 8;

struct DuelDiskParameters {
    uint32_t diskByPlayer[2];
    uint32_t firstPlayer;
};
static_assert(sizeof(DuelDiskParameters) == 12, "duel disk API state layout");

void duelDiskParametersRegions(SwapCtx &, Regions &out) { out.push_back({kDuelDiskParameters, sizeof(DuelDiskParameters)}); }
void duelViewActiveRegions(SwapCtx &, Regions &out) { out.push_back({kDuelSceneActive, sizeof(uint32_t)}); }

/* FUN_09a17388(disks, firstPlayer): copy the two disk values and starting player to the API state. */
void swap_SetDuelDisks(SwapCtx &x) {
    DuelDiskParameters &state = x.at<DuelDiskParameters>(kDuelDiskParameters);
    state.diskByPlayer[0] = x.at<uint32_t>(x.arg(0));
    state.diskByPlayer[1] = x.at<uint32_t>(x.arg(0) + 4u);
    state.firstPlayer = x.arg(1);
}
SwapReg reg_SetDuelDisks({"libduel_draw.SetDuelDisks", MODULE, kSetDuelDisks, swap_SetDuelDisks, false, duelDiskParametersRegions});

/* FUN_09a174f4(): mark the exported duel view as inactive and return success. */
void swap_StopDuelView(SwapCtx &x) {
    x.at<uint32_t>(kDuelSceneActive) = 0;
    x.ret(1);
}
SwapReg reg_StopDuelView({"libduel_draw.StopDuelView", MODULE, kStopDuelView, swap_StopDuelView, false, duelViewActiveRegions});

/* FUN_09a17528(): exported compatibility hook with no operation. */
void swap_DuelApiNoop1(SwapCtx &) {}
SwapReg reg_DuelApiNoop1({"libduel_draw.DuelApiNoop1", MODULE, kDuelApiNoop1, swap_DuelApiNoop1, true});

/* FUN_09a1755c(): second exported compatibility hook with no operation. */
void swap_DuelApiNoop2(SwapCtx &) {}
SwapReg reg_DuelApiNoop2({"libduel_draw.DuelApiNoop2", MODULE, kDuelApiNoop2, swap_DuelApiNoop2, true});

/* FUN_09a2aa24(): return the commentary-active bits from the duel drawing flags. */
void swap_IsCommentaryActive(SwapCtx &x) { x.ret(x.at<uint32_t>(kDrawFlagsWord) & kCommentaryFlag); }
SwapReg reg_IsCommentaryActive({"libduel_draw.IsCommentaryActive", MODULE, kIsCommentaryActive, swap_IsCommentaryActive, true});

/* FUN_09a2aa70(): exported voice compatibility hook with no operation. */
void swap_CommentaryNoop(SwapCtx &) {}
SwapReg reg_CommentaryNoop({"libduel_draw.CommentaryNoop", MODULE, kCommentaryNoop, swap_CommentaryNoop, true});

}  // namespace

/* Duel-view state, input selection and small player queries. */
#include "../common/swap.h"
#include "../common/ehsys.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

constexpr uint32_t kDuelViewState = 0x09E4CF58;
constexpr uint32_t kLifePointsBySide = 0x09E6418C;
constexpr uint32_t kPadRequestFlags = 0x65FA8E18; /* inferred: any pending duel-input request */
constexpr uint32_t kViewX14Offset = 20;
constexpr uint32_t kViewIdleSide0Offset = 24;
constexpr uint32_t kViewIdleSide1Offset = 28;

struct DuelViewState {
    uint8_t unknown00[16];
    int32_t interactionMode;
    int32_t x14;
    int32_t idleSide0;
    int32_t idleSide1;
};

static void inputDriverRegions(SwapCtx &, Regions &out) {
    out.push_back({kDuelViewState + kViewIdleSide0Offset, 8});
}
static void swap_GetInputDriverSide(SwapCtx &x) {
    DuelViewState &view = x.at<DuelViewState>(kDuelViewState);
    const uint32_t firstNeedsInput = x.callLocal(offsetOf(0x09A76644), 1);
    if (firstNeedsInput) {
        view.idleSide0 = 0;
        const uint32_t count = (uint32_t)view.idleSide1 + 1;
        view.idleSide1 = (int32_t)count;
        if ((int32_t)count >= 41) { x.ret(1); return; }
    } else {
        /* The original leaves a0 as the mapped player from its first helper call and reuses it. */
        const uint32_t secondSide = x.c->r[4];
        if (!x.callLocal(offsetOf(0x09A76644), secondSide)) {
            view.idleSide0 = 0;
            view.idleSide1 = 0;
        } else {
            view.idleSide1 = 0;
            const uint32_t count = (uint32_t)view.idleSide0 + 1;
            view.idleSide0 = (int32_t)count;
            if ((int32_t)count >= 41) { x.ret(0); return; }
        }
    }

    if (x.callLocal(offsetOf(0x09A7669C))) { x.ret(0); return; }
    const uint32_t mode = x.callLocal(offsetOf(0x09A2D9EC));
    if (mode == 2 || x.callLocal(offsetOf(0x09A2D9EC)) == 4) { x.ret(0); return; }
    x.ret(x.callLocal(offsetOf(0x09A7640C)));
}
SwapReg reg_GetInputDriverSide({"libduel_draw.GetInputDriverSide", MODULE, offsetOf(0x09A17DC8), swap_GetInputDriverSide, false, inputDriverRegions});

static void swap_GetSideLifePoints(SwapCtx &x) {
    const uint32_t side = x.arg(0);
    x.ret(x.callLocal(offsetOf(0x09A22D98), side));
}
SwapReg reg_GetSideLifePoints({"libduel_draw.GetSideLifePoints", MODULE, offsetOf(0x09A17EA8), swap_GetSideLifePoints, true});

static void swap_GetTurnCodePlusOne(SwapCtx &x) {
    x.ret(x.callLocal(offsetOf(0x09A76444)) + 1);
}
SwapReg reg_GetTurnCodePlusOne({"libduel_draw.GetTurnCodePlusOne", MODULE, offsetOf(0x09A17EF0), swap_GetTurnCodePlusOne, true});

static void swap_GetInteractionState(SwapCtx &x) {
    const DuelViewState &view = x.at<DuelViewState>(kDuelViewState);
    if (x.callLocal(fn::SetDrawFlags, 8, -1)) { x.ret(2); return; }
    const uint32_t player = x.callLocal(fn::GetNeutralTurnCode);
    if (player == 2 || !x.callLocal(fn::IsSideActing, player) ||
        x.callNid(kPadRequestFlags) != 0 ||
        !x.callLocal(fn::IsSideType0, x.callLocal(fn::GetNeutralTurnCode))) {
        x.ret(1);
        return;
    }
    x.ret(view.interactionMode == 0 ? 1u : 0u);
}
SwapReg reg_GetInteractionState({"libduel_draw.GetInteractionState", MODULE, offsetOf(0x09A17F10), swap_GetInteractionState, true});

static void swap_GetViewX14(SwapCtx &x) {
    x.ret((uint32_t)x.at<DuelViewState>(kDuelViewState).x14);
}
SwapReg reg_GetViewX14({"libduel_draw.GetViewX14", MODULE, offsetOf(0x09A17FB8), swap_GetViewX14, true});

static void setViewX14Regions(SwapCtx &, Regions &out) { out.push_back({kDuelViewState + kViewX14Offset, 4}); }
static void swap_SetViewX14(SwapCtx &x) {
    x.at<DuelViewState>(kDuelViewState).x14 = (int32_t)x.arg(0);
}
SwapReg reg_SetViewX14({"libduel_draw.SetViewX14", MODULE, offsetOf(0x09A17FC4), swap_SetViewX14, false, setViewX14Regions});

static void swap_CanPlayerUsePad(SwapCtx &x) {
    const uint32_t player = x.arg(0);
    const uint32_t pad = x.callLocal(offsetOf(0x09A2ED20));
    if (!x.callNid(ehsys::nid::GetDuelOption, 2) || x.callLocal(fn::IsSideType0, player) ||
        x.callNid(ehsys::nid::GetNetworkScene)) {
        x.ret(0);
        return;
    }
    const uint32_t buttonMask = x.callNid(ehsys::nid::GetButtonMask, 1);
    x.ret((x.at<uint32_t>(pad) & buttonMask) != 0);
}
SwapReg reg_CanPlayerUsePad({"libduel_draw.CanPlayerUsePad", MODULE, offsetOf(0x09A17FD0), swap_CanPlayerUsePad});

}  // namespace

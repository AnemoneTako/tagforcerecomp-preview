/* Card-selection window and picked-entry helpers. */
#include "../common/ehsys.h"
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

constexpr uint32_t kCardSelectionMainWindow = 0x09E644D4;
constexpr uint32_t kCardSelectionSubwindow = 0x09E645F4;
constexpr uint32_t kCardSelectionPickList = 0x09E6692C;

struct CardSelectionPickList {
    uint32_t entryCount;
    uint32_t entries[1];
};
static_assert(offsetof(CardSelectionPickList, entries) == sizeof(uint32_t), "card selection entry array offset");

/* FUN_09a2b46c(destination): optionally copies selected card entries, then returns their count. */
static void pickedCardEntriesRegions(SwapCtx &x, Regions &out) {
    const uint32_t destination = x.arg(0);
    const uint32_t count = x.at<CardSelectionPickList>(kCardSelectionPickList).entryCount;
    if (destination != 0 && count != 0) out.push_back({destination, count * sizeof(uint32_t)});
}
static void swap_GetPickedCardEntries(SwapCtx &x) {
    const uint32_t destination = x.arg(0);
    const CardSelectionPickList &list = x.at<CardSelectionPickList>(kCardSelectionPickList);
    const uint32_t count = list.entryCount;
    if (destination != 0) {
        x.c->r[4] = destination;
        x.c->r[5] = kCardSelectionPickList + offsetof(CardSelectionPickList, entries);
        x.c->r[6] = count * sizeof(uint32_t);
        x.callNidKeepRegs(ehsys::nid::MemCopy);
    }
    x.ret(count);
}
static SwapReg reg_GetPickedCardEntries({"libduel_draw.GetPickedCardEntries", MODULE, offsetOf(0x09A2B46C), swap_GetPickedCardEntries, false, pickedCardEntriesRegions});

/* FUN_09a2b4a8(): resets the main card-selection window to its initial state. */
static void swap_CloseCardSelectionWindow(SwapCtx &x) {
    x.c->r[4] = kCardSelectionMainWindow;
    x.callNidKeepRegs(ehsys::nid::ResetWindow);
}
static SwapReg reg_CloseCardSelectionWindow({"libduel_draw.CloseCardSelectionWindow", MODULE, offsetOf(0x09A2B4A8), swap_CloseCardSelectionWindow});

/* FUN_09a2c564(): clears the selection subwindow and releases its items. */
static void swap_ClearSelectionSubwindow(SwapCtx &x) {
    x.c->r[4] = kCardSelectionSubwindow;
    x.callNidKeepRegs(ehsys::nid::ClearWindow);
}
static SwapReg reg_ClearSelectionSubwindow({"libduel_draw.ClearSelectionSubwindow", MODULE, offsetOf(0x09A2C564), swap_ClearSelectionSubwindow});

/* FUN_09a2c6ac(value): draws the selection subwindow and returns its updated value. */
static void drawSelectionSubwindow(SwapCtx &x) {
    const uint32_t value = x.arg(0);
    GuestStack frame(x, 32);
    const uint32_t valueAddress = frame.addr() + 28;
    x.at<uint32_t>(valueAddress) = value;
    x.c->r[4] = valueAddress;
    x.c->r[5] = kCardSelectionSubwindow;
    x.callNidKeepRegs(ehsys::nid::DrawWindow);
    x.ret(x.at<uint32_t>(valueAddress));
}
static void swap_DrawSelectionSubwindow(SwapCtx &x) { drawSelectionSubwindow(x); }
static SwapReg reg_DrawSelectionSubwindow({"libduel_draw.DrawSelectionSubwindow", MODULE, offsetOf(0x09A2C6AC), swap_DrawSelectionSubwindow});

/* FUN_09a2d040(): clears the selection-options subwindow. */
static void swap_ClearSelectionOptionsSubwindow(SwapCtx &x) {
    x.c->r[4] = kCardSelectionSubwindow;
    x.callNidKeepRegs(ehsys::nid::ClearWindow);
}
static SwapReg reg_ClearSelectionOptionsSubwindow({"libduel_draw.ClearSelectionOptionsSubwindow", MODULE, offsetOf(0x09A2D040), swap_ClearSelectionOptionsSubwindow});

/* FUN_09a2d14c(value): draws the options subwindow and returns its updated value. */
static void swap_DrawSelectionOptionsSubwindow(SwapCtx &x) { drawSelectionSubwindow(x); }
static SwapReg reg_DrawSelectionOptionsSubwindow({"libduel_draw.DrawSelectionOptionsSubwindow", MODULE, offsetOf(0x09A2D14C), swap_DrawSelectionOptionsSubwindow});

/* FUN_09a2d758(value): draws the third selection subwindow variant. */
static void swap_DrawSelectionAlternateSubwindow(SwapCtx &x) { drawSelectionSubwindow(x); }
static SwapReg reg_DrawSelectionAlternateSubwindow({"libduel_draw.DrawSelectionAlternateSubwindow", MODULE, offsetOf(0x09A2D758), swap_DrawSelectionAlternateSubwindow});

}  // namespace

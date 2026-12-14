/* Card-selection input, list updates, and prompt icons. */
#include "../common/ehsys.h"
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

constexpr uint32_t kCardSelectionMainWindow = 0x09E644D4;
constexpr uint32_t kCardSelectionSubwindow = 0x09E645F4;
constexpr uint32_t kCardSelectionData = 0x09E60000;
constexpr uint32_t kSelectionIconKeySizes = 0x09A85C2C;
constexpr uint32_t kSelectionIconDirectionSizes = 0x09A85C54;
constexpr uint32_t kSelectionIconFilterSizes = 0x09A85C88;

struct CardSelectionWindowState {
    uint8_t unknown0000[0xC8];
    uint8_t flags;
    uint8_t unknown00C9[0xB7F];
    uint32_t cardCount;
    uint8_t unknown3148[0x800];
    uint32_t sortedCardIds[512];
    uint32_t unknown7244;
    uint32_t pendingCardIds[512];
    uint8_t unknown9296[8];
    uint32_t pickedEntryCount;
    uint8_t unknown9308[0x808];
    uint32_t sortMode;
    uint32_t reverseSort;
    uint32_t previousSortMode;
    uint32_t previousReverseSort;
    uint32_t unknown11380;
    uint32_t unknown11384;
    uint32_t actionByEvent[8];
};
static_assert(offsetof(CardSelectionWindowState, cardCount) == 3144, "card selection count offset");
static_assert(offsetof(CardSelectionWindowState, sortedCardIds) == 5196, "card selection sorted array offset");
static_assert(offsetof(CardSelectionWindowState, pendingCardIds) == 7248, "card selection pending array offset");
static_assert(offsetof(CardSelectionWindowState, pickedEntryCount) == 9304, "card selection picked count offset");
static_assert(offsetof(CardSelectionWindowState, sortMode) == 11364, "card selection sort mode offset");
static_assert(offsetof(CardSelectionWindowState, actionByEvent) == 11388, "card selection event action offset");

struct CardSelectionSubwindowState {
    uint8_t unknown0000[208];
    uint16_t selectedEntry;
    uint8_t optionIndex;
    uint8_t unknown00D3;
};
static_assert(offsetof(CardSelectionSubwindowState, selectedEntry) == 208, "card selection subwindow entry offset");
static_assert(offsetof(CardSelectionSubwindowState, optionIndex) == 210, "card selection option index offset");

struct DuelPadState {
    uint32_t unknown00;
    uint32_t inputMask;
};
static_assert(offsetof(DuelPadState, inputMask) == 4, "duel pad input offset");

struct CardSelectionTable {
    uint8_t unknown0000[1096];
    uint32_t entryValue;
};
static_assert(offsetof(CardSelectionTable, entryValue) == 1096, "card selection table offset");

struct IconDimensions { uint16_t width; uint16_t height; };
static_assert(sizeof(IconDimensions) == 4, "selection icon dimensions layout");

uint32_t callLocalWithCurrentArguments(SwapCtx &x, uint32_t address) {
    uint32_t a[8];
    for (int i = 0; i < 8; ++i) a[i] = x.c->r[4 + i];
    return x.callLocal(offsetOf(address), a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
}

/* FUN_09a2c11c(): clears the active pick count, resets the card window, and plays the matching cue. */
static void swap_UnpickCardSelectionEntry(SwapCtx &x) {
    CardSelectionWindowState &window = x.at<CardSelectionWindowState>(kCardSelectionMainWindow);
    if (window.pickedEntryCount == 0) {
        if ((window.flags & 0x04) == 0) {
            x.c->r[4] = 25109;
            if (x.callNidKeepRegs(ehsys::nid::PlaySound) != 0) return;
        }
        x.c->r[4] = kCardSelectionMainWindow;
        x.callNidKeepRegs(ehsys::nid::ResetWindow);
        x.c->r[4] = 25108;
        if (x.callNidKeepRegs(ehsys::nid::PlaySound) != 0) return;
    }

    --window.pickedEntryCount;
    x.c->r[4] = 25108;
    x.callNidKeepRegs(ehsys::nid::PlaySound);
}
static SwapReg reg_UnpickCardSelectionEntry({"libduel_draw.UnpickCardSelectionEntry", MODULE, offsetOf(0x09A2C11C), swap_UnpickCardSelectionEntry});

/* FUN_09a2c570(): processes card-list sort input and refreshes the selected list when it changes. */
static void swap_UpdateCardSelectionSort(SwapCtx &x) {
    CardSelectionWindowState &window = x.at<CardSelectionWindowState>(kCardSelectionMainWindow);
    CardSelectionSubwindowState &subwindow = x.at<CardSelectionSubwindowState>(kCardSelectionSubwindow);

    x.c->r[4] = kCardSelectionSubwindow;
    const uint32_t windowEvent = x.callNidKeepRegs(ehsys::nid::PollCardSelectionEvent);
    if (windowEvent != 0xFFFFFFFFu) {
        if (windowEvent == 0xFFFFFFFEu) {
            window.sortMode = window.previousSortMode;
            window.reverseSort = window.previousReverseSort;
            callLocalWithCurrentArguments(x, 0x09A2C564);
            x.ret(1);
        } else {
            x.ret(0);
        }
        return;
    }

    x.c->r[17] = 0;
    const uint32_t padState = callLocalWithCurrentArguments(x, 0x09A2ED20);
    x.c->r[4] = kCardSelectionSubwindow;
    x.c->r[5] = kCardSelectionSubwindow + 76;
    if (x.callNidKeepRegs(ehsys::nid::IsCardSelectionWindowReady) == 0) {
        x.ret(0);
        return;
    }

    const uint32_t input = x.at<DuelPadState>(padState).inputMask;
    bool changed = false;
    if ((input & 0x50) != 0) {
        window.reverseSort = window.reverseSort == 0;
        changed = true;
        x.c->r[4] = 25106;
        x.callNidKeepRegs(ehsys::nid::PlaySound);
    }

    const uint32_t selectedSort = subwindow.selectedEntry + (subwindow.optionIndex & 0x1F);
    if (window.sortMode != selectedSort) {
        window.sortMode = selectedSort;
        changed = true;
    }
    if (!changed) {
        x.ret(0);
        return;
    }

    x.c->r[4] = kCardSelectionMainWindow + offsetof(CardSelectionWindowState, sortedCardIds);
    x.c->r[5] = kCardSelectionMainWindow + offsetof(CardSelectionWindowState, pendingCardIds);
    x.c->r[6] = window.cardCount * sizeof(uint32_t);
    x.callNidKeepRegs(ehsys::nid::MemCopy);

    x.c->r[4] = kCardSelectionMainWindow + offsetof(CardSelectionWindowState, sortedCardIds);
    x.c->r[5] = window.cardCount;
    x.c->r[6] = kCardSelectionMainWindow + offsetof(CardSelectionWindowState, sortMode);
    x.c->r[7] = kCardSelectionMainWindow + offsetof(CardSelectionWindowState, reverseSort);
    callLocalWithCurrentArguments(x, 0x09A2CA74);
    x.ret(0);
}
static SwapReg reg_UpdateCardSelectionSort({"libduel_draw.UpdateCardSelectionSort", MODULE, offsetOf(0x09A2C570), swap_UpdateCardSelectionSort});

/* FUN_09a2d04c(): applies a selection-option event, refreshes its prompt, and clears the subwindow. */
static void swap_UpdateCardSelectionOptions(SwapCtx &x) {
    CardSelectionWindowState &window = x.at<CardSelectionWindowState>(kCardSelectionMainWindow);
    CardSelectionSubwindowState &subwindow = x.at<CardSelectionSubwindowState>(kCardSelectionSubwindow);
    const uint32_t incomingAction = x.c->r[17];

    x.c->r[4] = kCardSelectionSubwindow;
    const uint32_t input = x.callNidKeepRegs(ehsys::nid::PollCardSelectionEvent);
    if (input == 0xFFFFFFFFu) {
        x.ret(0);
        return;
    }

    uint32_t action = incomingAction;
    if (input == 0xFFFFFFFEu) {
        action = 1;
    } else {
        const uint32_t option = window.actionByEvent[input];
        if (option == 4) {
            callLocalWithCurrentArguments(x, 0x09A74834);
        } else if (option == 3) {
            if (callLocalWithCurrentArguments(x, 0x09A79CE4) != 0)
                callLocalWithCurrentArguments(x, 0x09A74834);
        } else if (option == 2) {
            action = 3;
        } else if (option == incomingAction) {
            action = 2;
        } else if (option == 0) {
            const uint32_t entry = subwindow.selectedEntry + (subwindow.optionIndex & 0x1F);
            const uint32_t cardEntry = window.sortedCardIds[entry];
            x.c->r[4] = x.at<CardSelectionTable>(kCardSelectionData + cardEntry * sizeof(uint32_t)).entryValue;
            callLocalWithCurrentArguments(x, 0x09A2E6C0);
            x.c->r[4] = 5;
            callLocalWithCurrentArguments(x, 0x09A2D9F8);
            x.c->r[4] = 49;
            callLocalWithCurrentArguments(x, 0x09A2DEAC);
        }
    }

    callLocalWithCurrentArguments(x, 0x09A2D040);
    x.ret(action);
}
static SwapReg reg_UpdateCardSelectionOptions({"libduel_draw.UpdateCardSelectionOptions", MODULE, offsetOf(0x09A2D04C), swap_UpdateCardSelectionOptions});

static void drawSelectionIcon(SwapCtx &x, uint32_t dimensionsAddress, uint32_t index) {
    const uint32_t originalX = x.arg(1);
    const uint32_t originalY = x.arg(2);

    x.c->r[5] = 17;
    x.c->r[6] = 17;
    x.c->r[7] = 17;
    x.c->r[8] = 17;
    x.callNidKeepRegs(ehsys::nid::SetSpriteSize);
    const uint32_t sprite = x.c->r[2];
    const IconDimensions &dimensions = x.at<IconDimensions>(dimensionsAddress + index * sizeof(IconDimensions));
    x.c->r[4] = sprite;
    x.c->r[5] = originalX;
    x.c->r[6] = originalY;
    x.c->r[7] = 0;
    x.c->r[8] = dimensions.width;
    x.c->r[9] = dimensions.height;
    x.c->r[10] = 0;
    x.c->r[11] = 0;
    x.callNidKeepRegs(ehsys::nid::DrawSprite);
}

/* FUN_09a2c95c(): draws the selection key prompt icon. */
static void swap_DrawCardSelectionKeyPrompt(SwapCtx &x) { drawSelectionIcon(x, kSelectionIconKeySizes, x.arg(3)); }
static SwapReg reg_DrawCardSelectionKeyPrompt({"libduel_draw.DrawCardSelectionKeyPrompt", MODULE, offsetOf(0x09A2C95C), swap_DrawCardSelectionKeyPrompt});

/* FUN_09a2c9e8(): draws the forward or reverse selection direction icon. */
static void swap_DrawCardSelectionDirectionPrompt(SwapCtx &x) { drawSelectionIcon(x, kSelectionIconDirectionSizes, x.arg(3) != 0); }
static SwapReg reg_DrawCardSelectionDirectionPrompt({"libduel_draw.DrawCardSelectionDirectionPrompt", MODULE, offsetOf(0x09A2C9E8), swap_DrawCardSelectionDirectionPrompt});

/* FUN_09a2d808(): draws the active card-filter icon. */
static void swap_DrawCardSelectionFilterIcon(SwapCtx &x) { drawSelectionIcon(x, kSelectionIconFilterSizes, x.arg(3)); }
static SwapReg reg_DrawCardSelectionFilterIcon({"libduel_draw.DrawCardSelectionFilterIcon", MODULE, offsetOf(0x09A2D808), swap_DrawCardSelectionFilterIcon});

}  // namespace

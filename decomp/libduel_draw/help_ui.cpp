/* libduel_draw: help index, guide and text-window UI helpers. */
#include "../common/ehsys.h"
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

void configureHelpFont(SwapCtx &x, uint32_t fontSize, bool topScene) {
    const uint32_t uiMode = x.callNidKeepRegs(ehsys::nid::GetUiMode);
    if (uiMode == 0) {
        x.callNid(ehsys::nid::SetUiFlag1, 1);
        x.callNid(ehsys::nid::SetWideScreenFlag, topScene ? 0 : 1);
    } else {
        x.callNid(ehsys::nid::SetUiFlag8, 1);
        x.callNid(ehsys::nid::SetWideScreenFlag, 0);
    }
    x.callNid(ehsys::nid::SetUiFlag4, 1);
    if (!topScene) x.callNid(ehsys::nid::SetUiFlag2, 1);
    x.callNid(ehsys::nid::SetFontSize, fontSize, fontSize);
    x.callNid(ehsys::nid::SetTextColor, 0xFF000000);
}

/* FUN_09a72664(): configures the help-index text style. */
static void swap_ConfigureHelpIndexFont(SwapCtx &x) { configureHelpFont(x, 14, false); }
static SwapReg reg_ConfigureHelpIndexFont({"libduel_draw.ConfigureHelpIndexFont", MODULE, offsetOf(0x09A72664), swap_ConfigureHelpIndexFont});

/* FUN_09a726d8(text): whether the first character is the localized heading marker. */
static void swap_IsHelpHeading(SwapCtx &x) {
    const uint16_t firstCharacter = x.at<uint16_t>(x.arg(0));
    const uint32_t textTable = x.at<HelpIndexData>(kHelpIndexData).headingTextTable;
    const uint32_t localizedHeading = x.callNid(ehsys::nid::GetText, textTable, 3);
    x.ret(firstCharacter == x.at<uint16_t>(localizedHeading));
}
static SwapReg reg_IsHelpHeading({"libduel_draw.IsHelpHeading", MODULE, offsetOf(0x09A726D8), swap_IsHelpHeading, true});

/* FUN_09a72718(list, x, y, width, height, colour): draws one solid UI rectangle. */
static void swap_DrawUiRectangle(SwapCtx &x) {
    const uint32_t xPosition = x.arg(1), yPosition = x.arg(2);
    const uint32_t width = x.arg(3), height = x.arg(4), colour = x.arg(5);
    uint32_t list = x.callNid(ehsys::nid::DisableState, x.arg(0), 9);
    list = x.callNid(ehsys::nid::SetBlendColor, list, colour);
    list = x.callNid(ehsys::nid::SetSpriteSize, list, 1, 1, width, height);
    x.callNid(ehsys::nid::DrawSprite, list, xPosition, yPosition, 0, 0, 0, 0, 0);
}
static SwapReg reg_DrawUiRectangle({"libduel_draw.DrawUiRectangle", MODULE, offsetOf(0x09A72718), swap_DrawUiRectangle});

/* FUN_09a727d8(list, x, y, width, height, sourceX, sourceY, sourceWidth, sourceHeight): draws a scaled sprite. */
static void swap_DrawScaledUiSprite(SwapCtx &x) {
    const uint32_t list = x.arg(0), xPosition = x.arg(1), yPosition = x.arg(2);
    const uint32_t width = x.arg(3), height = x.arg(4);
    const uint32_t sourceX = x.arg(5), sourceY = x.arg(6), sourceWidth = x.arg(7);
    const uint32_t sourceHeight = x.at<uint32_t>(x.c->r[29] + 32);
    const uint32_t sizedList = x.callNid(ehsys::nid::SetSpriteSize, list, sourceX, sourceY, sourceWidth, sourceHeight);
    x.callNid(ehsys::nid::DrawSprite, sizedList, xPosition, yPosition, 0, width, height, 0, 0);
}
static SwapReg reg_DrawScaledUiSprite({"libduel_draw.DrawScaledUiSprite", MODULE, offsetOf(0x09A727D8), swap_DrawScaledUiSprite});

void clearHelpWindowSet(SwapCtx &x, uint32_t windowSet, uint32_t state, uint32_t stateBytes) {
    x.callNid(ehsys::nid::FreeWindowSet, windowSet);
    x.callNid(ehsys::nid::MemSet, state, 0, stateBytes);
}

/* FUN_09a72d98(): releases the help-text windows and clears their state block. */
static void swap_ClearHelpText(SwapCtx &x) { clearHelpWindowSet(x, kHelpTextWindowSet, kHelpTextState, 236); }
static SwapReg reg_ClearHelpText({"libduel_draw.ClearHelpText", MODULE, offsetOf(0x09A72D98), swap_ClearHelpText});

/* FUN_09a72f38(): configures the help-text font. */
static void swap_ConfigureHelpTextFont(SwapCtx &x) { configureHelpFont(x, 14, false); }
static SwapReg reg_ConfigureHelpTextFont({"libduel_draw.ConfigureHelpTextFont", MODULE, offsetOf(0x09A72F38), swap_ConfigureHelpTextFont});

/* FUN_09a73d68(): maps pad input and help-scene mode to a help action code. */
static void swap_GetHelpSceneAction(SwapCtx &x) {
    const uint32_t padAddress = x.callNidKeepRegs(ehsys::nid::GetInput);
    const uint32_t pressed = x.at<ehsys::PadState>(padAddress).pressed;
    const uint32_t inputMode = x.at<HelpSceneState>(kHelpSceneState).inputMode;
    const uint32_t defaultAction = (pressed & 0x8) ? 3 : 0;
    if (inputMode != 1) { x.ret(defaultAction); return; }

    const uint32_t cancelMask = x.callNid(ehsys::nid::GetButtonMask, 1) & 0xFFFF;
    if (pressed & cancelMask) { x.ret(3); return; }
    if (pressed & 0x1000) { x.ret(1); return; }
    x.ret(defaultAction);
}
static SwapReg reg_GetHelpSceneAction({"libduel_draw.GetHelpSceneAction", MODULE, offsetOf(0x09A73D68), swap_GetHelpSceneAction, true});

/* FUN_09a74088(): configures the help-scene heading font. */
static void swap_ConfigureHelpSceneHeadingFont(SwapCtx &x) { configureHelpFont(x, 15, true); }
static SwapReg reg_ConfigureHelpSceneHeadingFont({"libduel_draw.ConfigureHelpSceneHeadingFont", MODULE, offsetOf(0x09A74088), swap_ConfigureHelpSceneHeadingFont});

/* FUN_09a745e0(): releases the guide windows and clears their state block. */
static void swap_ClearHelpGuide(SwapCtx &x) { clearHelpWindowSet(x, kHelpGuideWindowSet, kHelpGuideState, 208); }
static SwapReg reg_ClearHelpGuide({"libduel_draw.ClearHelpGuide", MODULE, offsetOf(0x09A745E0), swap_ClearHelpGuide});

/* FUN_09a74614(): configures the guide text font. */
static void swap_ConfigureHelpGuideFont(SwapCtx &x) { configureHelpFont(x, 14, false); }
static SwapReg reg_ConfigureHelpGuideFont({"libduel_draw.ConfigureHelpGuideFont", MODULE, offsetOf(0x09A74614), swap_ConfigureHelpGuideFont});

}  // namespace

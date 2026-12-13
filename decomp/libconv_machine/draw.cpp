/* Small drawing helpers for the conversion machine. */
#include "machine.h"

using namespace libconv_machine;

static void swap_DrawDim(SwapCtx &x) {
    uint32_t cursor = x.arg(0);
    const uint32_t alpha = x.arg(1) & 0xFF;
    cursor = ehsys::DisableState(x, cursor, 1);
    cursor = ehsys::DisableState(x, cursor, 9);
    cursor = ehsys::SetTextureFunction(x, cursor, 4, 0);
    cursor = ehsys::SetColor(x, cursor, alpha << 24);
    cursor = ehsys::SetSpriteSize(x, cursor, 0, 0, 480, 272);
    cursor = ehsys::DrawSprite(x, cursor, 0, 0, 0, 0, 0, 0, 0);
    cursor = ehsys::EnableState(x, cursor, 9);
    cursor = ehsys::SetTextureFunction(x, cursor, 0, 1);
    cursor = ehsys::SetColor(x, cursor, 0xFFFFFFFFu);
    x.ret(ehsys::EnableState(x, cursor, 1));
}
static SwapReg reg_DrawDim({"libconv_machine.DrawDim", MODULE, fn::DrawDim, swap_DrawDim});

static void swap_DrawName(SwapCtx &x) {
    const uint32_t cursor = x.arg(0);
    const int32_t y = (int32_t)x.arg(1);
    const int32_t column = (int32_t)x.arg(2);
    const ConversionRuntimeState &state = runtimeState(x);
    const uint32_t name = ehsys::CardName(x, state.currentCardId);

    ehsys::SetUiFlag4(x, false);
    ehsys::BeginText(x, cursor);
    if (name) {
        ehsys::SetFontSize(x, state.nameFontWidth, 18);
        ehsys::SetTextColor(x, 0xFF0000FFu);
        ehsys::DrawTextAligned(x, (column + 1) << 6, y << 6, 30720, name);
        ehsys::DrawTextAligned(x, (y + 2) << 6, (column + 1) << 6, 30720, name);
        ehsys::DrawTextAligned(x, (y + 1) << 6, column << 6, 30720, name);
        ehsys::DrawTextAligned(x, (y + 1) << 6, (column + 2) << 6, 30720, name);
        ehsys::SetTextColor(x, 0xFFFFFFFFu);
        ehsys::DrawTextAligned(x, (y + 1) << 6, (column + 1) << 6, 30720, name);
    }
    ehsys::SetUiFlag4(x, true);
    x.ret(ehsys::EndText(x));
}
static SwapReg reg_DrawName({"libconv_machine.DrawName", MODULE, fn::DrawName, swap_DrawName});

static void swap_DrawMessage(SwapCtx &x) {
    constexpr uint32_t kMessageTextResource = 4144;
    constexpr uint32_t kMessageMarkerIndex = 1;
    constexpr int32_t kTextBoxX = 2368;
    constexpr int32_t kTextBoxY = 1856;
    constexpr int32_t kTextBoxWidth = 18176;
    constexpr int32_t kTextBoxHeight = 1920;
    constexpr int32_t kLineWrapWidth = 322;

    uint32_t cursor = x.arg(0);
    ehsys::BeginText(x, cursor);
    ehsys::SetTextColor(x, 0xFFFFFFFF);
    ehsys::SetFontSize(x, 14, 14);
    const uint32_t messageText = kConversionRuntimeState + offsetof(ConversionRuntimeState, messageText);
    ehsys::DrawTextBox(x, kTextBoxX, kTextBoxY, kTextBoxWidth, kTextBoxHeight,
        messageText, runtimeState(x).messageCharacterCount);
    cursor = ehsys::EndText(x);

    ConversionRuntimeState &state = runtimeState(x);
    if (state.flowState == 5) { x.ret(cursor); return; }
    ehsys::SetFontSize(x, 14, 14);
    if (!(state.messageFlags & 1) && !(x.at<uint32_t>(ehsys::FrameCounter(x)) & 8)) {
        x.ret(cursor);
        return;
    }

    const int32_t cursorXUnits = (int32_t)x.callNid(nid::GetTextCursorX);
    const int32_t cursorYUnits = (int32_t)x.callNid(nid::GetTextCursorY);
    const int32_t lineHeightUnits = ehsys::GetLineHeight(x);
    int32_t cursorX = cursorXUnits >> 6;
    int32_t lineY = (cursorYUnits - lineHeightUnits) >> 6;

    const uint32_t textTable = x.callLocal(fn::GetResource, kMessageTextResource);
    const uint32_t markerText = ehsys::GetText(x, textTable, kMessageMarkerIndex);
    GuestStack marker(x, 4);
    x.at<uint16_t>(marker.addr()) = x.at<uint16_t>(markerText);
    x.at<uint16_t>(marker.addr() + 2) = 0;
    const int32_t markerWidth = ehsys::TextWidth(x, marker.addr()) >> 6;
    const int32_t lineHeight = lineHeightUnits >> 6;
    if (cursorX + markerWidth >= kLineWrapWidth) lineY += lineHeight;

    cursor = x.callNid(nid::DisableState, cursor, ehsys::kTexture2D);
    cursor = ehsys::SetTextureFunction(x, cursor, 4, 0);
    cursor = ehsys::SetColor(x, cursor, x.callNid(nid::GetTextColor));
    cursor = ehsys::SetSpriteSize(x, cursor, 0, 0, markerWidth - 2, lineHeight);
    cursor = ehsys::DrawSprite(x, cursor, cursorX + 1, lineY, 0, 0, 0, 0, 0);
    cursor = ehsys::EnableState(x, cursor, ehsys::kTexture2D);
    cursor = ehsys::SetTextureFunction(x, cursor, 0, 1);
    x.ret(ehsys::SetColor(x, cursor, 0xFFFFFFFF));
}
static SwapReg reg_DrawMessage({"libconv_machine.DrawMessage", MODULE, fn::DrawMessage, swap_DrawMessage});

static void swap_Draw(SwapCtx &x) {
    constexpr uint32_t kBlack = 0xFF000000;
    constexpr uint32_t kAllClearFlags = 0x17;
    constexpr uint32_t kLidSelectionActive = 0x01;
    constexpr uint32_t kLidDrawGate = 0x10;
    constexpr uint32_t kFlashHintMask = 0x04;

    ConversionRuntimeState &state = runtimeState(x);
    if (state.lidState & kLidSelectionActive) {
        x.ret(x.callNid(nid::UnknownCfa64443));
        return;
    }

    uint32_t list = ehsys::BeginList(x, 0);
    list = ehsys::SetClearColor(x, list, kBlack);
    list = ehsys::SetClearDepth(x, list, 0);
    list = ehsys::SetClearStencil(x, list, 0);
    list = ehsys::Clear(x, list, kAllClearFlags);
    list = x.callNid(nid::EndList, list);

    if (state.flowState == 0) {
        x.ret(x.callNid(nid::EndList, list));
        return;
    }
    if (state.lidState & kLidDrawGate) {
        x.callNid(nid::UnknownC1f72ef5);
        x.ret(x.callNid(nid::EndList, list));
        return;
    }

    list = ehsys::BeginList(x, 1);
    list = ehsys::EnableState(x, list, 9);
    list = ehsys::EnableState(x, list, 4);
    list = ehsys::SetTextureFunction(x, list, 0, 1);
    list = ehsys::SetTextureFilter(x, list, 0, 0);
    list = ehsys::SetBlend(x, list, 0, 2, 3, 0, 0);
    list = ehsys::DisableState(x, list, 1);

    list = x.callLocal(fn::DrawCards, list);
    list = x.callLocal(fn::DrawBackground, list);
    constexpr uint32_t kBackgroundAnimations[] = {0, 1, 2, 3, 5};
    for (uint32_t animation : kBackgroundAnimations)
        list = x.callLocal(fn::DrawAnimation, list, animation);
    list = x.callLocal(fn::DrawMachine, list);
    list = x.callLocal(fn::DrawMessage, list);
    list = x.callNid(nid::EndList, list);

    x.callLocal(fn::Begin3D);
    x.callNid(nid::MatrixMode, 2);
    x.callLocal(fn::DrawLid);

    if (state.flowState == 3) {
        const uint32_t cards = kConversionRuntimeState + offsetof(ConversionRuntimeState, flyingCards);
        for (int32_t i = 0; i < (int32_t)state.selectedCardCount; ++i)
            x.callLocal(fn::DrawCard3D, cards + i * sizeof(FlyingCard));
    } else if (state.flowState == 4 || state.flowState == 5) {
        if (state.unknown6C60[0]) {
            list = ehsys::BeginList(x, 2);
            list = x.callLocal(fn::DrawDim, list, state.unknown6C60[0]);
            x.callNid(nid::EndList, list);
        }
        x.callLocal(fn::DrawResult3D);
    }

    list = ehsys::BeginList(x, 4);
    list = ehsys::EnableState(x, list, 9);
    list = ehsys::EnableState(x, list, 4);
    list = ehsys::SetTextureFunction(x, list, 0, 1);
    list = ehsys::SetTextureFilter(x, list, 0, 0);
    list = ehsys::SetBlend(x, list, 0, 2, 3, 0, 0);
    list = ehsys::DisableState(x, list, 1);
    if (state.flowState == 5) {
        list = x.callLocal(fn::DrawName, list, state.nameX, 221);
        if (state.flashFadeFlags & kFlashHintMask)
            list = x.callLocal(fn::DrawHint, list);
    }
    constexpr uint32_t kForegroundAnimations[] = {6, 7, 8};
    for (uint32_t animation : kForegroundAnimations)
        list = x.callLocal(fn::DrawAnimation, list, animation);
    list = x.callNid(nid::EndList, list);

    GuestStack cursor(x, sizeof(uint32_t));
    x.at<uint32_t>(cursor.addr()) = list;
    ehsys::DrawFade(x, cursor.addr());
    x.ret(x.callNid(nid::EndList, x.at<uint32_t>(cursor.addr())));
}
static SwapReg reg_Draw({"libconv_machine.Draw", MODULE, fn::Draw, swap_Draw});

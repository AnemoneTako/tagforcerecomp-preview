/* The conversion result screen and its card-details transition. */
#include "machine.h"

using namespace libconv_machine;

namespace {
constexpr uint32_t kMessageResource = 4144;
constexpr uint32_t kResultMessage = 5;
constexpr uint32_t kScreenWidth = 480;
constexpr uint32_t kNameMaximumWidth = kScreenWidth * 64;
constexpr uint32_t kCardNameFontSize = 18;
constexpr uint32_t kNameSlideFrames = 16;
constexpr uint8_t kResultCounterStep = 10;
constexpr uint8_t kResultCounterThreshold = 160;
constexpr uint32_t kShowDetailsButton = 0x1000;
constexpr uint32_t kConfirmOrCancelButtons = 0x6000;
constexpr uint32_t kBlack = 0xFF000000;
constexpr uint32_t kPspUiMode = 6;
constexpr uint32_t kFlashFadeBit = 4;
constexpr uint32_t kLidDetailsBit = 0x10;
constexpr uint32_t kCardDataResource = 0x800C;
constexpr uint32_t kCardPictureResource = 0x8012;
constexpr uint32_t kCardDetailsResource = 0x8015;
constexpr uint32_t kCardDetailsFirstResource = 0x803C;
constexpr uint32_t kCardDetailsSecondResource = 0x803D;
constexpr uint32_t kCardDetailsExtraResource = 0x8036;
constexpr uint32_t kCardDetailsExtraCompanionResource = 0x8037;
constexpr uint32_t kCardDetailsResourceCount = 5;
constexpr uint16_t kAskFlowState = 7;

enum ResultStep : uint16_t {
    kResultReady = 2,
    kResultDetailsFadeOut = 10,
    kResultDetailsLoop = 11,
    kResultDetailsFadeIn = 12,
};

struct ResultResourceBuffers {
    uint32_t unknown0000[2];
    uint32_t unknown0008[7];
    uint32_t unknown0024[5];
};
static_assert(sizeof(ResultResourceBuffers) == 56, "result resource buffer layout");
static_assert(offsetof(ResultResourceBuffers, unknown0008) == 8, "result resource array offset");
static_assert(offsetof(ResultResourceBuffers, unknown0024) == 36, "result companion array offset");

uint32_t messageTextAddress() {
    return kConversionRuntimeState + offsetof(ConversionRuntimeState, messageText);
}

uint32_t loadResultMessage(SwapCtx &x) {
    const uint32_t table = x.callLocal(fn::GetResource, kMessageResource);
    const uint32_t text = x.callNid(nid::GetText, table, kResultMessage);
    const uint32_t destination = messageTextAddress();
    x.callNid(nid::CopyText, destination, text);
    return x.callNid(nid::CountVisibleChars, destination);
}

void prepareCardName(SwapCtx &x, ConversionRuntimeState &state) {
    const uint32_t name = ehsys::CardName(x, state.currentCardId);
    ehsys::SetFontSize(x, kCardNameFontSize, kCardNameFontSize);
    const uint32_t fontWidth = x.callNid(nid::FitFontSize, kNameMaximumWidth, name);
    ehsys::SetFontSize(x, fontWidth, kCardNameFontSize);
    const uint32_t measuredWidth = (uint32_t)ehsys::TextWidth(x, name);
    state.nameFontWidth = (uint8_t)fontWidth;
    state.nameWidth = (uint16_t)((measuredWidth >> 6) + 2);
}

uint32_t readPressedButtons(SwapCtx &x) {
    const uint32_t pad = x.callNidKeepRegs(nid::GetInput);
    return x.at<ehsys::PadState>(pad).pressed;
}

void updateNamePosition(ConversionRuntimeState &state) {
    const int32_t timer = state.timer;
    const int32_t halfGap = (kScreenWidth - (int32_t)state.nameWidth) / 2;
    const int32_t distance = kScreenWidth - halfGap;
    const int32_t easing = distance * timer * timer / 256;
    state.nameX = (uint16_t)(kScreenWidth - easing);
}

void showCardDetails(SwapCtx &x, ConversionRuntimeState &state, uint32_t stackBase) {
    state.lidState |= kLidDetailsBit;
    const uint32_t cardData = x.callLocal(fn::GetResource, kCardDataResource);
    const uint32_t cardPicture = x.callLocal(fn::GetResource, kCardPictureResource);
    x.callNid(nid::Unknown50d6f57b, state.currentCardId, cardData, cardPicture);

    if (x.callNidKeepRegs(nid::GetUiMode) != kPspUiMode) {
        const uint32_t pairs = stackBase + 40;
        ResultResourceBuffers &resources = x.at<ResultResourceBuffers>(pairs);
        for (uint32_t i = 0; i < kCardDetailsResourceCount; ++i) {
            resources.unknown0008[i] = x.callLocal(fn::GetResource, kCardDetailsFirstResource + 2 * i);
            resources.unknown0024[i] = x.callLocal(fn::GetResource, kCardDetailsSecondResource + 2 * i);
        }

        const uint32_t detailResource = x.callLocal(fn::GetResource, kCardDetailsResource);
        if (x.callNid(nid::UnknownCbf086d2, detailResource, pairs) != 0) {
            const uint32_t implicitResourceId = x.c->r[4];
            const uint32_t resource = x.callLocal(fn::GetResource, implicitResourceId);
            const uint32_t first = x.callLocal(fn::GetResource, kCardDetailsExtraResource);
            const uint32_t second = x.callLocal(fn::GetResource, kCardDetailsExtraCompanionResource);
            x.callNid(nid::UnknownA582a8a9, resource, first, second);
        }
    }

    if (x.callNidKeepRegs(nid::Unknown6d6c9b94) == 0) return;
    if (x.callNidKeepRegs(nid::UnknownB779c0df) == 0) return;

    state.lidState &= (uint8_t)~kLidDetailsBit;
    ++state.step;
    x.callNid(nid::FadeFrom, 1, kBlack, 16);
    if (x.callNidKeepRegs(nid::IsFadeDone) != 0) state.step = kResultReady;
}
}  // namespace

static void swap_Result(SwapCtx &x) {
    ConversionRuntimeState &state = runtimeState(x);
    GuestStack stack(x, 96);

    if (state.step == kResultDetailsFadeIn) {
        if (x.callNidKeepRegs(nid::IsFadeDone) != 0) state.step = kResultReady;
        x.ret(x.c->r[2]);
        return;
    }

    if (state.step == kResultDetailsLoop) {
        if (x.callNidKeepRegs(nid::UnknownB779c0df) == 0) {
            x.ret(0);
            return;
        }
        state.lidState &= (uint8_t)~kLidDetailsBit;
        ++state.step;
        x.callNid(nid::FadeFrom, 1, kBlack, 16);
        const uint32_t done = x.callNidKeepRegs(nid::IsFadeDone);
        if (done != 0) state.step = kResultReady;
        x.ret(done);
        return;
    }

    if (state.step == kResultDetailsFadeOut) {
        if (x.callNidKeepRegs(nid::IsFadeDone) == 0) {
            x.ret(0);
            return;
        }
        ++state.step;
        showCardDetails(x, state, stack.addr());
        if (state.step == kResultReady) {
            x.ret(x.c->r[2]);
            return;
        }
        if (state.step == kResultDetailsLoop) {
            x.ret(0);
            return;
        }
    }

    switch (state.step) {
    case 0:
        state.unknown6C60[0] = (uint8_t)(state.unknown6C60[0] + kResultCounterStep);
        if (state.unknown6C60[0] < kResultCounterThreshold) {
            x.ret(0);
            return;
        }
        prepareCardName(x, state);
        state.unknown6C60[0] = kResultCounterThreshold;
        ++state.step;
        x.ret(0);
        return;

    case 1:
        ++state.timer;
        updateNamePosition(state);
        if (state.timer < kNameSlideFrames) {
            x.ret(0);
            return;
        }
        state.nameX = (uint16_t)((kScreenWidth - (int32_t)state.nameWidth) / 2);
        state.flashFadeFlags |= kFlashFadeBit;
        state.timer = 0;
        state.step = kResultReady;
        x.ret(0);
        return;

    case 2: {
        if (readPressedButtons(x) & kShowDetailsButton) {
            x.callNid(nid::FadeTo, 1, kBlack, 16);
            state.step = kResultDetailsFadeOut;
        }
        if ((readPressedButtons(x) & kConfirmOrCancelButtons) == 0) {
            x.ret(0);
            return;
        }
        x.callNid(nid::UnknownCae5e2ed, state.currentCardId, 1);
        state.nameX = kScreenWidth;
        state.flashFadeFlags &= (uint8_t)~kFlashFadeBit;
        state.timer = 0;
        ++state.step;
        [[fallthrough]];
    }
    case 3: {
        state.output.x += 0.5f;
        state.unknown6C60[0] = (uint8_t)(state.unknown6C60[0] - kResultCounterStep);
        if (state.unknown6C60[0] < kResultCounterThreshold) {
            x.ret(0);
            return;
        }

        state.unknown6C60[0] = 0;
        x.callNid(nid::MemSet, kResult3DState, 0, sizeof(state.output));
        const uint32_t messageLength = loadResultMessage(x);
        state.messageTextLength = (uint16_t)messageLength;
        state.messageCharacterCount = 0;
        state.timer = 0;
        state.messageFlags |= 1;
        state.step = 0;
        state.flowState = kAskFlowState;
        x.ret(messageLength);
        return;
    }

    default:
        x.ret(0);
        return;
    }
}
static SwapReg reg_Result({"libconv_machine.Result", MODULE, fn::Result, swap_Result});

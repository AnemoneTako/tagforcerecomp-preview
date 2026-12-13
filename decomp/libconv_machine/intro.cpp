/* The conversion machine's opening prompt and input flow. */
#include "machine.h"

using namespace libconv_machine;

namespace {

constexpr uint32_t kIntroStepTable = 0x08F050B0;
constexpr uint32_t kIntroLoadPromptTarget = 0x08EFF784;
constexpr uint32_t kIntroWaitForFadeTarget = 0x08EFF808;
constexpr uint32_t kIntroFirstMessageTarget = 0x08EFF864;
constexpr uint32_t kIntroSecondMessageTarget = 0x08EFF94C;
constexpr uint32_t kIntroWaitForSecondMessageTarget = 0x08EFFA98;
constexpr uint32_t kIntroWaitForInputTarget = 0x08EFFB20;
constexpr uint32_t kIntroTextResource = 4144;
constexpr uint32_t kIntroSeedIndex = 0x08903988;
constexpr uint32_t kIntroSeedTable = 0x088EC864;

uint32_t copyIntroText(SwapCtx &x, uint32_t index) {
    const uint32_t table = x.callLocal(fn::GetResource, kIntroTextResource);
    const uint32_t text = ehsys::GetText(x, table, index);
    const uint32_t destination =
        kConversionRuntimeState + offsetof(ConversionRuntimeState, messageText);
    x.callNid(nid::CopyText, destination, text);
    return destination;
}

void setIntroTextLength(SwapCtx &x, ConversionRuntimeState &state, uint32_t destination) {
    state.messageTextLength = (uint16_t)x.callNid(nid::CountVisibleChars, destination);
}

void updateIntroMeter(SwapCtx &x) {
    const uint32_t index = x.at<uint32_t>(kIntroSeedIndex);
    const uint32_t seedAddress = kIntroSeedTable + index * 12;
    uint32_t seed = x.at<uint32_t>(seedAddress);
    seed = seed * 1103515245u + 12345u;
    x.at<uint32_t>(seedAddress) = seed;
    const uint32_t value = ((seed >> 16) & 0x7FFF) % 100;
    x.callLocal(fn::SetMeter, value);
}

}  // namespace

static void swap_Intro(SwapCtx &x) {
    ConversionRuntimeState &state = runtimeState(x);
    if (state.step >= 6) { x.ret(0); return; }

    const uint32_t target = x.at<uint32_t>(
        here(x, kIntroStepTable) + state.step * sizeof(uint32_t));

    if (target == here(x, kIntroLoadPromptTarget)) {
        const uint32_t destination = copyIntroText(x, 1);
        setIntroTextLength(x, state, destination);
        state.messageCharacterCount = 0;
        state.timer = 0;
        ++state.step;

        const uint32_t index = x.at<uint32_t>(kIntroSeedIndex);
        x.at<uint32_t>(kIntroSeedTable + index * 12) = 0;
        x.ret(0);
        return;
    }

    if (target == here(x, kIntroWaitForFadeTarget)) {
        if (!ehsys::IsFadeDone(x)) { x.ret(0); return; }
        state.timer = 0;
        state.messageFlags |= 1;
        ++state.step;
        ehsys::PlaySound(x, 25213);
        x.ret(0);
        return;
    }

    if (target == here(x, kIntroFirstMessageTarget)) {
        updateIntroMeter(x);
        if (++state.timer < 2) { x.ret(0); return; }
        state.timer = 0;
        if (++state.messageCharacterCount < state.messageTextLength) {
            x.ret(0);
            return;
        }
        ++state.step;
        state.messageFlags &= (uint8_t)~1;
        x.ret(0);
        return;
    }

    if (target == here(x, kIntroSecondMessageTarget)) {
        updateIntroMeter(x);
        if (++state.timer < 25) { x.ret(0); return; }

        const uint32_t destination = copyIntroText(x, 2);
        x.callLocal(fn::SetMeter, 101);
        x.callLocal(fn::SetAnimation, 0, 1);
        setIntroTextLength(x, state, destination);
        state.messageCharacterCount = 0;
        state.timer = 0;
        state.messageFlags |= 1;
        ++state.step;
        x.callNid(nid::StopSoundScene, 25213);
        if (state.lidState & 0x08) { x.ret(0); return; }
        state.lidState = (uint8_t)((state.lidState & ~0x06) | 0x02);
        ehsys::PlaySound(x, 25199);
        x.ret(0);
        return;
    }

    if (target == here(x, kIntroWaitForSecondMessageTarget)) {
        if (++state.timer < 2) { x.ret(0); return; }
        state.timer = 0;
        if (++state.messageCharacterCount < state.messageTextLength) {
            x.ret(0);
            return;
        }
        ++state.step;
        state.messageFlags &= (uint8_t)~1;
        x.ret(0);
        return;
    }

    if (target == here(x, kIntroWaitForInputTarget)) {
        if (state.lidState & 0x06) { x.ret(0); return; }
        const uint32_t input = ehsys::GetInput(x);
        const uint32_t buttons = x.at<uint32_t>(input + 4);
        if ((buttons & 0x6000) == 0) { x.ret(0); return; }
        state.flowState = 2;
        state.step = 0;
        state.timer = 0;
        x.ret(input);
        return;
    }

    x.ret(0);
}
static SwapReg reg_Intro({"libconv_machine.Intro", MODULE, fn::Intro, swap_Intro});

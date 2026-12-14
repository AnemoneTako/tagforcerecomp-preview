/* libduel_draw: life-point display matrices, backgrounds, digits, and glyphs. */
#include "../common/ehsys.h"
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

struct LifePointUv { uint32_t u, v; };
static_assert(sizeof(LifePointUv) == 8, "Life-point UV pair layout");

/* FUN_09a66310(list): ends the life-point 2D projection and restores the camera stacks. */
static void swap_EndLifePoint2D(SwapCtx &x) {
    const uint32_t list = x.callNid(ehsys::nid::SetDrawOffset, x.arg(0), 1808, 1912);
    const LifePointPerspective &perspective = x.at<LifePointPerspective>(kLifePointPerspective);
    x.c->r[4] = 0;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
    x.callNidKeepRegs(ehsys::nid::PopMatrixStack);
    x.c->f[12].f = perspective.fieldOfView;
    x.c->f[13].f = perspective.aspect;
    x.c->f[14].f = perspective.nearPlane;
    x.c->f[15].f = perspective.farPlane;
    x.callNidKeepRegs(ehsys::nid::SetPerspectiveProjection);
    x.c->r[4] = 1;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
    x.callNidKeepRegs(ehsys::nid::PopMatrixStack);
    x.ret(list);
}
static SwapReg reg_EndLifePoint2D({"libduel_draw.EndLifePoint2D", MODULE, offsetOf(0x09A66310), swap_EndLifePoint2D});

uint32_t beginLifePointSprite(SwapCtx &x, uint32_t list, uint32_t texture, uint32_t sourceWidth, uint32_t sourceHeight) {
    list = x.callNid(ehsys::nid::SetBlend, list, 0, 2, 3, 0, 0);
    list = x.callNid(ehsys::nid::SetTextureFilter, list, 0, 0);
    list = x.callNid(ehsys::nid::BindTexture, list, x.at<uint32_t>(texture));
    return x.callNid(ehsys::nid::SetSpriteSize, list, sourceWidth, sourceHeight, sourceWidth, sourceHeight);
}

/* FUN_09a67084(list, counter): draws the rolling-counter background. */
static void swap_DrawLifePointCounterBack(SwapCtx &x) {
    const uint32_t counter = x.arg(1);
    uint32_t list = beginLifePointSprite(x, x.arg(0), kLifePointCounterTexture, 48, 34);
    const LifePointCounterState &state = x.at<LifePointCounterState>(counter);
    x.callNid(ehsys::nid::DrawSprite, list, state.screenX + 15, state.screenY + 10, 0, 0, 68, 0, 0);
}
static SwapReg reg_DrawLifePointCounterBack({"libduel_draw.DrawLifePointCounterBack", MODULE, offsetOf(0x09A67084), swap_DrawLifePointCounterBack});

/* FUN_09a67acc(value, digit, blank): returns the selected decimal digit or -1 when it should be hidden. */
static void swap_GetLifePointDigit(SwapCtx &x) {
    const int32_t value = (int32_t)x.arg(0);
    const int32_t digitPosition = (int32_t)x.arg(1);
    const bool blank = x.arg(2) != 0;

    x.c->f[12].f = 10.0f;
    x.c->f[13].f = (float)digitPosition;
    x.callNidKeepRegs(ehsys::nid::PowerFloat);
    const float powerFloat = x.c->f[0].f;
    x.c->f[12].f = powerFloat;
    x.callNidKeepRegs(ehsys::nid::CeilingFloat);
    const int32_t power = (int32_t)x.c->f[0].f;
    const int32_t digit = (value % (power * 10)) / power;

    const uint32_t uiMode = x.callNidKeepRegs(ehsys::nid::GetUiMode);
    if (uiMode == 0 || digitPosition >= 4) {
        if (blank && value / power < 1) { x.ret(UINT32_MAX); return; }
    }
    x.ret((uint32_t)digit);
}
static SwapReg reg_GetLifePointDigit({"libduel_draw.GetLifePointDigit", MODULE, offsetOf(0x09A67ACC), swap_GetLifePointDigit, true});

/* FUN_09a67734(list, counter, digit): draws one digit in the flat life-point counter. */
static void swap_DrawLifePointDigit2D(SwapCtx &x) {
    const uint32_t counterAddress = x.arg(1);
    const uint32_t digitIndex = x.arg(2);
    const LifePointCounterState &counter = x.at<LifePointCounterState>(counterAddress);
    const int32_t value = counter.digits[digitIndex].nextValue;
    if (value == -1) { x.ret(x.arg(0)); return; }

    const uint32_t width = counter.wide != 0 ? 13 : 18;
    const uint32_t count = counter.wide != 0 ? 5 : 4;
    const LifePointUv uv = x.at<LifePointUv>(kLifePointDigitUv + (uint32_t)value * sizeof(LifePointUv));
    uint32_t list = x.callNid(ehsys::nid::SetSpriteSize, x.arg(0), 18, 37, width, 37);
    const uint32_t xPosition = (uint32_t)counter.screenX + 62 + width * (count - 1 - digitIndex);
    const uint32_t yPosition = (uint32_t)counter.screenY + 38;
    x.callNid(ehsys::nid::DrawSprite, list, xPosition, yPosition, 0, uv.u, uv.v, 0, 0);
}
static SwapReg reg_DrawLifePointDigit2D({"libduel_draw.DrawLifePointDigit2D", MODULE, offsetOf(0x09A67734), swap_DrawLifePointDigit2D});

/* FUN_09a67fd4(list, show): draws the two-row life-point display background. */
static void swap_DrawLifePointShowBack(SwapCtx &x) {
    const uint32_t showAddress = x.arg(1);
    uint32_t list = beginLifePointSprite(x, x.arg(0), kLifePointShowTexture, 43, 17);
    const LifePointShowState &show = x.at<LifePointShowState>(showAddress);
    list = x.callNid(ehsys::nid::DrawSprite, list, show.screenX + 15, show.screenY + 7, 0, 85, 0, 0, 0);
    x.callNid(ehsys::nid::DrawSprite, list, show.screenX + 15, show.screenY + 48, 0, 85, 17, 0, 0);
}
static SwapReg reg_DrawLifePointShowBack({"libduel_draw.DrawLifePointShowBack", MODULE, offsetOf(0x09A67FD4), swap_DrawLifePointShowBack});

/* FUN_09a682d4(list, x, y, glyph): draws a question-mark marker or a decimal glyph. */
static void swap_DrawLifePointGlyph(SwapCtx &x) {
    const uint32_t list = x.arg(0), xPosition = x.arg(1), yPosition = x.arg(2);
    const int32_t glyph = (int8_t)x.arg(3);
    const uint32_t uiMode = x.callNidKeepRegs(ehsys::nid::GetUiMode);
    const uint32_t uvTable = uiMode == 0 ? kLifePointGlyphUvCompact : kLifePointGlyphUvWide;
    const uint32_t questionU = uiMode == 0 ? 111 : 200;
    const uint32_t questionV = uiMode == 0 ? 40 : 37;
    uint32_t u = questionU, v = questionV;
    if (glyph != '?') {
        if (glyph < '0' || glyph > '9') { x.ret(list); return; }
        const LifePointUv uv = x.at<LifePointUv>(uvTable + (uint32_t)(glyph - '0') * sizeof(LifePointUv));
        u = uv.u;
        v = uv.v;
    }
    x.callNid(ehsys::nid::DrawSprite, list, xPosition, yPosition, 0, u, v, 0, 0);
}
static SwapReg reg_DrawLifePointGlyph({"libduel_draw.DrawLifePointGlyph", MODULE, offsetOf(0x09A682D4), swap_DrawLifePointGlyph});

/* FUN_09a683b0(list, show): draws the flat life-point panel background. */
static void swap_DrawLifePointPanel2D(SwapCtx &x) {
    const uint32_t showAddress = x.arg(1);
    uint32_t list = beginLifePointSprite(x, x.arg(0), kLifePointPanelTexture, 184, 122);
    const LifePointShowState &show = x.at<LifePointShowState>(showAddress);
    x.callNid(ehsys::nid::DrawSprite, list, show.screenX, show.screenY, 0, 0, 122, 0, 0);
}
static SwapReg reg_DrawLifePointPanel2D({"libduel_draw.DrawLifePointPanel2D", MODULE, offsetOf(0x09A683B0), swap_DrawLifePointPanel2D});

}  // namespace

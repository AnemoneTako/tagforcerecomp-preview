/* libduel_draw: render-state toggles and camera display-list/matrix helpers. */
#include "../common/ehsys.h"
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

/* FUN_09a37898(list, on, depthMask): enables depth testing and sets its write mask, or disables it. */
static void swap_DepthEnable(SwapCtx &x) {
    const uint32_t list = x.arg(0), on = x.arg(1), mask = x.arg(2);
    x.c->r[2] = 1;
    if (on == 1) {
        x.c->r[5] = 1;
        x.c->r[4] = list;
        x.callNidKeepRegs(ehsys::nid::EnableState);
        x.c->r[5] = mask;
        x.c->r[4] = x.c->r[2];
        x.callNidKeepRegs(ehsys::nid::DepthMask);
        if (x.c->r[2] == 0) { x.ret(0); return; }
    }
    x.c->r[5] = x.c->r[2];
    x.callNidKeepRegs(ehsys::nid::DisableState);
}
static SwapReg reg_DepthEnable({"libduel_draw.DepthEnable", MODULE, offsetOf(0x09A37898), swap_DepthEnable});

/* FUN_09a378e4(list, on, operation, source, destination, fixedA, fixedB): toggles blending and sets its equation. */
static void swap_BlendEnable(SwapCtx &x) {
    const uint32_t list = x.arg(0), on = x.arg(1);
    const uint32_t operation = x.arg(2), source = x.arg(3), destination = x.arg(4);
    const uint32_t fixedA = x.arg(5), fixedB = x.arg(6);
    if (on == 1) {
        x.c->r[5] = 4;
        x.c->r[4] = list;
        x.callNidKeepRegs(ehsys::nid::EnableState);
        x.c->r[5] = operation;
        x.c->r[6] = source;
        x.c->r[7] = destination;
        x.c->r[8] = fixedA;
        x.c->r[9] = fixedB;
        x.c->r[4] = x.c->r[2];
        x.callNidKeepRegs(ehsys::nid::SetBlend);
        if (x.c->r[2] == 0) return;
    }
    x.c->r[5] = 4;
    x.callNidKeepRegs(ehsys::nid::DisableState);
}
static SwapReg reg_BlendEnable({"libduel_draw.BlendEnable", MODULE, offsetOf(0x09A378E4), swap_BlendEnable});

/* FUN_09a37ef0(layer): restores the matrix stacks and the screen viewport after a duel camera. */
static void swap_CameraEnd(SwapCtx &x) {
    const uint32_t layer = x.arg(0);
    x.c->r[4] = layer;
    x.c->r[5] = 0;
    x.callNidKeepRegs(ehsys::nid::BeginList);
    const uint32_t list = x.c->r[2];
    x.c->r[4] = 0;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
    x.callNidKeepRegs(ehsys::nid::PopMatrixStack);
    x.c->r[4] = 1;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
    x.callNidKeepRegs(ehsys::nid::PopMatrixStack);

    if (layer == 4) {
        x.c->r[4] = list; x.c->r[5] = 2122; x.c->r[6] = 2044; x.c->r[7] = 960; x.c->r[8] = 544;
        x.callNidKeepRegs(ehsys::nid::SetViewport);
        x.c->r[4] = x.c->r[2];
        if (x.c->r[4] != 0) goto finish;
        x.c->r[4] = list; x.c->r[6] = x.c->r[5]; x.c->r[7] = 480; x.c->r[8] = 272;
    } else {
        x.c->r[5] = 2048;
        x.c->r[4] = list; x.c->r[6] = x.c->r[5]; x.c->r[7] = 480; x.c->r[8] = 272;
    }
    x.callNidKeepRegs(ehsys::nid::SetViewport);
    x.c->r[4] = x.c->r[2];
finish:
    x.callNidKeepRegs(ehsys::nid::EndList);
}
static SwapReg reg_CameraEnd({"libduel_draw.CameraEnd", MODULE, offsetOf(0x09A37EF0), swap_CameraEnd});

/* FUN_09a37f90(layer, stencil): clears stencil and depth/color buffers for the selected layer. */
static void swap_ClearStencil(SwapCtx &x) {
    const uint32_t layer = x.arg(0), stencil = x.arg(1);
    x.c->r[4] = layer;
    x.c->r[5] = 0;
    x.callNidKeepRegs(ehsys::nid::BeginList);
    const uint32_t list = x.c->r[2];
    x.c->r[4] = list; x.c->r[5] = stencil;
    x.callNidKeepRegs(ehsys::nid::SetClearStencil);
    x.c->r[4] = x.c->r[2]; x.c->r[5] = 20;
    x.callNidKeepRegs(ehsys::nid::Clear);
    x.c->r[4] = x.c->r[2];
    x.callNidKeepRegs(ehsys::nid::EndList);
}
static SwapReg reg_ClearStencil({"libduel_draw.ClearStencil", MODULE, offsetOf(0x09A37F90), swap_ClearStencil});

/* FUN_09a37fd8(layer, x, y): appends a drawing offset to the layer's display list. */
static void swap_SetDrawOffset(SwapCtx &x) {
    const uint32_t layer = x.arg(0), offsetX = x.arg(1), offsetY = x.arg(2);
    x.c->r[4] = layer;
    x.c->r[5] = 0;
    x.callNidKeepRegs(ehsys::nid::BeginList);
    x.c->r[4] = x.c->r[2]; x.c->r[5] = offsetX; x.c->r[6] = offsetY;
    x.callNidKeepRegs(ehsys::nid::SetDrawOffset);
    x.c->r[4] = x.c->r[2];
    x.callNidKeepRegs(ehsys::nid::EndList);
}
static SwapReg reg_SetDrawOffset({"libduel_draw.SetDrawOffset", MODULE, offsetOf(0x09A37FD8), swap_SetDrawOffset});

/* FUN_09a38024(back): returns the front/back framebuffer address selected by graphics state bit 0. */
static void swap_GetFramebufferAddress(SwapCtx &x) {
    const uint32_t back = x.arg(0);
    /* The original calls the imported function without reloading r4..r11. */
    const uint32_t edram = x.callNidKeepRegs(ehsys::nid::GetEdramAddress);
    const uint32_t graphicsState = x.callNidKeepRegs(ehsys::nid::GetGraphicsState);
    const uint32_t buffer = x.at<uint32_t>(graphicsState) & 1;
    const uint32_t offset = back == 1 ? (buffer ? 0u : 0x88000u) : (buffer ? 0x88000u : 0u);
    x.ret(edram + offset);
}
static SwapReg reg_GetFramebufferAddress({"libduel_draw.GetFramebufferAddress", MODULE, offsetOf(0x09A38024), swap_GetFramebufferAddress, true});

/* FUN_09a38248(out, view, projection): copies projection * (view * current-model) to out. */
static void swap_MultiplyModelViewProjection(SwapCtx &x) {
    const uint32_t output = x.arg(0), view = x.arg(1), projection = x.arg(2);
    GuestStack frame(x, 144);
    const uint32_t model = frame.addr() + 80;
    const uint32_t product = frame.addr() + 16;

    x.c->r[4] = 2;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
    x.c->r[4] = model;
    x.callNidKeepRegs(ehsys::nid::GetCurrentMatrix34);

    x.c->r[4] = product; x.c->r[5] = view; x.c->r[6] = model;
    x.callNidKeepRegs(ehsys::nid::MultiplyMatrices4x4);
    x.c->r[4] = product; x.c->r[5] = projection; x.c->r[6] = product;
    x.callNidKeepRegs(ehsys::nid::MultiplyMatrices4x4);
    x.c->r[4] = output; x.c->r[5] = product;
    x.callNidKeepRegs(ehsys::nid::CopyMatrix4x4);
}
static SwapReg reg_MultiplyModelViewProjection({"libduel_draw.MultiplyModelViewProjection", MODULE, offsetOf(0x09A38248), swap_MultiplyModelViewProjection});

}  // namespace

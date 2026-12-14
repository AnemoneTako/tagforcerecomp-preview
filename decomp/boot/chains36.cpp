/* BOOT swaps: a thirty-sixth set of short call chains: three builders of graphics chip commands - a jump over
 * reserved space in a command list, an address command and a fixed text drawing setup (see small.h, README.md). */
#include "small.h"
#include <initializer_list>
#include <utility>

#define MODULE "BOOT"
using namespace boot;

namespace {
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }
uint16_t H(SwapCtx &x, uint32_t address) { return x.at<uint16_t>(address); }

void open(SwapCtx &x, uint32_t size, uint32_t raSlot, int keepSlot = -1, uint32_t keep = 0) {
    x.c->r[29] -= size; W(x, x.c->r[29] + raSlot) = x.c->r[31];
    if (keepSlot >= 0) { W(x, x.c->r[29] + keepSlot) = x.c->r[16]; x.c->r[16] = keep; }
}
void close(SwapCtx &x, uint32_t size, uint32_t raSlot, int keepSlot = -1) {
    x.c->r[31] = W(x, x.c->r[29] + raSlot);
    if (keepSlot >= 0) x.c->r[16] = W(x, x.c->r[29] + keepSlot);
    x.c->r[29] += size;
}
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) {
    x.callLocal(target, a0, a1, a2, a3, R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    return x.c->r[2];
}
uint32_t go(SwapCtx &x, uint32_t target) { return go(x, target, R(x, 4), R(x, 5), R(x, 6), R(x, 7)); }
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0) { return go(x, target, a0, R(x, 5), R(x, 6), R(x, 7)); }
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1) { return go(x, target, a0, a1, R(x, 6), R(x, 7)); }
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1, uint32_t a2) { return go(x, target, a0, a1, a2, R(x, 7)); }
/* the MIPS divide's rules, also for 0 and the one overflowing case */
void divide(SwapCtx &x, int32_t n, int32_t d) {
    if (d == 0) { x.c->lo = n < 0 ? 1u : 0xFFFFFFFFu; x.c->hi = (uint32_t)n; }
    else if (n == INT32_MIN && d == -1) { x.c->lo = 0x80000000u; x.c->hi = 0; }
    else { x.c->lo = (uint32_t)(n / d); x.c->hi = (uint32_t)(n % d); }
}

/* the MIPS unsigned divide's rules, also for 0 */
void divideU(SwapCtx &x, uint32_t n, uint32_t d) {
    if (d == 0) { x.c->lo = 0xFFFFFFFFu; x.c->hi = n; }
    else { x.c->lo = n / d; x.c->hi = n % d; }
}

const uint32_t tGpuSend = off(0x08834A14);
const uint32_t kFontPassTemplate = 0x088ED270, kFontTexture = 0x088ED190, kFontPalette = 0x08873380;

/* a stack frame of `size` bytes keeping ra and the listed (register, slot) pairs */
void push(SwapCtx &x, uint32_t size, uint32_t raSlot, std::initializer_list<std::pair<int, uint32_t>> regs) {
    x.c->r[29] -= size; W(x, x.c->r[29] + raSlot) = x.c->r[31];
    for (auto &p : regs) W(x, x.c->r[29] + p.second) = x.c->r[p.first];
}
void pop(SwapCtx &x, uint32_t size, uint32_t raSlot, std::initializer_list<std::pair<int, uint32_t>> regs) {
    x.c->r[31] = W(x, x.c->r[29] + raSlot);
    for (auto &p : regs) x.c->r[p.first] = W(x, x.c->r[29] + p.second);
    x.c->r[29] += size;
}
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* 0883922C (list, size): reserves `size` bytes (rounded up to 4) in a command list: sends a jump past them (the
 * high address part, then the low part) and moves the list's write position there */
static void swap_GpuListSkip(SwapCtx &x) {
    const uint32_t list = A(x, 0), size = A(x, 1);
    push(x, 32, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = list;
    x.c->r[3] = size + 3;
    x.c->r[4] = W(x, list);
    x.c->r[2] = (uint32_t)((int32_t)x.c->r[3] >> 2);
    if ((int32_t)x.c->r[3] < 0) x.c->r[2] = (uint32_t)((int32_t)(x.c->r[3] + 3) >> 2);
    const uint32_t end = x.c->r[4] + (x.c->r[2] << 2) + 32;
    x.c->r[16] = end;
    const uint32_t cmd = x.c->r[29] + 24;
    for (uint32_t i = 0; i < 8; i++) x.at<uint8_t>(cmd + i) = 0;
    W(x, cmd) = (((end & 0xFF000000) >> 24) & 0xF) << 16 | 0x10000000;
    x.c->r[3] = (end << 8) >> 8;
    x.c->r[2] = x.c->r[3] | 0x08000000;
    W(x, cmd + 4) = x.c->r[2];
    go(x, tGpuSend, x.c->r[4], cmd, 2);
    W(x, list) = end;
    pop(x, 32, 12, {{17, 8}, {16, 4}});
}
REG(GpuListSkip, false, nullptr)

/* 0883A67C (list, index, kind, address): sends one command with a 24-bit address whose command number is
 * 143 + 3 x index, plus 1 for kind 2 and 2 for kind 4 */
static void swap_GpuAddressCommand(SwapCtx &x) {
    const uint32_t list = A(x, 0), index = A(x, 1), kind = A(x, 2), address = A(x, 3);
    push(x, 32, 12, {});
    const uint32_t cmd = x.c->r[29] + 28;
    for (uint32_t i = 0; i < 4; i++) x.at<uint8_t>(cmd + i) = 0;
    x.c->r[5] = index * 3 + 143;
    x.c->r[2] = (address << 8) >> 8;
    if (kind == 4) x.c->r[5] += 2;
    else if (kind == 2) x.c->r[5] += 1;
    x.c->r[3] = x.c->r[5] << 24;
    x.c->r[2] |= x.c->r[3];
    W(x, cmd) = x.c->r[2];
    go(x, tGpuSend, list, cmd, 1);
    pop(x, 32, 12, {});
}
REG(GpuAddressCommand, false, nullptr)

/* 088478FC (list, address): copies a fixed 20-command setup (80 bytes) onto the stack, fills in the font texture's
 * and palette's addresses and the given address, and sends the 20 commands */
static void swap_GpuFontPassSend(SwapCtx &x) {
    const uint32_t list = A(x, 0), address = A(x, 1);
    push(x, 96, 12, {});
    const uint32_t sp = x.c->r[29];
    for (uint32_t i = 0; i < 80; i += 8) {
        x.c->r[3] = W(x, kFontPassTemplate + i);
        x.c->r[2] = W(x, kFontPassTemplate + i + 4);
        W(x, sp + 16 + i) = x.c->r[3];
        W(x, sp + 20 + i) = x.c->r[2];
    }
    x.c->r[8] = kFontPassTemplate + 80;
    const uint32_t tex = W(x, kFontTexture);
    x.c->r[7] = tex;
    W(x, sp + 40) = ((tex << 8) >> 8) | 0xA0000000;
    W(x, sp + 44) = ((tex >> 24) << 16) | 0xA8000200;
    W(x, sp + 68) = ((kFontPalette << 8) >> 8) | 0xB0000000;
    W(x, sp + 72) = ((kFontPalette >> 24) << 16) | 0xB1000000;
    W(x, sp + 80) = ((address << 8) >> 8) | 0x55000000;
    x.c->r[3] = address >> 24;
    x.c->r[2] = x.c->r[3] | 0x58000000;
    W(x, sp + 84) = x.c->r[2];
    go(x, tGpuSend, list, sp + 16, 20, x.c->r[7]);
    pop(x, 96, 12, {});
}
REG(GpuFontPassSend, false, nullptr)

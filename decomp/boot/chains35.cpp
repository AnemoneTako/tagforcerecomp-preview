/* BOOT swaps: a thirty-fifth set of short call chains: resetting a table of 768 slots, adding to a pair of capped
 * counters and printing to a file through a 1 KB buffer (see small.h, README.md). */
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

const uint32_t tSlotStop = off(0x088294E0), tOwnerStop = off(0x08837290), tClearBytes = off(0x0880E140),
               tCounterBlock = off(0x0883D698), tPrintFormatted = off(0x08813484), tFileFlush = off(0x0880C040);
const uint32_t kSlotTable = 0x088F88C0, kSlotOwner = 0x08901A40;
const uint32_t kCounterCap = 999999999;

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

/* 08829174 (): stops every one of the 768 slots (48 bytes each) that is in use, stops the owner when it is set and
 * not marked busy, then clears the whole table; answers 1 */
static void swap_SoundSlotsReset(SwapCtx &x) {
    push(x, 16, 12, {{16, 8}});
    for (uint32_t i = 0; i < 768; i++) {
        x.c->r[16] = i;
        x.c->r[3] = (i * 3) << 4;
        const uint32_t e = kSlotTable + x.c->r[3];
        x.c->r[4] = e + 384;
        x.c->r[2] = W(x, e + 404);
        if (x.c->r[2] != 0) go(x, tSlotStop, e + 384);
    }
    x.c->r[16] = 768;
    const uint32_t owner = W(x, kSlotOwner);
    x.c->r[4] = owner;
    if (owner != 0) {
        x.c->r[2] = W(x, kSlotOwner + 4);
        if (x.c->r[2] == 0) go(x, tOwnerStop, owner);
    }
    go(x, tClearBytes, kSlotTable, 0, 0x91A0);
    x.c->r[2] = 1;
    pop(x, 16, 12, {{16, 8}});
}
REG(SoundSlotsReset, false, nullptr)

/* 0883D938 (n): adds n to the first counter of the counter block (kept between 0 and 999,999,999) and, when n is
 * above 0, also to the second (capped at 999,999,999); answers the block */
static void swap_CounterPairAdd(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = n;
    const uint32_t p = go(x, tCounterBlock, n);
    x.c->r[3] = W(x, p + 88) + n;
    W(x, p + 88) = x.c->r[3];
    if ((int32_t)x.c->r[3] < 0) W(x, p + 88) = 0;
    x.c->r[3] = W(x, p + 88);
    x.c->r[1] = (int32_t)x.c->r[3] < (int32_t)(kCounterCap + 1) ? 1 : 0;
    if (x.c->r[1] == 0) { x.c->r[3] = kCounterCap; W(x, p + 88) = kCounterCap; }
    if ((int32_t)n > 0) {
        x.c->r[3] = W(x, p + 92) + n;
        x.c->r[1] = (int32_t)x.c->r[3] < (int32_t)(kCounterCap + 1) ? 1 : 0;
        W(x, p + 92) = x.c->r[3];
        if (x.c->r[1] == 0) { x.c->r[3] = kCounterCap; W(x, p + 92) = kCounterCap; }
    }
    pop(x, 16, 12, {{16, 8}});
}
REG(CounterPairAdd, false, nullptr)

/* 088133DC (file, format, args): prints into a temporary 1 KB stack buffer that writes through to the file, flushes
 * it, and copies the error flag back to the file; answers the printed length or -1 when the flush failed */
static void swap_FilePrintBuffered(SwapCtx &x) {
    const uint32_t fp = A(x, 0);
    x.c->r[29] -= 1136;
    const uint32_t sp = x.c->r[29];
    W(x, sp + 1124) = x.c->r[17];
    W(x, sp + 1120) = x.c->r[16];
    W(x, sp + 1128) = x.c->r[31];
    x.c->r[17] = fp;
    x.c->r[3] = sp + 96; x.c->r[7] = 1024;
    x.c->r[2] = x.at<uint16_t>(fp + 12) & ~2u;
    x.c->r[8] = x.at<uint16_t>(fp + 14);
    x.c->r[9] = W(x, fp + 28);
    x.c->r[10] = W(x, fp + 36);
    x.at<uint16_t>(sp + 12) = (uint16_t)x.c->r[2];
    x.at<uint16_t>(sp + 14) = (uint16_t)x.c->r[8];
    W(x, sp + 28) = x.c->r[9];
    W(x, sp + 36) = x.c->r[10];
    W(x, sp + 16) = sp + 96;
    W(x, sp + 20) = 1024;
    W(x, sp + 0) = sp + 96;
    W(x, sp + 8) = 1024;
    W(x, sp + 24) = 0;
    x.c->r[4] = sp;
    uint32_t r = go(x, tPrintFormatted);
    x.c->r[16] = r;
    x.c->r[4] = sp;
    if ((int32_t)r >= 0) {
        const uint32_t f = go(x, tFileFlush, sp);
        x.c->r[3] = 0xFFFFFFFF;
        if (f != 0) x.c->r[16] = 0xFFFFFFFF;
    }
    x.c->r[3] = x.at<uint16_t>(sp + 12) & 0x40;
    x.c->r[2] = x.c->r[16];
    if (x.c->r[3] != 0) {
        x.c->r[3] = x.at<uint16_t>(fp + 12) | 0x40;
        x.at<uint16_t>(fp + 12) = (uint16_t)x.c->r[3];
    }
    x.c->r[31] = W(x, sp + 1128);
    x.c->r[17] = W(x, sp + 1124);
    x.c->r[16] = W(x, sp + 1120);
    x.c->r[29] += 1136;
}
REG(FilePrintBuffered, false, nullptr)

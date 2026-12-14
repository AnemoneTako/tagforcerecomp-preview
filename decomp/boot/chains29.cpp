/* BOOT swaps: a twenty-ninth set of short call chains: a held-button repeat tick, writing a number as 16-bit text,
 * a check against a fixed set of cards, setting up the module table and setting a screen effect (see small.h,
 * README.md). */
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

const uint32_t tReverseText = off(0x08840B3C), tFill = off(0x0880E140), tModuleStart = off(0x08857104),
               tEffectSet = off(0x08820E2C), tEffectApply = off(0x088364F4), tEffectFinish = off(0x08836018);
const uint32_t kRepeatCounts = 0x08903D90, kRepeatLimit = 0x08903DB0, kModRecords = 0x08BF0808,
               kModuleList = 0x088EE8F4, kEffectBytes = 0x088EBAB8;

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

/* 08838B78 (held): one tick of the repeat counters for 32 buttons. A released button's counter goes back to its
 * starting value; a held one counts up, and when it reaches the limit it starts again from 0 and its bit is set in
 * the answer */
static void swap_InputRepeatTick(SwapCtx &x) {
    const uint32_t held = A(x, 0);
    const int32_t limit = (int8_t)x.at<uint8_t>(kRepeatLimit);
    const int32_t first = (int8_t)x.at<uint8_t>(kRepeatLimit + 1);
    x.c->r[8] = (uint32_t)limit;
    x.c->r[7] = 0u - ((uint32_t)first - (uint32_t)limit);
    x.c->r[6] = kRepeatCounts;
    uint32_t fired = 0, bit = 1;
    for (uint32_t i = 0; i < 32; i++, bit <<= 1) {
        const uint32_t at = kRepeatCounts + i;
        if ((held & bit) == 0) {
            x.c->r[3] = at;
            x.at<uint8_t>(at) = (uint8_t)x.c->r[7];
            continue;
        }
        x.c->r[5] = at;
        const uint32_t n = x.at<uint8_t>(at) + 1;
        x.at<uint8_t>(at) = (uint8_t)n;
        if ((int32_t)(int8_t)n >= limit) {
            x.at<uint8_t>(at) = 0;
            fired |= bit;
        }
    }
    x.c->r[9] = 32;
    x.c->r[10] = 0;
    x.c->r[3] = 0;
    x.c->r[2] = fired;
}
REG(InputRepeatTick, false, nullptr)

/* 08840C38 (text, value, width): writes the value's digits as 16-bit text (sign dropped), padded with '0' to at
 * least `width` digits and ended with 0; answers the number of digits */
static void swap_NumberToText16(SwapCtx &x) {
    const uint32_t text = A(x, 0), width = A(x, 2);
    int32_t v = (int32_t)A(x, 1);
    push(x, 16, 12, {{16, 8}});
    if (v < 0) v = (int32_t)(0u - (uint32_t)v);
    uint32_t n = 0;
    do {
        divide(x, v, 10);
        x.at<uint16_t>(text + (n << 1)) = (uint16_t)(x.c->hi + 48);
        n++;
        v = (int32_t)x.c->lo;
    } while (v > 0);
    while ((int32_t)n < (int32_t)width) x.at<uint16_t>(text + (n << 1)) = 48, n++;
    x.c->r[16] = n;
    x.c->r[2] = text + (n << 1);
    x.c->r[3] = 48;
    x.c->r[5] = (uint32_t)v;
    x.c->r[7] = 10;
    x.at<uint16_t>(x.c->r[2]) = 0;
    go(x, tReverseText);
    x.c->r[2] = n;
    pop(x, 16, 12, {{16, 8}});
}
REG(NumberToText16, false, nullptr)

/* 0884CBC4 (card): 1 for the eight cards 6315, 6316, 6317, 6570, 6573, 6574, 6578 and 6587, else 0 */
static void swap_CardInFixedSet(SwapCtx &x) {
    const uint32_t card = A(x, 0);
    static const uint32_t kSet[] = {6587, 6578, 6574, 6573, 6570, 6317, 6316, 6315};
    x.c->r[2] = 0;
    for (uint32_t id : kSet)
        if (card == id) { x.c->r[2] = 1; return; }
}
REG(CardInFixedSet, true, nullptr)

/* 08856DA0 (a, b): clears the module records, fills the two placeholder values (-1 becomes a, -2 becomes b) in the
 * fixed module list and starts it */
static void swap_ModuleTableSetup(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1);
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    x.c->r[18] = a; x.c->r[17] = b;
    go(x, tFill, kModRecords, 0, 1220);
    x.c->r[3] = 0xFFFFFFFF;
    x.c->r[4] = 0xFFFFFFFE;
    uint32_t e = kModuleList;
    for (; W(x, e + 8) != 0; e += 16) {
        const uint32_t v = W(x, e + 4);
        if (v == 0xFFFFFFFE) W(x, e + 4) = b;
        else if (v == 0xFFFFFFFF) W(x, e + 4) = a;
    }
    x.c->r[16] = e;
    x.c->r[2] = 0;
    go(x, tModuleStart, kModuleList);
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}
REG(ModuleTableSetup, false, nullptr)

/* 08823A30 (_, v, _, kind): for kind 5 only, sets up screen effect v (with two fixed bytes as extra settings),
 * applies it and finishes it; answers 2, otherwise 0 */
static void swap_ScreenEffectSet(SwapCtx &x) {
    const uint32_t v = A(x, 2), kind = A(x, 3);
    push(x, 48, 12, {});
    const uint32_t sp = x.c->r[29];
    for (uint32_t i = 0; i < 4; i++) x.at<uint8_t>(sp + 44 + i) = 0;
    x.c->r[3] = sp + 48;
    W(x, sp + 44) = sp + 16;
    x.c->r[4] = x.at<uint8_t>(kEffectBytes);
    x.c->r[8] = sp + 40;
    x.c->r[3] = x.at<uint8_t>(kEffectBytes + 1);
    x.at<uint8_t>(sp + 40) = (uint8_t)x.c->r[4];
    x.at<uint8_t>(sp + 41) = (uint8_t)x.c->r[3];
    x.c->r[2] = 0;
    if (kind == 5) {
        x.c->r[5] = v;
        go(x, tEffectSet, 0, v, 0, sp + 44);
        W(x, sp + 28) = 0;
        go(x, tEffectApply);
        x.c->r[4] = sp + 16;
        go(x, tEffectFinish);
        x.c->r[2] = 2;
    }
    pop(x, 48, 12, {});
}
REG(ScreenEffectSet, false, nullptr)

/* BOOT swaps: a tenth set of short call chains: a random range, save data scans, stream and thread setup, a panel
 * chain, an identity matrix check and a pair table lookup (see small.h, README.md). */
#include "small.h"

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

const uint32_t tRandom = off(0x0880FFA8), tSaveBase = off(0x0883D698), tSaveCheck = off(0x08840264),
               tStreamReset = off(0x0882C0D0), tPanelPrep = off(0x08834D34), tPanelPick = off(0x08856144),
               tDrawA = off(0x0883967C), tEventApply = off(0x08829A7C), tThreadMake = off(0x0880C13C);
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* 08869150 (lo, hi): a random number from lo to hi */
static void swap_RandomRange(SwapCtx &x) {
    const uint32_t lo = A(x, 0), hi = A(x, 1);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[16] = lo; x.c->r[17] = hi;
    if (hi == lo) x.c->r[2] = lo;
    else {
        const uint32_t r = go(x, tRandom);
        x.c->r[4] = hi - lo + 1;
        divideU(x, 0x7FFFFFFF, x.c->r[4]);
        x.c->r[3] = x.c->lo + 1;
        divideU(x, r, x.c->r[3]);
        x.c->r[2] = x.c->lo + lo;
    }
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(RandomRange, false, nullptr)

/* --- save data --- */
/* 08840278: 1 when any of the 75 save checks answers non-zero, else 0 */
static void swap_SaveAnyOf75(SwapCtx &x) {
    open(x, 16, 12, 8, 0);
    for (uint32_t i = 0;; i++) {
        x.c->r[16] = i + 1;
        if (go(x, tSaveCheck, i) != 0) { x.c->r[2] = 1; break; }
        x.c->r[1] = (int32_t)(i + 1) < 75;
        if (!x.c->r[1]) { x.c->r[2] = 0; break; }
    }
    close(x, 16, 12, 8);
}
REG(SaveAnyOf75, false, nullptr)
/* 088402FC (i, v): raises save byte i (0..23) to v when v is bigger */
static void swap_SaveByteMax(SwapCtx &x) {
    const uint32_t i = A(x, 0), v = A(x, 1);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = i; x.c->r[16] = v;
    const uint32_t base = go(x, tSaveBase);
    x.c->r[1] = (int32_t)i < 24;
    if (x.c->r[1]) {
        x.c->r[5] = i + base + 38868; x.c->r[4] = x.at<uint8_t>(x.c->r[5]); x.c->r[3] = v & 0xFF;
        x.c->r[1] = (int32_t)x.c->r[4] < (int32_t)x.c->r[3];
        if (x.c->r[1]) x.at<uint8_t>(x.c->r[5]) = (uint8_t)v;
    }
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(SaveByteMax, false, nullptr)

/* --- setup --- */
/* 0882C760 (s, on): resets a stream's state; when on, marks it running and resets its inner part */
static void swap_StreamStateInit(SwapCtx &x) {
    const uint32_t s = A(x, 0), on = A(x, 1);
    open(x, 16, 12, 8, s);
    if (on == 0) { W(x, s + 4) = 0; W(x, s + 20) = 0; x.c->r[3] = 0xFFFFFFFF; W(x, s + 28) = 0xFFFFFFFF; }
    else {
        W(x, s + 8) = 1; W(x, s + 36) = 0; W(x, s + 40) = 0;
        x.c->r[2] = s + 20; W(x, s + 4) = s + 20;
        go(x, tStreamReset);
        W(x, s + 28) = 0; W(x, s + 32) = 0;
    }
    close(x, 16, 12, 8);
}
REG(StreamStateInit, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 44}); })
/* 0880C330 (t): fills in a thread block (callback, counts, a list) and makes its three parts */
static void swap_ThreadSetupThree(SwapCtx &x) {
    const uint32_t t = A(x, 0);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 4) = x.c->r[31]; W(x, x.c->r[29]) = x.c->r[16]; x.c->r[16] = t;
    W(x, t + 60) = kThreadCallback; W(x, t + 56) = 1; W(x, t + 608) = 3;
    x.c->r[3] = t + 616; W(x, t + 612) = t + 616; W(x, t + 604) = 0; x.c->r[2] = 3;
    go(x, tThreadMake, W(x, t + 4), 4, 0, t);
    go(x, tThreadMake, W(x, t + 8), 9, 1, t);
    go(x, tThreadMake, W(x, t + 12), 10, 2, t);
    x.c->r[31] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 16;
}
REG(ThreadSetupThree, false, nullptr)

/* --- other --- */
/* 08853264 (a, b, c): prepares a panel, picks from a two-entry table and draws it */
static void swap_PanelDrawC(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c3 = A(x, 2);
    x.c->r[29] -= 32; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = b; x.c->r[16] = c3;
    const uint32_t slot = x.c->r[29] + 28;
    W(x, slot) = a;
    W(x, slot) = go(x, tPanelPrep, a, W(x, kModuleFlags + 20));
    x.callLocal(tPanelPick, slot, kPanelTableC, 2, b, c3, R(x, 9), R(x, 10), R(x, 11));
    const uint32_t pick = x.c->r[2];
    x.c->r[3] = 0x800000;
    x.callLocal(tDrawA, W(x, slot), 6, 0x800102, 2, 0, pick, R(x, 10), R(x, 11));
    W(x, slot) = x.c->r[2];
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 32;
}
REG(PanelDrawC, false, nullptr)
/* 08829DDC (a, b, ev, kind): for kind 5, applies the event when its id (or any id, when negative) matches b's */
static void swap_EventKind5Match(SwapCtx &x) {
    const uint32_t b = A(x, 1), ev = A(x, 2), kind = A(x, 3);
    open(x, 16, 12);
    x.c->r[2] = 5;
    if (kind == 5) {
        x.c->r[3] = W(x, ev + 16);
        bool run = (int32_t)x.c->r[3] < 0;
        if (!run) { x.c->r[2] = W(x, b); run = x.c->r[3] == x.c->r[2]; }
        if (run) go(x, tEventApply);
    }
    x.c->r[2] = 0;
    close(x, 16, 12);
}
REG(EventKind5Match, false, nullptr)
/* 0881C0E8 (m): 1 when the matrix's diagonal is 1.0 and its other six checked entries are 0 */
static void swap_MatIsIdentityA(SwapCtx &x) {
    const uint32_t m = A(x, 0);
    x.c->r[7] = m; x.c->r[4] = 0;
    x.c->r[3] = W(x, m); x.c->r[5] = 0x3F800000;
    if (x.c->r[3] == 0x3F800000) {
        x.c->r[5] = W(x, m + 16);
        if (x.c->r[5] == x.c->r[3]) {
            x.c->r[3] = W(x, m + 32);
            if (x.c->r[3] == x.c->r[5]) {
                const uint32_t any = W(x, m + 4) | W(x, m + 8) | W(x, m + 12) | W(x, m + 20) | W(x, m + 24) | W(x, m + 28);
                x.c->r[5] = any; x.c->r[4] = any < 1;
            }
        }
    }
    x.ret(x.c->r[4]);
}
REG(MatIsIdentityA, true, nullptr)
/* 0883E4E4 (key): the value paired with key in the 83-pair table, or 3 */
static void swap_PairTableLookup(SwapCtx &x) {
    const uint32_t key = A(x, 0) & 0xFFFF;
    x.c->r[5] = key; x.c->r[3] = kPairTable;
    for (uint32_t k = 0; k < 83; k++) {
        x.c->r[6] = 2 * k; x.c->r[4] = 4 * k;
        if (H(x, kPairTable + 4 * k) == key) { x.ret(H(x, kPairTable + 4 * k + 2)); return; }
    }
    x.c->r[6] = 166; x.ret(3);
}
REG(PairTableLookup, true, nullptr)

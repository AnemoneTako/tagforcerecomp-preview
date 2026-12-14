/* BOOT swaps: an eighteenth set of short call chains: two packed graphics commands, a screen mode check, a file
 * table search, swapping a stream limit and writing a 16-bit text character (see small.h, README.md). */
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

const uint32_t tGpuSend = off(0x08834A14), tModeRead = off(0x088680EC), tModeSet = off(0x088669D8),
               tSearch = off(0x0880A694);
const uint32_t kScreenKind = 0x08E26F38, kScreenSet = 0x08E26FDC, kFileTableStart = 0x08901C78,
               kFileTableEnd = 0x08901C7C, kFileCompare = 0x0882F2CC, kBadChar = 0x088F7F68;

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
/* clears n bytes on the stack at p */
void clear(SwapCtx &x, uint32_t p, uint32_t n) { for (uint32_t i = 0; i < n; i++) x.at<uint8_t>(p + i) = 0; }
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* 0883B6B8 (a, b, c, d, e, f): sends graphics commands 0xDF (b, d and c packed), 0xE0 (e) and 0xE1 (f) together */
static void swap_GpuTripleDF(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c = A(x, 2), d = A(x, 3), e = A(x, 4), f = A(x, 5);
    push(x, 32, 12, {});
    const uint32_t buf = x.c->r[29] + 20;
    clear(x, buf, 12);
    x.c->r[8] = b << 8;
    W(x, buf) = 0xDF000000 | (b << 8) | (d << 4) | c;
    x.c->r[7] = (e << 8) >> 8;
    W(x, buf + 4) = 0xE0000000 | x.c->r[7];
    x.c->r[3] = (f << 8) >> 8;
    W(x, buf + 8) = 0xE1000000 | x.c->r[3];
    go(x, tGpuSend, a, buf, 3);
    pop(x, 32, 12, {});
}
REG(GpuTripleDF, false, nullptr)

/* 0883B014 (a, b, c, d): sends graphics commands 0xC0 (the last value and b) and 0xC1 (d and c), then keeps b as
 * the new base */
static void swap_GpuPairC0(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c = A(x, 2), d = A(x, 3);
    push(x, 32, 12, {{16, 8}});
    x.c->r[16] = b;
    const uint32_t buf = x.c->r[29] + 24;
    clear(x, buf, 8);
    x.c->r[7] = W(x, kGpuC0Last);
    W(x, buf) = (x.c->r[7] << 8) | 0xC0000000 | b;
    W(x, buf + 4) = 0xC1000000 | (d << 8) | c;
    go(x, tGpuSend, a, buf, 2);
    x.c->r[3] = 0x08900000;
    W(x, kGpuC0Base) = b;
    pop(x, 32, 12, {{16, 8}});
}
REG(GpuPairC0, false, nullptr)

/* 08869914 (): when the screen mode reader reports a change, sets mode -1 (screen kind 38) or 33 (others) and marks
 * it set; answers 0 */
static void swap_ScreenModeCheck(SwapCtx &x) {
    push(x, 32, 12, {});
    const uint32_t flag = x.c->r[29] + 28;
    W(x, flag) = 0;
    go(x, tModeRead, flag);
    if (W(x, flag) != 0) {
        x.c->r[3] = W(x, kScreenKind);
        x.c->r[2] = 38;
        go(x, tModeSet, x.c->r[3] == 38 ? 0xFFFFFFFF : 33);
        x.c->r[3] = 1;
        W(x, kScreenSet) = 1;
    }
    pop(x, 32, 12, {});
    x.c->r[2] = 0;
}
REG(ScreenModeCheck, false, nullptr)

/* 0882F2D8 (key, out): looks key up in the sorted file table (16-byte entries); answers the entry's second word and
 * stores its third in *out, or -1 when the key is missing */
static void swap_FileTableFind(SwapCtx &x) {
    const uint32_t key = A(x, 0), out = A(x, 1);
    push(x, 32, 12, {{16, 8}});
    x.c->r[16] = out;
    const uint32_t lo = W(x, kFileTableStart);
    W(x, x.c->r[29] + 28) = key;
    const uint32_t n = (W(x, kFileTableEnd) - lo) >> 4;
    x.callLocal(tSearch, x.c->r[29] + 28, lo, n, 16, kFileCompare, R(x, 9), R(x, 10), R(x, 11));
    const uint32_t e = x.c->r[2];
    if (e == 0) x.c->r[2] = 0xFFFFFFFF;
    else {
        if (out != 0) { x.c->r[3] = W(x, e + 8); W(x, out) = x.c->r[3]; }
        x.c->r[2] = W(x, e + 4);
    }
    pop(x, 32, 12, {{16, 8}});
}
REG(FileTableFind, false, nullptr)

/* 0882CD88 (s, which, v): answers a stream's limit 1 (+88) or limit 0 (+84) and replaces it with v unless v is -1;
 * 0 for any other which */
static void swap_StreamLimitSwap(SwapCtx &x) {
    const uint32_t s = A(x, 0), which = A(x, 1), v = A(x, 2);
    x.c->r[2] = 1;
    if (which != 1 && which != 0) { x.c->r[2] = 0; return; }
    const uint32_t at = s + (which == 1 ? 88 : 84);
    x.c->r[2] = W(x, at);
    x.c->r[3] = 0xFFFFFFFF;
    if (v != 0xFFFFFFFF) W(x, at) = v;
}
REG(StreamLimitSwap, false, nullptr)

/* 08818EE0 (pp, ch): writes character ch to the 16-bit text at *pp (as a surrogate pair above 0xFFFF; the
 * replacement character for values that cannot be written) and moves *pp on */
static void swap_TextPutChar16(SwapCtx &x) {
    const uint32_t pp = A(x, 0);
    uint32_t ch = A(x, 1);
    uint32_t q = W(x, pp);
    x.c->r[3] = ch - 0xD800 < 2048 ? 1 : 0;
    if (ch > 0x10FFFF || x.c->r[3] != 0) { x.c->r[3] = 0x08900000; ch = W(x, kBadChar); }
    x.c->r[11] = 0xFFFF;
    x.c->r[5] = ch;
    if (ch <= 0xFFFF) x.at<uint16_t>(q) = (uint16_t)ch;
    else {
        const uint32_t t = ch - 0x10000;
        x.at<uint16_t>(q) = (uint16_t)((t >> 10) + 0xD800);
        q += 2;
        x.c->r[5] = (t & 0x3FF) + 0xFFFFDC00u;
        x.at<uint16_t>(q) = (uint16_t)x.c->r[5];
    }
    x.c->r[6] = q; x.c->r[25] = q + 2;
    W(x, pp) = q + 2;
    x.c->r[2] = 0xFFFF2800;
}
REG(TextPutChar16, false, nullptr)

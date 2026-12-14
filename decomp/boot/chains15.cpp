/* BOOT swaps: a fifteenth set of short call chains: a frame match counter, a panel request, a capped save value,
 * a scaled sound step, a pool block, a file name's dot, a font line width and a 16-bit text reader (see small.h,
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

const uint32_t tPanelAlloc = off(0x0883CC7C), tMemSet = off(0x0880E140), tPanelKind = off(0x088516A8),
               tPanelSend = off(0x0883BE7C), tSaveBase = off(0x0883F7D4), tSoundRead = off(0x088630F4),
               tSoundBusy = off(0x08863228), tSoundSet = off(0x0884F094), tPoolAlloc = off(0x0880D554),
               tStrLen = off(0x08811324);
const uint32_t kFrameMode = 0x08E26FC8, kFrameCountA = 0x08E2664C, kFrameCountB = 0x08E26648,
               kFrameWant = 0x08E26FCE, kFrameTable = 0x08E26A12, kBadChar = 0x088F7F68;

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

/* 08866AC4 (n): in mode 1, counts a frame, and counts a second time when the wanted value matches entry n
 * (164-byte entries) */
static void swap_FrameMatchCount(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    const uint32_t mode = x.at<uint8_t>(kFrameMode);
    x.c->r[5] = mode; x.c->r[3] = 1;
    if (mode != 1) return;
    x.c->r[6] = W(x, kFrameCountA) + 1; W(x, kFrameCountA) = x.c->r[6];
    x.c->r[5] = H(x, kFrameWant);
    x.c->r[4] = n * 164;
    x.c->r[3] = H(x, kFrameTable + n * 164);
    if (x.c->r[5] != x.c->r[3]) return;
    x.c->r[3] = 0x08E20000;
    x.c->r[4] = W(x, kFrameCountB) + 1; W(x, kFrameCountB) = x.c->r[4];
}
REG(FrameMatchCount, false, nullptr)

/* 08851910 (a, b, c): makes a cleared 140-byte panel request of kind 3 holding a, b and c, and sends it */
static void swap_PanelRequestMake(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), cc = A(x, 2);
    push(x, 32, 28, {{20, 24}, {19, 20}, {18, 16}, {17, 12}, {16, 8}});
    x.c->r[20] = a; x.c->r[19] = b; x.c->r[18] = cc;
    const uint32_t p = go(x, tPanelAlloc);
    x.c->r[17] = p; x.c->r[16] = b & 0xFFFF;
    go(x, tMemSet, p, 0, 140);
    x.c->r[2] = 3;
    x.at<uint16_t>(p + 4) = 3; x.at<uint16_t>(p + 6) = (uint16_t)a;
    x.at<uint16_t>(p + 8) = (uint16_t)b; x.at<uint16_t>(p + 10) = (uint16_t)cc;
    const uint32_t k = go(x, tPanelKind, b & 0xFFFF);
    go(x, tPanelSend, k);
    pop(x, 32, 28, {{20, 24}, {19, 20}, {18, 16}, {17, 12}, {16, 8}});
}
REG(PanelRequestMake, false, nullptr)

/* 0883FDCC (i, v): stores v, kept within 0..8000, in save entry i (18-byte entries) */
static void swap_SaveEntryClamp8000(SwapCtx &x) {
    const uint32_t i = A(x, 0), v = A(x, 1);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = i; x.c->r[16] = v;
    const uint32_t base = go(x, tSaveBase);
    const uint32_t p = base + i * 18;
    x.c->r[3] = i * 18; x.c->r[4] = p;
    int32_t s = (int32_t)v;
    if (s < 0) s = 0;
    else if (s > 8000) { s = 8000; x.c->r[3] = 8000; }
    x.at<uint16_t>(p + 16) = (uint16_t)s;
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(SaveEntryClamp8000, false, nullptr)

/* 088638B8 (a, b, c): passes on a sound step of (value << 15) / 15, or 0 while the sound is busy */
static void swap_SoundStepScaled(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), cc = A(x, 2);
    push(x, 32, 28, {{19, 24}, {18, 20}, {17, 16}, {16, 12}});
    x.c->r[19] = a; x.c->r[18] = b; x.c->r[17] = cc;
    const uint32_t v = go(x, tSoundRead, 0);
    x.c->r[3] = v << 15; x.c->r[2] = 15;
    divide(x, (int32_t)(v << 15), 15);
    x.c->r[16] = x.c->lo;
    if (go(x, tSoundBusy) != 0) x.c->r[16] = 0;
    go(x, tSoundSet, a, b | 1, x.c->r[16], cc);
    pop(x, 32, 28, {{19, 24}, {18, 20}, {17, 16}, {16, 12}});
}
REG(SoundStepScaled, false, nullptr)

/* 0880C194 (a, n): gets a block for n 92-byte items with a 12-byte header (0, n, start of the items) and clears
 * the items; 0 when there is no room */
static void swap_PoolBlockMake(SwapCtx &x) {
    const uint32_t n = A(x, 1);
    push(x, 16, 12, {{16, 0}, {18, 8}, {17, 4}});
    const int64_t m = (int64_t)(int32_t)n * 92;
    x.c->lo = (uint32_t)m; x.c->hi = (uint32_t)(m >> 32);
    const uint32_t size = (uint32_t)m;
    x.c->r[16] = size; x.c->r[18] = n;
    const uint32_t p = go(x, tPoolAlloc, R(x, 4), size + 12);
    x.c->r[17] = p; x.c->r[3] = p + 12;
    if (p == 0) {
        x.c->r[4] = p + 12; x.c->r[6] = size; x.c->r[5] = 0; x.c->r[2] = 0;
    } else {
        W(x, p + 4) = n; W(x, p) = 0; W(x, p + 8) = p + 12;
        go(x, tMemSet, p + 12, 0, size);
        x.c->r[2] = p;
    }
    pop(x, 16, 12, {{16, 0}, {18, 8}, {17, 4}});
}
REG(PoolBlockMake, false, nullptr)

/* 08833A1C (s): the last '.' in name s (not counting its first letter), or 0 when there is none */
static void swap_NameFindDot(SwapCtx &x) {
    const uint32_t s = A(x, 0);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = s;
    uint32_t q = s + go(x, tStrLen, s) - 1;
    x.c->r[3] = 46;
    while (true) {
        if (!(s < q)) { x.c->r[4] = 1; break; }
        x.c->r[4] = (uint32_t)(int32_t)x.at<int8_t>(q);
        if (x.c->r[4] == 46) break;
        q--;
    }
    x.c->r[2] = q == s ? 0 : q;
    pop(x, 16, 12, {{16, 8}});
}
REG(NameFindDot, false, nullptr)

/* 0884488C (): the font's line width: size * scale / 20, plus 448 when the font's 0x8000 flag is set; 0 with no
 * font */
static void swap_FontLineWidth(SwapCtx &x) {
    const uint32_t f = W(x, kFont);
    x.c->r[6] = f;
    if (f == 0) { x.ret(0); return; }
    const uint32_t scale = x.at<uint8_t>(f + 0x50C2B);
    const int64_t m = (int64_t)(int32_t)W(x, f + 0x50C18) * (int32_t)scale;
    x.c->r[5] = (uint32_t)m; x.c->r[4] = 20;
    divide(x, (int32_t)(uint32_t)m, 20);
    uint32_t r = x.c->lo;
    x.c->r[3] = H(x, f + 0x50C40) & 0x8000;
    if (x.c->r[3] != 0) r += 448;
    x.ret(r);
}
REG(FontLineWidth, true, nullptr)

/* 08818E74 (pp): reads the next character of a 16-bit text at *pp and moves *pp on: a surrogate pair gives both
 * halves in one word, a broken pair gives the replacement character */
static void swap_TextNextChar16(SwapCtx &x) {
    const uint32_t pp = A(x, 0);
    uint32_t q = W(x, pp);
    const uint32_t ch = H(x, q);
    q += 2;
    uint32_t r;
    if (((ch + 0x2800) & 0xFFFF) < 1024) {
        const uint32_t c2 = H(x, q);
        q += 2;
        r = ((c2 + 0x2400) & 0xFFFF) < 1024 ? (ch << 16) | c2 : W(x, kBadChar);
    } else if (((ch + 0x2400) & 0xFFFF) < 1024) r = W(x, kBadChar);
    else r = ch;
    x.c->r[3] = r; x.c->r[5] = q; x.c->r[6] = ch;
    W(x, pp) = q;
    x.c->r[2] = r;
}
REG(TextNextChar16, false, nullptr)

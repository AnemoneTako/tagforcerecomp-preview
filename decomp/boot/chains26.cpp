/* BOOT swaps: a twenty-sixth set of short call chains: draining the command list, setting a scroll position,
 * starting a card pick, stopping sounds by range and unlinking a movie's current chunk (see small.h, README.md). */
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

const uint32_t tCopy = off(0x0880DD1C), tPickLookup = off(0x08859EB0), tSoundNext = off(0x0885C238),
               tSoundRange = off(0x0885BCC4), tSoundStop = off(0x0885E668), tMovieNextChunk = off(0x0885214C);
const uint32_t kCmdCount = 0x08903400, kCmdList = 0x08903404, kCmdMarks = 0x08903804, kPickArgs = 0x08BF0CE8,
               kPickFlags = 0x08BF0CDE, kPickCard = 0x08BF0CDC, kPickInfo = 0x08BF0CF4, kSoundList = 0x08C218C4;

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

/* 08834A74 (dst): empties the command list: clears each command's mark (by its top byte), copies the commands to dst
 * and answers the address just after them */
static void swap_CommandListDrain(SwapCtx &x) {
    const uint32_t dst = A(x, 0);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[16] = dst;
    const uint32_t n = W(x, kCmdCount);
    W(x, kCmdCount) = 0;
    x.c->r[3] = kCmdMarks;
    for (int32_t i = 0; i < (int32_t)n; i++) x.at<uint8_t>(kCmdMarks + (W(x, kCmdList + ((uint32_t)i << 2)) >> 24)) = 0;
    x.c->r[17] = n << 2;
    go(x, tCopy, dst, kCmdList, n << 2);
    x.c->r[2] = dst + (n << 2);
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(CommandListDrain, false, nullptr)

/* 08849A10 (o, v): sets the cursor (low 5 bits at +210) to v; when a page size is kept at +206 and v reaches it, the
 * cursor goes to the last row and the rest goes to the scroll offset at +208. Then marks the object changed */
static void swap_ScrollPositionSet(SwapCtx &x) {
    const uint32_t o = A(x, 0), v = A(x, 1);
    const uint32_t page = x.at<uint8_t>(o + 206);
    if ((int32_t)page > 0 && !((int32_t)v < (int32_t)page)) {
        const uint32_t row = (page - 1) & 0x1F;
        x.c->r[7] = x.at<uint8_t>(o + 210);
        x.at<uint8_t>(o + 210) = (uint8_t)((x.c->r[7] & 0xFFFFFFE0) | row);
        x.c->r[3] = v - (x.at<uint8_t>(o + 210) & 0x1F);
        x.at<uint16_t>(o + 208) = (uint16_t)x.c->r[3];
    } else {
        const uint32_t b = x.at<uint8_t>(o + 210);
        x.at<uint8_t>(o + 210) = (uint8_t)((b & 0xFFFFFFE0) | (v & 0x1F));
    }
    x.c->r[6] = x.at<uint8_t>(o + 232);
    x.at<uint8_t>(o + 232) = (uint8_t)((x.c->r[6] & 0xFFFFFFFD) | 2);
    x.at<uint8_t>(o + 233) = 4;
    x.c->r[3] = 4;
    x.c->r[5] = 2;
}
REG(ScrollPositionSet, false, nullptr)

/* 08858950 (a, b, c): when all three are set, keeps them, marks a card pick as started and copies the picked card's
 * 8-byte info */
static void swap_CardPickBegin(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c = A(x, 2);
    push(x, 16, 12, {});
    if (a != 0 && b != 0 && c != 0) {
        W(x, kPickArgs) = a;
        W(x, kPickArgs + 4) = b;
        W(x, kPickArgs + 8) = c;
        x.c->r[3] = (x.at<uint8_t>(kPickFlags) & 0xFFFFFFFE) | 1;
        x.at<uint8_t>(kPickFlags) = (uint8_t)x.c->r[3];
        x.c->r[2] = 0x08BF0000;
        const uint32_t info = go(x, tPickLookup, x.at<uint16_t>(kPickCard));
        x.c->r[5] = info;
        if (info != 0) go(x, tCopy, kPickInfo, info, 8);
    }
    pop(x, 16, 12, {});
}
REG(CardPickBegin, false, nullptr)

/* 0885E810 (range, arg): stops every playing sound whose id falls in the given range; answers 1 */
static void swap_SoundStopByRange(SwapCtx &x) {
    const uint32_t range = A(x, 0), arg = A(x, 1);
    push(x, 32, 28, {{19, 24}, {18, 20}, {17, 16}, {16, 12}});
    x.c->r[19] = range; x.c->r[18] = arg;
    uint32_t s = go(x, tSoundNext, kSoundList, 0);
    x.c->r[16] = s;
    while (s != 0) {
        x.c->r[17] = s;
        const uint32_t next = go(x, tSoundNext, kSoundList, s);
        x.c->r[16] = next;
        if (go(x, tSoundRange, W(x, s + 28)) == range) go(x, tSoundStop, s, arg);
        s = next;
    }
    x.c->r[2] = 1;
    pop(x, 32, 28, {{19, 24}, {18, 20}, {17, 16}, {16, 12}});
}
REG(SoundStopByRange, false, nullptr)

/* 088522F0 (m, v): for v > 0, unlinks the current chunk (+140 / +144) and moves to the next one, answering 1 when
 * there is one; otherwise (or when there is none) clears the "reading" bit 1 at +136 while bit 3 is set. Answers 1
 * when the bit was cleared, else 0 */
static void swap_MovieUnlinkCurrent(SwapCtx &x) {
    const uint32_t m = A(x, 0), v = A(x, 1);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = m;
    bool clear;
    if ((int32_t)v > 0) {
        x.c->r[3] = W(x, m + 144);
        x.c->r[2] = W(x, m + 140);
        W(x, x.c->r[2] + 4) = x.c->r[3];
        W(x, m + 140) = 0;
        W(x, m + 144) = 0;
        clear = go(x, tMovieNextChunk) == 0;
        if (!clear) x.c->r[2] = 1;
    } else {
        x.c->r[2] = (uint32_t)((int32_t)((uint32_t)(int32_t)x.at<int8_t>(m + 136) << 28) >> 31);
        clear = x.c->r[2] != 0;
        x.c->r[2] = 0;
    }
    if (clear) {
        x.c->r[3] = 0;
        x.c->r[4] = (uint32_t)(int32_t)x.at<int8_t>(m + 136);
        x.at<uint8_t>(m + 136) = (uint8_t)(x.c->r[4] & 0xFFFFFFFD);
        x.c->r[2] = 1;
    }
    pop(x, 16, 12, {{16, 8}});
}
REG(MovieUnlinkCurrent, false, nullptr)

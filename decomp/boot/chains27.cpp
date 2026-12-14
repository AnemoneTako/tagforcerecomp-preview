/* BOOT swaps: a twenty-seventh set of short call chains: submitting an audio buffer, opening a card pick,
 * resetting a voice slot, a check against a fixed list and opening a file with a fixed extension (see small.h,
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

const uint32_t tCopy = off(0x0880DD1C), tAudioOut = off(0x08861AE8), tFill = off(0x0880E140),
               tPickRefresh = off(0x088590A4), tPickFade = off(0x088572EC), tFindChar = off(0x088115E0),
               tCopyText = off(0x0881128C), tFileOpen = off(0x08833540);
const uint32_t kAudioSide = 0x08BEF788, kAudioBuffers = 0x08BEF78C, kAudioChannel = 0x088ED950,
               kPickState = 0x08BF0CDC, kVoiceSlots = 0x08C25EC8, kVoiceParams = 0x08C26128, kFixedList = 0x088ED144,
               kFileSystem = 0x08903124, kFixedExt = 0x088EC254;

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

/* 0885039C (s, src): copies a block into the current one of two audio buffers, advances the stream's position (+16)
 * around its length (+24), sends the buffer out and switches to the other buffer; answers 0 */
static void swap_AudioBufferSubmit(SwapCtx &x) {
    const uint32_t s = A(x, 0);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = s;
    go(x, tCopy, W(x, kAudioBuffers + (W(x, kAudioSide) << 2)), R(x, 5), W(x, s + 28));
    divide(x, (int32_t)(W(x, s + 16) + 1), (int32_t)W(x, s + 24));
    W(x, s + 16) = x.c->hi;
    const uint32_t ch = W(x, kAudioChannel);
    x.c->r[3] = 0x088F0000;
    x.c->r[2] = kAudioBuffers + (W(x, kAudioSide) << 2);
    go(x, tAudioOut, 0, ch, ch, W(x, x.c->r[2]));
    x.c->r[4] = W(x, kAudioSide) ^ 1;
    W(x, kAudioSide) = x.c->r[4];
    x.c->r[3] = 0x08BF0000;
    x.c->r[2] = 0;
    pop(x, 16, 12, {{16, 8}});
}
REG(AudioBufferSubmit, false, nullptr)

/* 088578AC (card, b, c): clears the card pick state, keeps the card and the two values, marks the pick open and
 * starts its fade */
static void swap_CardPickOpen(SwapCtx &x) {
    const uint32_t card = A(x, 0), b = A(x, 1), c = A(x, 2);
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    x.c->r[18] = card; x.c->r[17] = b; x.c->r[16] = c;
    go(x, tFill, kPickState, 0, 136);
    x.at<uint16_t>(kPickState + 104) = 4;
    x.at<uint16_t>(kPickState) = (uint16_t)card;
    x.at<uint16_t>(kPickState + 94) = 1;
    W(x, kPickState + 108) = card & 0xFFFF;
    W(x, kPickState + 8) = c;
    W(x, kPickState + 4) = b;
    x.c->r[4] = 1;
    x.c->r[3] = card & 0xFFFF;
    x.c->r[2] = 0x08BF0000;
    go(x, tPickRefresh);
    go(x, tPickFade, 1, 0xFF000000, 16);
    x.at<uint16_t>(kPickState + 90) = 1;
    x.c->r[2] = 1;
    x.c->r[3] = 0x08BF0000;
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}
REG(CardPickOpen, false, nullptr)

/* 0886191C (n): resets voice slot n (0 to 7, 76 bytes each): when it is in use, clears its parameters in the second
 * table and sets flags 0x120000; otherwise clears its own fields. Answers 0, or 0x80440005 for a bad slot */
static void swap_VoiceSlotReset(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    x.c->r[5] = n;
    x.c->r[4] = n < 8 ? 1 : 0;
    x.c->r[3] = 0x80440005;
    if (n >= 8) { x.c->r[2] = 0x80440005; return; }
    x.c->r[9] = 76;
    const int64_t p = (int64_t)(int32_t)n * 76;
    x.c->lo = (uint32_t)p; x.c->hi = (uint32_t)(p >> 32);
    x.c->r[8] = kVoiceSlots; x.c->r[7] = kVoiceParams;
    x.c->r[6] = x.c->lo;
    const uint32_t slot = x.c->r[6] + kVoiceSlots, par = x.c->r[6] + kVoiceParams;
    x.c->r[5] = slot; x.c->r[4] = par;
    if (W(x, slot + 28) == 0) {
        for (uint32_t o : {44u, 32u, 48u, 52u, 40u}) W(x, slot + o) = 0;
    } else {
        x.c->r[11] = W(x, slot + 24);
        x.c->r[12] = 0x120000;
        x.c->r[10] = x.c->r[11] | 0x120000;
        W(x, par + 44) = 0; W(x, par + 28) = 0; W(x, par + 32) = 0;
        W(x, slot + 24) = x.c->r[10];
        W(x, par + 48) = 0; W(x, par + 52) = 0; W(x, par + 40) = 0;
    }
    x.c->r[3] = 0;
    x.c->r[2] = 0;
}
REG(VoiceSlotReset, false, nullptr)

/* 08840884 (v): 1 when the 16-bit value is one of the three in a fixed sorted list, else 0 (binary search) */
static void swap_FixedListHas(SwapCtx &x) {
    const uint32_t key = A(x, 0) & 0xFFFF;
    x.c->r[5] = key;
    x.c->r[3] = kFixedList;
    int32_t lo = 0, hi = 2;
    for (;;) {
        x.c->r[6] = (uint32_t)hi; x.c->r[7] = (uint32_t)lo;
        x.c->r[1] = hi < lo ? 1 : 0;
        if (x.c->r[1] != 0) { x.c->r[2] = 0; return; }
        int32_t s = lo + hi;
        if (s < 0) s++;
        const int32_t mid = s >> 1;
        x.c->r[4] = (uint32_t)mid;
        const uint32_t v = x.at<uint16_t>(kFixedList + ((uint32_t)mid << 1));
        if (key == v) { x.c->r[2] = 1; return; }
        x.c->r[2] = v;
        x.c->r[1] = (int32_t)v < (int32_t)key ? 1 : 0;
        if (x.c->r[1] == 0) hi = mid - 1;
        else lo = mid + 1;
    }
}
REG(FixedListHas, true, nullptr)

/* 08833DF8 (path): when the part up to the '.' is short enough, copies the path, swaps its extension for a fixed one
 * and opens that file; answers 0 when the name is too long */
static void swap_FileOpenWithExt(SwapCtx &x) {
    const uint32_t path = A(x, 0);
    push(x, 48, 12, {{17, 8}, {16, 4}});
    const uint32_t name = x.c->r[29] + 16;
    x.c->r[16] = kFileSystem; x.c->r[17] = path;
    x.c->r[2] = go(x, tFindChar, path, 46) + 5 - path;
    x.c->r[2] = x.c->r[2] < 32 ? 1 : 0;
    if (x.c->r[2] == 0) x.c->r[2] = 0;
    else {
        go(x, tCopyText, name, path);
        const uint32_t dot = go(x, tFindChar, name, 46);
        if (dot != 0) go(x, tCopyText, dot, kFixedExt);
        go(x, tFileOpen, W(x, kFileSystem + 72), name, 0);
    }
    pop(x, 48, 12, {{17, 8}, {16, 4}});
}
REG(FileOpenWithExt, false, nullptr)

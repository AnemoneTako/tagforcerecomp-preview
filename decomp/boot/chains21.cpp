/* BOOT swaps: a twenty-first set of short call chains: pushing a script thread record, reading a movie chunk, a card
 * icon check, copying profile texts, counting text lines, sorting values and a growing sum (see small.h, README.md). */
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

const uint32_t tMovieReadSmall = off(0x088520AC), tJobPost = off(0x0882EAD0), tCardIcon = off(0x0884BC2C),
               tCardIconMore = off(0x0884D640), tTextById = off(0x0884055C), tTextCopy = off(0x08819868),
               tProfileValue = off(0x088404FC);
const uint32_t kMovieChunkDone = 0x088520AC, kProfileObject = 0x08E26634;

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

/* 0883C2B4 (a, b, c): moves to the next script thread record (12 bytes) and fills it with a, b and c; each store
 * reads the index again, as the original does */
static void swap_ScriptThreadPush(SwapCtx &x) {
    uint32_t *r = x.c->r;
    const uint32_t a = A(x, 0), b = A(x, 1), c = A(x, 2);
    const uint32_t n = W(x, kScriptThreadIndex);
    r[9] = kScriptThreadTable;
    r[2] = W(x, kScriptThreadTable + n * 12);
    r[8] = n + 1;
    W(x, kScriptThreadIndex) = r[8];
    W(x, kScriptThreadTable + r[8] * 12) = a;
    r[8] = W(x, kScriptThreadIndex);
    r[7] = r[8] * 12;
    W(x, kScriptThreadTable + 4 + r[7]) = b;
    r[5] = W(x, kScriptThreadIndex);
    r[4] = r[5] * 12;
    r[3] = kScriptThreadTable + 8 + r[4];
    W(x, r[3]) = c;
}
REG(ScriptThreadPush, false, nullptr)

/* 08852048 (m, n): when n > 0, reads the next part of movie m: up to 2048 bytes are read straight away, a bigger part
 * posts a 2048-byte read into the movie's buffer (+2220) for later and answers 1; answers 0 when n <= 0 */
static void swap_MovieReadChunk(SwapCtx &x) {
    const uint32_t m = A(x, 0), n = A(x, 1);
    push(x, 16, 12, {});
    if ((int32_t)n <= 0) x.c->r[2] = 0;
    else {
        const uint32_t left = W(x, m + 188);
        x.c->r[2] = left;
        x.c->r[1] = left < 2049 ? 1 : 0;
        x.c->r[10] = m;
        if (x.c->r[1] != 0) go(x, tMovieReadSmall);
        else {
            x.callLocal(tJobPost, W(x, m + 128), m, m + 2220, 2048, left - 2048, kMovieChunkDone, m, R(x, 11));
            x.c->r[2] = 1;
        }
    }
    pop(x, 16, 12, {});
}
REG(MovieReadChunk, false, nullptr)

/* 0884D9B4 (id): 1 for cards with icon 2 or 3, 0 for icon 0, otherwise whether the further icon check is above 0 */
static void swap_CardIconUsable(SwapCtx &x) {
    const uint32_t id = A(x, 0);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = id;
    const uint32_t icon = go(x, tCardIcon);
    x.c->r[3] = 2;
    if (icon == 2) x.c->r[2] = 1;
    else {
        x.c->r[3] = 3;
        if (icon == 3) x.c->r[2] = 1;
        else if (icon == 0) x.c->r[2] = 0;
        else x.c->r[2] = (int32_t)go(x, tCardIconMore, id) > 0 ? 1 : 0;
    }
    pop(x, 16, 12, {{16, 8}});
}
REG(CardIconUsable, false, nullptr)

/* 08863C60 (dst): copies texts 12, 13, 14 and 15 into the profile (the third goes to the profile object's +2252),
 * then stores the profile value and a 4 at +1280 and +1281 */
static void swap_ProfileTextsCopy(SwapCtx &x) {
    const uint32_t dst = A(x, 0);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = dst;
    go(x, tTextCopy, dst, 128, go(x, tTextById, 12));
    go(x, tTextCopy, dst + 128, 128, go(x, tTextById, 13));
    const uint32_t t14 = go(x, tTextById, 14);
    x.c->r[2] = W(x, kProfileObject);
    go(x, tTextCopy, x.c->r[2] + 2252, 128, t14);
    go(x, tTextCopy, dst + 256, 1024, go(x, tTextById, 15));
    x.at<uint8_t>(dst + 1280) = (uint8_t)go(x, tProfileValue);
    x.c->r[3] = 4;
    x.at<uint8_t>(dst + 1281) = 4;
    pop(x, 16, 12, {{16, 8}});
}
REG(ProfileTextsCopy, false, nullptr)

/* 08856D0C (text): counts the lines of text (split at '\n') up to the first empty line or the end, copying each line
 * into a 128-byte scratch area on the stack as the original does */
static void swap_TextCountLines(SwapCtx &x) {
    uint32_t *r = x.c->r;
    r[29] -= 128;
    r[2] = 0; r[6] = r[29]; r[5] = 10;
    for (;;) {
        r[7] = r[6];
        for (;;) {
            r[3] = (uint32_t)(int32_t)x.at<int8_t>(r[4]);
            if (r[3] == 10 || r[3] == 0) break;
            x.at<uint8_t>(r[7]) = (uint8_t)r[3];
            r[7]++; r[4]++;
        }
        if (r[7] == r[6]) break;
        r[3] = (uint32_t)(int32_t)x.at<int8_t>(r[4]);
        x.at<uint8_t>(r[7]) = 0;
        r[2]++;
        if (r[3] == 0) break;
        r[4]++;
    }
    r[29] += 128;
}
REG(TextCountLines, false, nullptr)

/* 0883FFA4 (values, n): sorts n 16-bit values from largest to smallest (signed), swapping in place */
static void swap_ValuesSortDown(SwapCtx &x) {
    uint32_t *r = x.c->r;
    const uint32_t v = A(x, 0), n = A(x, 1);
    r[11] = 0;
    r[6] = n - 1;
    for (;;) {
        r[3] = (int32_t)r[11] < (int32_t)r[6] ? 1 : 0;
        if (r[3] == 0) break;
        r[3] = r[11] << 1;
        r[10] = r[11] + 1;
        r[9] = v + r[3];
        for (;;) {
            r[3] = (int32_t)r[10] < (int32_t)n ? 1 : 0;
            if (r[3] == 0) break;
            r[3] = r[10] << 1;
            r[8] = v + r[3];
            r[7] = x.at<uint16_t>(r[8]);
            r[3] = x.at<uint16_t>(r[9]);
            r[1] = (int32_t)r[3] < (int32_t)r[7] ? 1 : 0;
            if (r[1] != 0) { x.at<uint16_t>(r[9]) = (uint16_t)r[7]; x.at<uint16_t>(r[8]) = (uint16_t)r[3]; }
            r[10]++;
        }
        r[11]++;
    }
}
REG(ValuesSortDown, false, nullptr)

/* 0883D768 (n): for 1 <= n < 100, adds up n terms that start at 7 and each grow by a seventh (rounded down) of the
 * one before; 0 for n = 0 or n >= 100 */
static void swap_GrowthSum7(SwapCtx &x) {
    uint32_t *r = x.c->r;
    const uint32_t n = A(x, 0);
    r[1] = (int32_t)n < 100 ? 1 : 0;
    if (r[1] == 0) { r[2] = 0; return; }
    r[7] = 1;
    if (n == 1) { r[2] = 7; return; }
    if (n == 0) { r[2] = 0; return; }
    r[6] = 7; r[2] = 7; r[5] = 7;
    for (;;) {
        r[3] = (int32_t)r[7] < (int32_t)n ? 1 : 0;
        if (r[3] == 0) break;
        x.c->lo = (uint32_t)((int32_t)r[6] / 7);
        x.c->hi = (uint32_t)((int32_t)r[6] % 7);
        r[7]++;
        r[3] = x.c->lo;
        r[6] += r[3];
        r[2] += r[6];
    }
}
REG(GrowthSum7, true, nullptr)

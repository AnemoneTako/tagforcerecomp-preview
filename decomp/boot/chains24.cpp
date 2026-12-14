/* BOOT swaps: a twenty-fourth set of short call chains: graphics commands 0x54 to 0x57, finding a rank, setting a
 * table slot, finding a 6-byte address in a list, drawing a scaled rectangle, a count tier and a search in a sorted
 * list (see small.h, README.md). */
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

const uint32_t tGpuSend = off(0x08834A14), tRankNeed = off(0x0884B558), tRankCount = off(0x0884BA50),
               tRankValue = off(0x0884BAB4), tCompare = off(0x0880DC98), tDrawBegin = off(0x08846D4C),
               tDrawMode = off(0x0884474C), tDrawColour = off(0x0884479C), tDrawGetLayer = off(0x08846BB8),
               tDrawSetLayer = off(0x08846B6C), tDrawRect = off(0x08845240), tDrawEnd = off(0x08846D98);
const uint32_t kAddressCount = 0x08E2692C, kAddressList = 0x08E26930;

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

/* 0883AB40 (a, b, c, d, e): sends graphics commands 0x54, 0x56, 0x55 and 0x57 carrying b, d, c and e (24 bits each) */
static void swap_GpuCommands54to57(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c = A(x, 2), d = A(x, 3), e = R(x, 8);
    push(x, 32, 12, {});
    const uint32_t buf = x.c->r[29] + 16;
    for (int i = 0; i < 16; i++) x.at<uint8_t>(buf + i) = 0;
    W(x, buf) = (b & 0xFFFFFF) | 0x54000000;
    W(x, buf + 4) = (d & 0xFFFFFF) | 0x56000000;
    W(x, buf + 8) = (c & 0xFFFFFF) | 0x55000000;
    W(x, buf + 12) = (e & 0xFFFFFF) | 0x57000000;
    x.c->r[7] = d & 0xFFFFFF;
    x.c->r[3] = e & 0xFFFFFF;
    x.c->r[2] = W(x, buf + 12);
    go(x, tGpuSend, a, buf, 4);
    pop(x, 32, 12, {});
}
REG(GpuCommands54to57, false, nullptr)

/* 0884BB04 (): the last rank whose needed value is not above the current one (rank index minus one) */
static void swap_RankIndexFind(SwapCtx &x) {
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    const uint32_t have = go(x, tRankNeed);
    x.c->r[17] = have;
    const uint32_t n = go(x, tRankCount) & 0xFFFF;
    x.c->r[16] = n;
    uint32_t i = 0;
    x.c->r[18] = 0;
    for (;;) {
        if ((int32_t)i >= (int32_t)n) { x.c->r[2] = i - 1; break; }
        const uint32_t v = go(x, tRankValue, i & 0xFFFF);
        const uint32_t need = go(x, tRankNeed, v & 0xFFFF);
        if ((int32_t)have < (int32_t)need) { x.c->r[2] = i - 1; break; }
        i++;
        x.c->r[18] = i;
    }
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}
REG(RankIndexFind, false, nullptr)

/* 0882F8B4 (t, v, i): writes v into slot i (16 bytes each, at +4) of table t's area when it fits; answers 1, or 0
 * when there is no table, v is 0, the area is missing or the slot is out of range */
static void swap_TableSlotSet(SwapCtx &x) {
    const uint32_t t = A(x, 0), v = A(x, 1), i = A(x, 2);
    x.c->r[2] = 0;
    if (t == 0 || v == 0) return;
    const uint32_t areaOff = W(x, t + 48);
    x.c->r[2] = areaOff;
    x.c->r[7] = t + 16;
    if (areaOff == 0) { x.c->r[2] = 0; return; }
    const uint32_t area = t + areaOff;
    x.c->r[4] = area;
    const uint32_t slot = area + (i << 4);
    x.c->r[3] = slot;
    const uint32_t end = area + W(x, t + 52);
    x.c->r[1] = end < slot ? 1 : 0;
    if (x.c->r[1] == 0) {
        W(x, slot + 4) = v;
        x.c->r[2] = 1;
    } else x.c->r[2] = 0;
}
REG(TableSlotSet, false, nullptr)

/* 08866C8C (key): the index of the 6-byte address equal to key in the address list, or -1 */
static void swap_AddressListFind(SwapCtx &x) {
    const uint32_t key = A(x, 0);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = key;
    uint32_t i = 0;
    for (;;) {
        x.c->r[16] = i;
        if ((int32_t)i >= (int32_t)W(x, kAddressCount)) { x.c->r[2] = 0xFFFFFFFF; break; }
        x.c->r[3] = i * 6;
        x.c->r[2] = kAddressList - 676 + x.c->r[3];
        if (go(x, tCompare, key, kAddressList + x.c->r[3], 6) == 0) { x.c->r[2] = i; break; }
        i++;
    }
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(AddressListFind, false, nullptr)

/* 08856444 (a, x0, y0, x1, y1, ., colour): draws a rectangle with coordinates scaled by 64, inside a draw begin/end
 * pair and on layer 0 (the old layer is put back) */
static void swap_DrawRectScaled(SwapCtx &x) {
    const uint32_t x0 = A(x, 1), y0 = A(x, 2), x1 = A(x, 3), y1 = R(x, 8), col = R(x, 10);
    push(x, 32, 28, {{21, 24}, {20, 20}, {19, 16}, {18, 12}, {17, 8}, {16, 4}});
    x.c->r[21] = x0; x.c->r[20] = y0; x.c->r[19] = x1; x.c->r[18] = y1; x.c->r[17] = col;
    go(x, tDrawBegin);
    go(x, tDrawMode, 4, 4);
    go(x, tDrawColour, 0x80000000);
    const uint32_t layer = go(x, tDrawGetLayer);
    x.c->r[16] = layer;
    go(x, tDrawSetLayer, 0);
    x.callLocal(tDrawRect, x0 << 6, y0 << 6, x1 << 6, y1 << 6, col, 0xFFFFFFFF, R(x, 10), R(x, 11));
    go(x, tDrawSetLayer, layer);
    go(x, tDrawEnd);
    pop(x, 32, 28, {{21, 24}, {20, 20}, {19, 16}, {18, 12}, {17, 8}, {16, 4}});
}
REG(DrawRectScaled, false, nullptr)

/* 0883FAE8 (n): the tier of a count: 0 below 2, 1 below 9, 2 below 41, 3 below 152, else 0 */
static void swap_CountTier(SwapCtx &x) {
    const int32_t n = (int32_t)A(x, 0);
    if (n < 2) { x.c->r[2] = 0; return; }
    if (n < 9) { x.c->r[1] = 1; x.c->r[2] = 1; return; }
    if (n < 41) { x.c->r[1] = 1; x.c->r[2] = 2; return; }
    x.c->r[1] = n < 152 ? 1 : 0;
    x.c->r[2] = n < 152 ? 3 : 0;
}
REG(CountTier, true, nullptr)

/* 08844EE0 (key, list, n): 1 when the 16-bit key is in the sorted list of n 16-bit values, else 0 (binary search) */
static void swap_SortedFind16(SwapCtx &x) {
    const uint32_t list = A(x, 1);
    const uint32_t key = A(x, 0) & 0xFFFF;
    x.c->r[4] = key;
    int32_t lo = 0, hi = (int32_t)A(x, 2) - 1;
    for (;;) {
        x.c->r[6] = (uint32_t)hi; x.c->r[7] = (uint32_t)lo;
        x.c->r[1] = hi < lo ? 1 : 0;
        if (x.c->r[1] != 0) { x.c->r[2] = 0; return; }
        int32_t s = lo + hi;
        if (s < 0) s++;
        const int32_t mid = s >> 1;
        x.c->r[3] = (uint32_t)mid;
        const uint32_t v = x.at<uint16_t>(list + ((uint32_t)mid << 1));
        if (key == v) { x.c->r[2] = 1; return; }
        x.c->r[2] = v;
        x.c->r[1] = (int32_t)v < (int32_t)key ? 1 : 0;
        if (x.c->r[1] == 0) hi = mid - 1;
        else lo = mid + 1;
    }
}
REG(SortedFind16, true, nullptr)

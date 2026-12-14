/* BOOT swaps: a thirty-seventh set of short call chains: a best-fit search over a block list, reading one of three
 * 16-bit values from a table entry and stepping a ring of queued items (see small.h, README.md). */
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

const uint32_t tEntryTable = off(0x0883D9C4), tQueueState = off(0x08851428), tQueueItemRun = off(0x08851150),
               tQueueWake = off(0x08850B98);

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

/* 088377FC (heap, size): among the heap's marked blocks (top bit set) whose length - the gap to the next block's
 * start - is at least `size`, answers the shortest one (the later one on a tie), or 0 */
static void swap_HeapBestFitFind(SwapCtx &x) {
    const uint32_t heap = A(x, 0), size = A(x, 1);
    auto *r = x.c->r;
    r[8] = W(x, heap + 8);
    r[3] = (uint32_t)x.at<uint16_t>(heap + 14) << 2;
    r[2] = 0; r[7] = 0;
    r[6] = r[8] + r[3];
    while (r[8] < r[6]) {
        r[3] = x.at<uint8_t>(r[8] + 3) >> 7;
        if (r[3] != 0) {
            r[4] = (W(x, r[8] + 4) << 1 >> 1) - (W(x, r[8]) << 1 >> 1);
            r[3] = W(x, r[8]) << 1 >> 1;
            r[3] = r[4] < size ? 1 : 0;
            if (r[3] == 0) {
                if (r[2] == 0) { r[7] = r[4]; r[2] = r[8]; }
                else {
                    r[3] = r[7] < r[4] ? 1 : 0;
                    if (r[3] == 0) { r[7] = r[4]; r[2] = r[8]; }
                }
            }
        }
        r[8] += 4;
    }
    r[3] = 0;
}
REG(HeapBestFitFind, true, nullptr)

/* 0883DDB4 (which, index): from entry `index` (8 bytes each) of a table, the 16-bit value at +28 for which 0,
 * +30 for which 1 and +32 for which 2; 0 for anything else */
static void swap_TableEntryHalfGet(SwapCtx &x) {
    const uint32_t which = A(x, 0), index = A(x, 1);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = which; x.c->r[16] = index;
    const uint32_t p = go(x, tEntryTable);
    x.c->r[4] = 0;
    x.c->r[3] = 2;
    if (which == 2 || which == 1 || which == 0) {
        x.c->r[3] = index << 3;
        x.c->r[2] = x.c->r[3] + p;
        x.c->r[4] = x.at<uint16_t>(x.c->r[2] + (which == 2 ? 32 : which == 1 ? 30 : 28));
    } else {
        x.c->r[3] = 1;
    }
    x.c->r[2] = x.c->r[4];
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(TableEntryHalfGet, false, nullptr)

/* 0885160C (queue): when the queue's state is 1 (or, asked again, 255), runs the current item and wakes the queue's
 * owner; either way moves the current position one step round the ring; answers 0 */
static void swap_QueueStepNext(SwapCtx &x) {
    const uint32_t q = A(x, 0);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = q;
    bool run = go(x, tQueueState, q) == 1;
    x.c->r[3] = 1;
    if (!run) {
        run = go(x, tQueueState, q) == 255;
        x.c->r[3] = 255;
    }
    x.c->r[3] = W(x, q + 20);
    if (run) {
        x.c->r[3] <<= 2;
        x.c->r[2] = W(x, q + 8) + x.c->r[3];
        go(x, tQueueItemRun, W(x, x.c->r[2]));
        x.c->r[3] = W(x, q + 20);
    }
    x.c->r[2] = W(x, q + 28);
    x.c->r[3] += 1;
    divide(x, (int32_t)x.c->r[3], (int32_t)x.c->r[2]);
    x.c->r[2] = x.c->hi;
    W(x, q + 20) = x.c->r[2];
    if (run) go(x, tQueueWake, W(x, q + 36));
    x.c->r[2] = 0;
    pop(x, 16, 12, {{16, 8}});
}
REG(QueueStepNext, false, nullptr)

/* BOOT swaps: a thirty-third set of short call chains: adding a value to a small list, a handler chosen by name,
 * an entry's size and starting a movie's buffer (see small.h, README.md). */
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

const uint32_t tSlotLists = off(0x0883F7D4), tTextCompare = off(0x08811218), tTextLength = off(0x08811324),
               tMovieRefill = off(0x08852370);
const uint32_t kHandlerNameA = 0x088717D8, kHandlerNameB = 0x08871798;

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

/* 0883FCD0 (list, value): adds a 16-bit value to list number `list` (18-byte records, at most 6 values each) unless
 * it is already there or the list is full */
static void swap_SlotListAdd(SwapCtx &x) {
    const uint32_t list = A(x, 0), value = A(x, 1);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = list; x.c->r[16] = value;
    const uint32_t base = go(x, tSlotLists, list, value);
    x.c->r[3] = ((list << 3) + list) << 1;
    const uint32_t rec = base + x.c->r[3];
    x.c->r[5] = rec;
    const uint32_t count = x.at<uint16_t>(rec + 2);
    x.c->r[4] = count;
    x.c->r[1] = (int32_t)count < 6 ? 1 : 0;
    if (x.c->r[1] != 0) {
        uint32_t i = 0;
        bool found = false;
        for (; (int32_t)i < (int32_t)count; i++) {
            x.c->r[3] = x.at<uint16_t>(rec + (i << 1) + 4);
            if (x.c->r[3] == value) { found = true; break; }
        }
        x.c->r[6] = i;
        if (!found) {
            x.at<uint16_t>(rec + (count << 1) + 4) = (uint16_t)value;
            x.c->r[3] = x.at<uint16_t>(rec + 2) + 1;
            x.at<uint16_t>(rec + 2) = (uint16_t)x.c->r[3];
        }
    }
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(SlotListAdd, false, nullptr)

/* 0880CE24 (obj, handler, name): with no name, answers the first known name; when the name is one of the two known
 * names, stores the name and handler in the object and answers the first known name; otherwise answers 0 */
static void swap_NamedHandlerSet(SwapCtx &x) {
    const uint32_t obj = A(x, 0), handler = A(x, 1), name = A(x, 2);
    push(x, 32, 16, {{19, 12}, {18, 8}, {17, 4}, {16, 0}});
    x.c->r[19] = 0x08870000; x.c->r[18] = handler; x.c->r[17] = obj; x.c->r[16] = name;
    x.c->r[5] = kHandlerNameA; x.c->r[4] = name;
    bool store = false;
    x.c->r[3] = kHandlerNameA;
    if (name != 0) {
        uint32_t r = go(x, tTextCompare, name, kHandlerNameA);
        x.c->r[5] = kHandlerNameB; x.c->r[4] = name;
        if (r == 0) store = true;
        else {
            r = go(x, tTextCompare, name, kHandlerNameB);
            x.c->r[3] = 0;
            if (r == 0) store = true;
        }
        if (store) {
            W(x, obj + 52) = name;
            W(x, obj + 48) = handler;
            x.c->r[3] = kHandlerNameA;
        }
    }
    x.c->r[2] = x.c->r[3];
    pop(x, 32, 16, {{19, 12}, {18, 8}, {17, 4}, {16, 0}});
}
REG(NamedHandlerSet, false, nullptr)

/* 088338A8 (header, entry): in a new-format file (version 3 or later), the 4-byte value stored just after the entry's
 * name; in an older file, the entry's size (up to the next entry's start or the file's end) */
static void swap_EntrySizeGet(SwapCtx &x) {
    const uint32_t hdr = A(x, 0), entry = A(x, 1);
    push(x, 16, 12, {{16, 8}});
    if ((int32_t)(W(x, hdr) >> 24) < 3) {
        x.c->r[2] = W(x, entry + 8);
        x.c->r[3] = x.c->r[2] != 0 ? W(x, entry + 12) : W(x, hdr + 4);
        x.c->r[2] = x.c->r[3] - W(x, entry + 4);
    } else {
        const uint32_t name = hdr + W(x, entry);
        x.c->r[16] = name;
        const uint32_t len = go(x, tTextLength, name);
        const uint32_t p = name + len + 1;
        x.c->r[5] = p;
        x.c->r[4] = x.at<uint8_t>(p + 1) << 8;
        x.c->r[3] = x.at<uint8_t>(p) + x.c->r[4] + (x.at<uint8_t>(p + 2) << 16);
        x.c->r[2] = ((uint32_t)x.at<uint8_t>(p + 3) << 24) + x.c->r[3];
    }
    pop(x, 16, 12, {{16, 8}});
}
REG(EntrySizeGet, false, nullptr)

/* 088520AC (movie, n): with n above 0, lines up the movie's read buffer on 16 bytes, works out how many sector
 * groups fit, marks the movie started and asks for a refill if it streams; answers 1, or 0 when n is 0 or less */
static void swap_MovieBufferStart(SwapCtx &x) {
    const uint32_t m = A(x, 0), n = A(x, 1);
    push(x, 16, 12, {});
    x.c->r[2] = 0;
    if ((int32_t)n > 0) {
        x.c->r[5] = m + W(x, m + 188) + 172;
        W(x, m + 148) = x.c->r[5];
        x.c->r[5] += 15;
        x.c->r[7] = x.c->r[5] & 0xFFFFFFF0;
        W(x, m + 148) = x.c->r[7];
        x.c->r[6] = m + (W(x, m + 132) - x.c->r[7]);
        x.c->r[5] = W(x, m + 204) << 11;
        divideU(x, x.c->r[6], x.c->r[5]);
        x.c->r[5] = x.c->lo;
        W(x, m + 152) = x.c->r[5];
        W(x, m + 156) = 0;
        W(x, m + 160) = 0;
        x.c->r[3] = 1;
        x.c->r[5] = (uint32_t)(int32_t)x.at<int8_t>(m + 136);
        x.c->r[2] = (x.c->r[5] & 0xFFFFFFFE) | 1;
        x.at<uint8_t>(m + 136) = (uint8_t)x.c->r[2];
        x.c->r[2] = (uint32_t)((int32_t)((uint32_t)(int32_t)(int8_t)x.c->r[2] << 29) >> 31);
        if (x.c->r[2] != 0) go(x, tMovieRefill, m, 0);
        x.c->r[2] = 1;
    }
    pop(x, 16, 12, {});
}
REG(MovieBufferStart, false, nullptr)

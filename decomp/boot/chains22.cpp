/* BOOT swaps: a twenty-second set of short call chains: a 0xC9 graphics command, retrying a sound start, finding a
 * card id from its code, a value hook that runs once and finding a sound record by id (see small.h, README.md). */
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

const uint32_t tGpuSend = off(0x08834A14), tSoundStart = off(0x0885DA64), tCardCode = off(0x0884B5B4),
               tValueHook = off(0x0886A654);
const uint32_t kGpuC9High = 0x08903F00, kGpuC9A = 0x08903EF8, kGpuC9B = 0x08903EFC, kHookState = 0x08E3B4D4,
               kSoundRecords = 0x08C21A98;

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

/* 0883AE84 (a, b, c): sends graphics command 0xC9 with the kept high value, c and b packed, and keeps b and c */
static void swap_GpuCommandC9(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c = A(x, 2);
    push(x, 32, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = b; x.c->r[16] = c;
    const uint32_t buf = x.c->r[29] + 28;
    W(x, buf) = 0;
    x.c->r[3] = (W(x, kGpuC9High) << 16) | 0xC9000000;
    W(x, buf) = x.c->r[3] | (c << 8) | b;
    go(x, tGpuSend, a, buf, 1);
    x.c->r[3] = 0x08900000;
    W(x, kGpuC9A) = b;
    W(x, kGpuC9B) = c;
    pop(x, 32, 12, {{17, 8}, {16, 4}});
}
REG(GpuCommandC9, false, nullptr)

/* 0885DE04 (a, b, c, flags): starts a sound; if that fails and flag 0x8000 is not set, tries once more with it set */
static void swap_SoundStartRetry(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c = A(x, 2);
    uint32_t d = A(x, 3);
    push(x, 32, 28, {{19, 24}, {18, 20}, {17, 16}, {16, 12}});
    x.c->r[18] = a; x.c->r[17] = b; x.c->r[16] = c;
    for (;;) {
        x.c->r[19] = d;
        x.callLocal(tSoundStart, a, b, c, d, 0, R(x, 9), R(x, 10), R(x, 11));
        if (x.c->r[2] != 0) break;
        x.c->r[3] = d & 0x8000;
        if (x.c->r[3] != 0) break;
        d = (d | 0x8000) & 0xFFFF;
    }
    pop(x, 32, 28, {{19, 24}, {18, 20}, {17, 16}, {16, 12}});
}
REG(SoundStartRetry, false, nullptr)

/* 0884B5E8 (code): the first card id from 4007 to 6957 whose code is the given one; -1 when none (or code 0) */
static void swap_CardIdFromCode(SwapCtx &x) {
    const uint32_t code = A(x, 0);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = code;
    x.c->r[16] = 4007;
    x.c->r[2] = 0xFFFFFFFF;
    if (code != 0) {
        for (;;) {
            if ((int32_t)x.c->r[16] >= 6958) { x.c->r[2] = 0xFFFFFFFF; break; }
            if (go(x, tCardCode, x.c->r[16]) == code) { x.c->r[2] = x.c->r[16]; break; }
            x.c->r[16]++;
        }
    }
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(CardIdFromCode, false, nullptr)

/* 0886B1BC (v): when the hook state is on (bit 0 at +12), passes v through the hook; unless the hook answers 1 the
 * state is switched off. Answers the (possibly changed) value */
static void swap_ValueHookOnce(SwapCtx &x) {
    const uint32_t v = A(x, 0);
    push(x, 32, 12, {});
    const uint32_t slot = x.c->r[29] + 28;
    W(x, slot) = v;
    const uint32_t st = W(x, kHookState);
    if (st == 0) x.c->r[2] = v;
    else {
        x.c->r[2] = x.at<uint8_t>(st + 12) & 1;
        if (x.c->r[2] != 0) {
            const uint32_t r = go(x, tValueHook, slot);
            x.c->r[3] = 1;
            if (r != 1) {
                x.c->r[5] = W(x, kHookState);
                x.c->r[3] = 0;
                x.c->r[4] = x.at<uint8_t>(x.c->r[5] + 12);
                x.at<uint8_t>(x.c->r[5] + 12) = (uint8_t)(x.c->r[4] & 0xFFFFFFFE);
            }
        }
        x.c->r[2] = W(x, slot);
    }
    pop(x, 32, 12, {});
}
REG(ValueHookOnce, false, nullptr)

/* 0885F204 (id): the 280-byte sound record an id (bit 0x20000000 set, record number in bits 16-23, serial in the low
 * 16 bits) points to, or 0 when the record is free or belongs to another id */
static void swap_SoundRecordById(SwapCtx &x) {
    const uint32_t id = A(x, 0);
    x.c->r[2] = 0;
    if ((id & 0x20000000) == 0) return;
    const uint32_t n = (id >> 16) & 0xFF;
    x.c->r[5] = n;
    const uint32_t rec = kSoundRecords + n * 280;
    x.c->r[3] = (uint32_t)(int32_t)x.at<int8_t>(rec + 48);
    if ((int32_t)x.c->r[3] < 0 || x.c->r[3] != n) return;
    x.c->r[3] = id & 0xFFFF;
    x.c->r[4] = x.at<uint16_t>(rec + 28);
    if (x.c->r[4] == x.c->r[3]) x.c->r[2] = rec;
}
REG(SoundRecordById, true, nullptr)

/* BOOT swaps: a twenty-eighth set of short call chains: running a screen effect, stepping a stream chunk, finding a
 * pick entry, binding a texture file and sending a command mode (see small.h, README.md). */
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

const uint32_t tEffectSet = off(0x08820E2C), tEffectRun = off(0x08823E50), tChunkTable = off(0x088522E0),
               tFileOpen = off(0x08833540), tEffectSetting = off(0x08820E14), tFeatureOff = off(0x088394BC),
               tFeatureOn = off(0x088392D4), tBindTexture = off(0x08834D34), tEffectDone = off(0x08820E20),
               tCommandAdd = off(0x08834A14);
const uint32_t kEffectBytes = 0x088EBB04, kPickTable = 0x08BF0CF0;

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

/* 08823F4C (_, v, _, kind): for kind 5 only, sets up screen effect v (with two fixed bytes as extra settings) and runs
 * it at full strength; otherwise answers 0 */
static void swap_ScreenEffectRun(SwapCtx &x) {
    const uint32_t v = A(x, 2), kind = A(x, 3);
    push(x, 48, 12, {});
    const uint32_t sp = x.c->r[29];
    for (uint32_t i = 0; i < 4; i++) x.at<uint8_t>(sp + 44 + i) = 0;
    x.c->r[3] = sp + 48;
    W(x, sp + 44) = sp + 16;
    x.c->r[4] = x.at<uint8_t>(kEffectBytes);
    x.c->r[8] = sp + 40;
    x.c->r[3] = x.at<uint8_t>(kEffectBytes + 1);
    x.at<uint8_t>(sp + 40) = (uint8_t)x.c->r[4];
    x.c->r[2] = 5;
    x.at<uint8_t>(sp + 41) = (uint8_t)x.c->r[3];
    if (kind != 5) x.c->r[2] = 0;
    else {
        x.c->r[5] = v;
        go(x, tEffectSet, 0, v, 0, sp + 44);
        x.c->r[2] = 0x3F800000;
        W(x, sp + 28) = 0x3F800000;
        x.c->r[4] = sp + 16;
        go(x, tEffectRun);
    }
    pop(x, 48, 12, {});
}
REG(ScreenEffectRun, false, nullptr)

/* 08852260 (s): moves stream s on to its next chunk (2 KB times the chunk size, wrapping at the chunk count), drops
 * the old links to that chunk from the table and answers its address */
static void swap_StreamChunkNext(SwapCtx &x) {
    const uint32_t s = A(x, 0);
    push(x, 16, 12, {{16, 8}});
    const uint32_t i = W(x, s + 156), size = W(x, s + 204), base = W(x, s + 148);
    const int64_t p = (int64_t)(int32_t)i * (int32_t)size;
    x.c->lo = (uint32_t)p; x.c->hi = (uint32_t)(p >> 32);
    x.c->r[3] = i + 1;
    W(x, s + 156) = i + 1;
    x.c->r[6] = x.c->lo << 11;
    const uint32_t chunk = base + x.c->r[6];
    x.c->r[16] = chunk;
    x.c->r[5] = base;
    x.c->r[2] = (int32_t)(i + 1) < (int32_t)W(x, s + 152) ? 1 : 0;
    if (x.c->r[2] == 0) W(x, s + 156) = 0;
    uint32_t e = go(x, tChunkTable);
    x.c->r[3] = 0xFFFFFFFF;
    for (;;) {
        x.c->r[4] = W(x, e);
        if (x.c->r[4] == 0xFFFFFFFF) break;
        x.c->r[4] = W(x, e + 4);
        if (x.c->r[4] == chunk) W(x, e + 4) = 0;
        e += 8;
    }
    x.c->r[2] = chunk;
    pop(x, 16, 12, {{16, 8}});
}
REG(StreamChunkNext, false, nullptr)

/* 08859EB0 (id): finds the 8-byte entry with this 16-bit id in the card pick's sorted table (a count, then the
 * entries); answers its address or 0 (binary search) */
static void swap_PickEntryFind(SwapCtx &x) {
    const uint32_t key = A(x, 0) & 0xFFFF;
    const uint32_t table = W(x, kPickTable);
    x.c->r[3] = table;
    x.c->r[5] = key;
    const uint32_t count = x.at<uint16_t>(table);
    x.c->r[2] = count;
    x.c->r[6] = table + 2;
    int32_t lo = 0, hi = (int32_t)(count - 1);
    for (;;) {
        x.c->r[7] = (uint32_t)hi; x.c->r[8] = (uint32_t)lo;
        x.c->r[1] = hi < lo ? 1 : 0;
        if (x.c->r[1] != 0) { x.c->r[2] = 0; return; }
        int32_t s = lo + hi;
        if (s < 0) s++;
        const int32_t mid = s >> 1;
        x.c->r[4] = (uint32_t)mid;
        const uint32_t entry = table + 2 + ((uint32_t)mid << 3);
        x.c->r[2] = entry;
        const uint32_t v = x.at<uint16_t>(entry);
        x.c->r[3] = v;
        if (key == v) return;
        x.c->r[1] = (int32_t)v < (int32_t)key ? 1 : 0;
        if (x.c->r[1] == 0) hi = mid - 1;
        else lo = mid + 1;
    }
}
REG(PickEntryFind, true, nullptr)

/* 08828E70 (_, item, name, kind): for kind 5 only, opens the named picture file and makes it the current texture,
 * turning drawing feature 9 on when it opened and off when it did not; answers 0 */
static void swap_TextureFileBind(SwapCtx &x) {
    const uint32_t item = A(x, 1), name = A(x, 2), kind = A(x, 3);
    push(x, 16, 12, {{16, 8}});
    x.c->r[2] = 5;
    if (kind == 5) {
        x.c->r[2] = W(x, item + 12);
        const uint32_t file = go(x, tFileOpen, W(x, x.c->r[2] + 8), W(x, name + 16), 0);
        x.c->r[16] = file;
        uint32_t r = go(x, tEffectSetting);
        if (file != 0) {
            r = go(x, tFeatureOn, r, 9);
            r = go(x, tBindTexture, r, file);
        } else {
            r = go(x, tFeatureOff, r, 9);
        }
        go(x, tEffectDone, r);
    }
    x.c->r[2] = 0;
    pop(x, 16, 12, {{16, 8}});
}
REG(TextureFileBind, false, nullptr)

/* 08839B00 (list, mode): adds a one-word mode command to a command list: 0x37000002 for mode 0, 0x37000001 for
 * mode 2 and 0x37000000 otherwise */
static void swap_CommandModeSend(SwapCtx &x) {
    const uint32_t list = A(x, 0), mode = A(x, 1);
    push(x, 32, 12, {});
    const uint32_t sp = x.c->r[29];
    for (uint32_t i = 0; i < 4; i++) x.at<uint8_t>(sp + 28 + i) = 0;
    x.c->r[3] = sp + 32;
    x.c->r[2] = mode == 0 ? 0x37000002u : mode == 2 ? 0x37000001u : 0x37000000u;
    W(x, sp + 28) = x.c->r[2];
    go(x, tCommandAdd, list, sp + 28, 1);
    pop(x, 32, 12, {});
}
REG(CommandModeSend, false, nullptr)

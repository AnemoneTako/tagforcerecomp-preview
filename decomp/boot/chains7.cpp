/* BOOT swaps: a seventh set of short call chains: one-word GPU commands, the sound random step, movie queue
 * pushes, save data helpers, list and slot helpers and drawing chains (see small.h, README.md). */
#include "small.h"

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

const uint32_t tGpuSend = off(0x08834A14), tSaveEntry = off(0x0883EEA4), tSaveMark = off(0x0883EEF8),
               tSaveEntryData = off(0x0883EFC4), tMemSet = off(0x0880E140), tSaveBase = off(0x0883D698),
               tTextCopyN = off(0x08840A64), tRectStart = off(0x08839D68), tRectDraw = off(0x08839B70),
               tPoolQuery = off(0x08837480), tStateA = off(0x088394BC), tStateB = off(0x088392D4),
               tStateC = off(0x0883B6B8), tStateD = off(0x0883AE84), tStateE = off(0x0883A9E4),
               tModuleReady = off(0x08851B08), tModuleCall = off(0x08851B7C), tDrawOwner = off(0x0883599C),
               tDrawA = off(0x0883967C), tDrawB = off(0x088398A8), tFileHeader = off(0x0882F924);
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- one-word GPU commands: build the word on the stack and send it --- */
static void sendWord(SwapCtx &x, uint32_t word, uint32_t r3) {
    const uint32_t a = A(x, 0);
    open(x, 32, 12);
    const uint32_t at = x.c->r[29] + 28;
    for (int i = 0; i < 4; i++) x.at<uint8_t>(at + i) = 0;
    x.c->r[3] = r3 == 0xFFFFFFFF ? at + 4 : r3;
    x.c->r[2] = word; W(x, at) = word;
    go(x, tGpuSend, a, at, 1);
    close(x, 32, 12);
}
#define GPUWORD(Name, kind)                                                                                              \
    static void swap_##Name(SwapCtx &x) { sendWord(x, A(x, 1) | (uint32_t)(kind) << 24, 0xFFFFFFFF); }                   \
    REG(Name, false, nullptr)
GPUWORD(GpuWord53, 0x53)
GPUWORD(GpuWord50, 0x50)
GPUWORD(GpuWordDE, 0xDE)
GPUWORD(GpuWordE7, 0xE7)
GPUWORD(GpuWordE6, 0xE6)
/* (a, low, high): the word is kind, high << 8, low */
#define GPUPAIR(Name, kind)                                                                                              \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t high = A(x, 2) << 8;                                                                              \
        sendWord(x, high | (uint32_t)(kind) << 24 | A(x, 1), high);                                                      \
    }                                                                                                                    \
    REG(Name, false, nullptr)
GPUPAIR(GpuPair36, 0x36)
GPUPAIR(GpuPairC6, 0xC6)
GPUPAIR(GpuPairC7, 0xC7)
static void swap_GpuWordCA(SwapCtx &x) { const uint32_t v = A(x, 1) & 0xFFFFFF; sendWord(x, v | 0xCA000000, v); }
REG(GpuWordCA, false, nullptr)
static void swap_GpuWord9BIsZero(SwapCtx &x) { const uint32_t z = A(x, 1) == 0; sendWord(x, z | 0x9B000000, z); }
REG(GpuWord9BIsZero, false, nullptr)

/* --- sound --- */
/* 08860888: one step of the sound random number state (two words, shifts and exclusive ors) */
static void swap_SoundRandomStep(SwapCtx &x) {
    const uint32_t high = W(x, kSoundRandom + 4), low = W(x, kSoundRandom);
    x.c->r[5] = (high << 31) | (low >> 1);
    W(x, kSoundRandom + 4) = high + (high + (low & 1));
    x.c->r[4] = x.c->r[5] ^ (low << 12);
    x.c->r[2] = x.c->r[4] ^ (x.c->r[4] >> 20); x.c->r[3] = 0x08C20000;
    W(x, kSoundRandom) = x.c->r[2];
}
REG(SoundRandomStep, false, [](SwapCtx &, Regions &out) { out.push_back({kSoundRandom, 8}); })
/* 08860110 (entry, a, b): sets a sound entry: a, a cleared field and b scaled by 10/58 (86 when b is negative) */
static void swap_SoundEntrySet(SwapCtx &x) {
    const uint32_t e = A(x, 0), a = A(x, 1), b = A(x, 2);
    uint32_t v = b;
    if (b != 0) {
        if ((int32_t)b >= 0) { x.c->r[3] = 58; divide(x, (int32_t)(b * 10), 58); v = x.c->lo; }
        else v = 86;
        x.c->r[6] = v;
    }
    x.at<uint16_t>(e + 8) = (uint16_t)v; x.at<uint16_t>(e) = (uint16_t)a; x.at<uint16_t>(e + 6) = 0;
}
REG(SoundEntrySet, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 10}); })

/* --- movie queue --- */
/* 08850930 (queue, v): stores v (or the last value plus the step, for -1) at the write index and moves it on */
static void swap_MovieQueuePush(SwapCtx &x) {
    const uint32_t q = A(x, 0);
    uint32_t v = A(x, 1);
    x.c->r[2] = 0xFFFFFFFF;
    if (v != 0xFFFFFFFF) W(x, q + 28) = v;
    else { x.c->r[3] = W(x, kMovieQueueAddB); x.c->r[2] = W(x, q + 28); v = x.c->r[2] + x.c->r[3]; W(x, q + 28) = v; }
    x.c->r[6] = W(x, q + 12) << 2; W(x, W(x, q + 8) + x.c->r[6]) = v;
    W(x, q + 20) = W(x, q + 20) + 1;
    x.c->r[5] = W(x, q + 12) + 1;
    divide(x, (int32_t)x.c->r[5], (int32_t)W(x, q + 24));
    x.c->r[3] = x.c->hi; W(x, q + 12) = x.c->r[3];
    x.c->r[2] = 0;
}
REG(MovieQueuePush, false, nullptr)

/* --- tables, lists and slots --- */
/* 08859F78 (n): the top 4 bits of module entry n, or 0 */
static void swap_ModuleEntryKind(SwapCtx &x) {
    const uint32_t n = A(x, 0), t = W(x, kModuleEntries);
    x.c->r[5] = t;
    if (t == 0) { x.ret(0); return; }
    x.c->r[3] = n & 0xFFFF; x.c->r[2] = W(x, t); x.c->r[4] = t + W(x, t + 4);
    x.c->r[1] = x.c->r[3] < x.c->r[2];
    if (!x.c->r[1]) { x.ret(0); return; }
    x.ret((W(x, x.c->r[4] + (x.c->r[3] << 2)) >> 28) & 15);
}
REG(ModuleEntryKind, true, nullptr)
/* 0884394C (slots): the first of 16 slots that is empty, or -1 */
static void swap_SlotFindFree(SwapCtx &x) {
    const uint32_t t = A(x, 0);
    for (uint32_t i = 0; i < 16; i++) {
        x.c->r[3] = W(x, t + i * 4);
        if (x.c->r[3] == 0) { x.ret(i); return; }
    }
    x.c->r[3] = 0; x.ret(0xFFFFFFFF);
}
REG(SlotFindFree, true, nullptr)
/* 0885C180 (list, node): adds node at the end of a linked list (the link sits at +10 of each node) and counts it */
static void swap_ListAppend(SwapCtx &x) {
    const uint32_t list = A(x, 0), node = A(x, 1);
    x.c->r[6] = node + H(x, list + 10);
    if (W(x, list) == 0) {
        W(x, x.c->r[6] + 4) = 0; W(x, x.c->r[6]) = 0; W(x, list) = node; W(x, list + 4) = node;
    } else {
        W(x, x.c->r[6]) = W(x, list + 4); W(x, x.c->r[6] + 4) = 0;
        x.c->r[6] = W(x, list + 4); x.c->r[3] = x.c->r[6] + H(x, list + 10);
        W(x, x.c->r[3] + 4) = node; W(x, list + 4) = node;
    }
    x.c->r[3] = H(x, list + 8) + 1; x.at<uint16_t>(list + 8) = (uint16_t)x.c->r[3];
}
REG(ListAppend, false, nullptr)
/* 0884185C (obj): frees all 16 memory slots of a script slot and clears its 76 bytes */
static void swap_ScriptSlotsFree(SwapCtx &x) {
    const uint32_t obj = A(x, 0);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = obj;
    for (uint32_t i = 0; i < 16; i++) { x.c->r[16] = i; go(x, fn::HeapFreeSlot, obj + i * 4, W(x, obj + 72)); }
    x.c->r[16] = 16;
    go(x, tMemSet, obj, 0, 76);
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(ScriptSlotsFree, false, nullptr)

/* --- save data --- */
/* 0883F088: marks all 48 save entries with 170 and clears their 40 data bytes */
static void swap_SaveEntriesReset(SwapCtx &x) {
    open(x, 16, 12, 8, 0);
    for (uint32_t i = 0; i < 48; i++) {
        x.c->r[16] = i;
        go(x, tSaveMark, i, 170);
        go(x, tMemSet, go(x, tSaveEntryData, i), 0, 40);
    }
    x.c->r[16] = 48; x.c->r[3] = 0;
    close(x, 16, 12, 8);
}
REG(SaveEntriesReset, false, nullptr)
/* 0883D6A4: works out the save data checksum, stores it and answers whether it changed */
static void swap_SaveChecksumUpdate(SwapCtx &x) {
    open(x, 16, 12);
    uint32_t p = go(x, tSaveBase) + 12, sum = 0;
    for (uint32_t i = 0; i < 32334; i++, p += 2) { x.c->r[3] = (p & 0xFFFF) ^ H(x, p); sum += x.c->r[3]; }
    x.c->r[7] = p; x.c->r[6] = 32334; x.c->r[5] = sum;
    x.c->r[4] = ~sum - 32334;
    x.c->r[3] = W(x, kSaveChecksum); W(x, kSaveChecksum) = x.c->r[4];
    x.c->r[2] = (x.c->r[3] ^ x.c->r[4]) != 0;
    close(x, 16, 12);
}
REG(SaveChecksumUpdate, false, [](SwapCtx &, Regions &out) { out.push_back({kSaveChecksum, 4}); })
/* 0883E35C (name): stores the player name (up to 63 letters) in the save state */
static void swap_SaveNameSet(SwapCtx &x) {
    const uint32_t name = A(x, 0);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    x.c->r[17] = name; W(x, x.c->r[29] + 4) = x.c->r[16];
    const uint32_t s = go(x, tSaveBase);
    x.c->r[16] = s;
    if (s != 0) { go(x, tMemSet, s + 19322, 0, 128); go(x, tTextCopyN, s + 19322, name, 63); }
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(SaveNameSet, false, nullptr)
/* 0883EFEC (n, i, v): stores halfword i (0..19) of save entry n */
static void swap_SaveEntryShortSet(SwapCtx &x) {
    const uint32_t i = A(x, 1), v = A(x, 2);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = i; x.c->r[16] = v;
    const uint32_t e = go(x, tSaveEntry);
    if (e != 0) {
        x.c->r[1] = (int32_t)i < 20;
        if (x.c->r[1]) { x.c->r[3] = (i << 1) + e; x.at<uint16_t>(x.c->r[3] + 2) = (uint16_t)v; }
    }
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(SaveEntryShortSet, false, nullptr)

/* --- drawing chains --- */
/* 08856208 / 08856278 (a, b, c, rect): starts a rectangle from rect's size, then draws it at rect's place */
#define RECTDRAW(Name, swapped, last)                                                                                    \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t a = A(x, 0), b = A(x, 1), c3 = A(x, 2), rect = A(x, 3);                                           \
        x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[18];                         \
        W(x, x.c->r[29] + 4) = x.c->r[17]; W(x, x.c->r[29]) = x.c->r[16];                                                \
        x.c->r[18] = b; x.c->r[17] = c3; x.c->r[16] = rect;                                                              \
        const uint32_t w = H(x, rect + 4), h = H(x, rect + 6);                                                           \
        x.c->r[8] = (swapped) ? w : h;                                                                                   \
        const uint32_t s = go(x, tRectStart, a, w, h, (swapped) ? h : w);                                                \
        x.callLocal(tRectDraw, s, b, c3, 0, H(x, rect), H(x, rect + 2), 0, (last));                                      \
        x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[18] = W(x, x.c->r[29] + 8);                                           \
        x.c->r[17] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 16;                              \
    }                                                                                                                    \
    REG(Name, false, nullptr)
RECTDRAW(RectDrawA, false, 0)
RECTDRAW(RectDrawB, true, 1)
/* 0883670C / 088369E4 (.., b, c, d, e, f): gets the drawing owner and passes it on with five values */
#define DRAWWITH(Name, target)                                                                                           \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t b = A(x, 1), c3 = A(x, 2), d = A(x, 3), e = R(x, 8), f = R(x, 9);                                 \
        x.c->r[29] -= 32; W(x, x.c->r[29] + 28) = x.c->r[31];                                                            \
        for (int i = 0; i < 5; i++) W(x, x.c->r[29] + 24 - 4 * i) = x.c->r[20 - i];                                      \
        x.c->r[20] = b; x.c->r[19] = c3; x.c->r[18] = d; x.c->r[17] = e; x.c->r[16] = f;                                 \
        const uint32_t owner = go(x, tDrawOwner);                                                                        \
        x.callLocal(target, owner, b, c3, d, e, f, R(x, 10), R(x, 11));                                                  \
        x.c->r[31] = W(x, x.c->r[29] + 28);                                                                              \
        for (int i = 0; i < 5; i++) x.c->r[20 - i] = W(x, x.c->r[29] + 24 - 4 * i);                                      \
        x.c->r[29] += 32;                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
DRAWWITH(DrawWithA, tDrawA)
DRAWWITH(DrawWithB, tDrawB)
/* 088576F4 (a, b): five drawing state steps in a row, each passing on the last answer */
static void swap_DrawStateChain(SwapCtx &x) {
    const uint32_t b = A(x, 1);
    open(x, 16, 12, 8, b);
    uint32_t r = go(x, tStateA, A(x, 0), 9);
    r = go(x, tStateB, r, 4);
    x.c->r[8] = 0; x.c->r[9] = 0;
    r = go(x, tStateC, r, 0, 2, 3);
    r = go(x, tStateD, r, 4, 0);
    go(x, tStateE, r, b);
    close(x, 16, 12, 8);
}
REG(DrawStateChain, false, nullptr)

/* --- other --- */
/* 08829940: asks the effect area word's owner about itself and answers the stack word, or 0 when there is no pool */
static void swap_EffectPoolQuery(SwapCtx &x) {
    open(x, 32, 12);
    x.c->r[2] = W(x, kEffectAreaWord); x.c->r[3] = 0x088F88C0;
    if (x.c->r[2] == 0) x.c->r[2] = 0;
    else {
        x.c->r[2] = 0x089088C0;
        go(x, tPoolQuery, W(x, kEffectAreaWord), x.c->r[29] + 28, 0);
        x.c->r[2] = W(x, x.c->r[29] + 28);
    }
    close(x, 32, 12);
}
REG(EffectPoolQuery, false, nullptr)
/* 088564F4 (a, b): calls the module with a and b when it reports ready, else answers 0 */
static void swap_ModuleCallIfReady(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), m = W(x, kModuleFlags + 28);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[18];
    W(x, x.c->r[29] + 4) = x.c->r[17]; W(x, x.c->r[29]) = x.c->r[16];
    x.c->r[16] = m; x.c->r[18] = a; x.c->r[17] = b;
    if (go(x, tModuleReady, m) == 0) x.c->r[2] = 0;
    else go(x, tModuleCall, m, a, b);
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[18] = W(x, x.c->r[29] + 8);
    x.c->r[17] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 16;
}
REG(ModuleCallIfReady, false, nullptr)
/* 0882FDF0 (p): word +28 of a file header (reading through the header's own table when it is marked), or -1 */
static void swap_FileHeaderWord28(SwapCtx &x) {
    const uint32_t p = A(x, 0);
    open(x, 16, 12);
    if (p == 0) x.c->r[2] = 0xFFFFFFFF;
    else {
        x.c->r[3] = W(x, p); x.c->r[2] = 0x1A464845;
        if (x.c->r[3] != 0x1A464845) x.c->r[2] = p;
        else go(x, tFileHeader);
        x.c->r[2] = W(x, x.c->r[2] + 28);
    }
    close(x, 16, 12);
}
REG(FileHeaderWord28, false, nullptr)

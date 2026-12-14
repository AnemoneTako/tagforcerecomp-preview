/* BOOT swaps: a fourth set of short call chains: settings bits, card number checks, effect area set-up, movie
 * queue steps, matrix checks and copies, sound helpers and C library wrappers (see small.h, README.md). */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }
uint8_t B(SwapCtx &x, uint32_t address) { return x.at<uint8_t>(address); }
uint16_t H(SwapCtx &x, uint32_t address) { return x.at<uint16_t>(address); }
int16_t SH16(SwapCtx &x, uint32_t address) { return x.at<int16_t>(address); }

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

const uint32_t kMemSet = off(0x0880E140), kMemCopy = off(0x0880DD1C), kPoolInit = off(0x088370A8),
               kFontFlush = off(0x088349A8), kNetSend = off(0x08841AD4), kLibcHandle = off(0x0880CDD4),
               kLibcThreeA = off(0x088152A0), kLibcThreeB = off(0x08816420), kEffectSlotApply = off(0x0882ACF8),
               kFontPendingStep = off(0x088478FC), kSoundEntryStep = off(0x08860110), kNetQuery = off(0x08868160),
               kNetRequest = off(0x088669D8), kHeapCall = off(0x08837404), kSaveItemExists = off(0x0883CEA8),
               kSaveItemMake = off(0x0883E43C), kSaveItemOpen = off(0x0883E4E4), kSoundFind = off(0x0885ECF8),
               kSoundStartAt = off(0x0885E0F0), kSoundPartA = off(0x088633B0), kSoundPartB = off(0x088634C4),
               kSaveEntry = off(0x0883EEA4), kScriptStart = off(0x088333A0), kEffectStepA = off(0x088364F4),
               kEffectRunA = off(0x08836190), kEffectRunB = off(0x08823E50), kModuleStackA = off(0x08856550),
               kModuleStackB = off(0x08852668), kModuleStackC = off(0x0885671C), kSound256 = off(0x088609FC);
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- save data --- */
#define CONFIGSET(Name, where, mask, shift)                                                                              \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t v = A(x, 0);                                                                                      \
        open(x, 16, 12, 8, v);                                                                                           \
        const uint32_t p = go(x, fn::SaveConfig, v) + (where);                                                           \
        x.c->r[4] = (v & (mask)) << (shift); x.c->r[5] = B(x, p);                                                        \
        x.c->r[3] = (x.c->r[5] & ~((uint32_t)(mask) << (shift))) | x.c->r[4]; x.at<uint8_t>(p) = (uint8_t)x.c->r[3];     \
        close(x, 16, 12, 8);                                                                                             \
    }                                                                                                                    \
    REG(Name, false, nullptr)
CONFIGSET(SaveConfigBits45Set, 0, 0x3, 4)
CONFIGSET(SaveConfigBits34Set, 1, 0x3, 3)
CONFIGSET(SaveConfigLow3SetB, 0, 0x7, 0)
/* 0883EF50 (n, v): the low 2 bits of save entry n's second byte = v, when the entry exists */
static void swap_SaveEntryLow2Set(SwapCtx &x) {
    const uint32_t n = A(x, 0), v = A(x, 1);
    open(x, 16, 12, 8, v);
    const uint32_t p = go(x, kSaveEntry, n, v);
    if (p != 0) {
        x.c->r[4] = v & 3; x.c->r[5] = B(x, p + 1); x.c->r[3] = (x.c->r[5] & ~3u) | x.c->r[4];
        x.at<uint8_t>(p + 1) = (uint8_t)x.c->r[3];
    }
    close(x, 16, 12, 8);
}
REG(SaveEntryLow2Set, false, nullptr)
/* 0883E908 (v): stores v as the save state's halfword at +18732 when v's low half is below 4 */
static void swap_SaveStateShortSet(SwapCtx &x) {
    const uint32_t v = A(x, 0);
    open(x, 16, 12, 8, v);
    const uint32_t state = go(x, fn::SystemSaveState, v);
    x.c->r[3] = v & 0xFFFF; x.c->r[1] = (int32_t)x.c->r[3] < 4;
    if (x.c->r[1]) x.at<uint16_t>(state + 18732) = (uint16_t)v;
    close(x, 16, 12, 8);
}
REG(SaveStateShortSet, false, nullptr)
/* 0884B8FC (n): opens save item n when it exists, else makes it */
static void swap_SaveItemOpenOrMake(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12, 8, n);
    if (go(x, kSaveItemExists, n) == 0) go(x, kSaveItemMake, n & 0xFFFF);
    else go(x, kSaveItemOpen, n & 0xFFFF);
    close(x, 16, 12, 8);
}
REG(SaveItemOpenOrMake, false, nullptr)
/* 0883CC98 (on, bits): turns bits of the system flag word on or off */
static void swap_SystemFlagsSet(SwapCtx &x) {
    const uint32_t on = A(x, 0), bits = A(x, 1);
    x.c->r[3] = 0x08A60000;
    if (on != 0) x.c->r[4] = W(x, kSystemFlags) | bits;
    else { x.c->r[5] = ~bits; x.c->r[4] = W(x, kSystemFlags) & x.c->r[5]; }
    W(x, kSystemFlags) = x.c->r[4];
}
REG(SystemFlagsSet, false, [](SwapCtx &, Regions &out) { out.push_back({kSystemFlags, 4}); })

/* --- cards --- */
/* 0884B43C (card): the card's index from the card list block (for card numbers from 4000 on), else 0 */
static void swap_CardIndexOf(SwapCtx &x) {
    const uint32_t card = A(x, 0);
    if ((int32_t)card < 4000) { x.ret(0); return; }
    x.c->r[3] = card << 1;
    x.ret(H(x, W(x, W(x, kCardTopList) + 56) + x.c->r[3] - 8000));
}
REG(CardIndexOf, true, nullptr)
static void swap_CardIsPairA(SwapCtx &x) { const uint32_t n = A(x, 0); x.ret(n == 6748 || n == 6739); }
REG(CardIsPairA, true, nullptr)
static void swap_CardIsPairB(SwapCtx &x) { const uint32_t n = A(x, 0); x.ret(n == 5246 || n == 4819); }
REG(CardIsPairB, true, nullptr)

/* --- effects --- */
/* 088290E8: clears the effect area and sets up its pool; answers 1 */
static void swap_EffectAreaInit(SwapCtx &x) {
    open(x, 16, 12);
    go(x, kMemSet, kEffectArea, 0, 0x91A0);
    const uint32_t pool = go(x, kPoolInit, kEffectPool, 16);
    x.c->r[3] = 0x08900000; W(x, kEffectAreaWord) = pool;
    x.c->r[2] = 1;
    close(x, 16, 12);
}
REG(EffectAreaInit, false, nullptr)
/* 0882912C (v): clears the effect area, marks it ready and stores v */
static void swap_EffectAreaInitWith(SwapCtx &x) {
    const uint32_t v = A(x, 0);
    open(x, 16, 12, 8, v);
    go(x, kMemSet, kEffectArea, 0, 0x91A0);
    x.c->r[2] = 1; x.c->r[3] = 0x08900000; W(x, kEffectAreaWord + 4) = 1; W(x, kEffectAreaWord) = v;
    close(x, 16, 12, 8);
}
REG(EffectAreaInitWith, false, nullptr)
/* 08828F84 (.., .., data, kind): for kind 5 copies 16 bytes from data + 16; answers 0 */
static void swap_EffectCopyIfFive(SwapCtx &x) {
    const uint32_t data = A(x, 2), kind = A(x, 3);
    open(x, 16, 12);
    x.c->r[2] = 5;
    if (kind == 5) { x.c->r[2] = 0x08900000; go(x, kMemCopy, W(x, kEffectCopyTo), data + 16, 16); }
    x.c->r[2] = 0;
    close(x, 16, 12);
}
REG(EffectCopyIfFive, false, nullptr)
/* 08823468 (.., .., data, kind): kind 5 copies 64 bytes of data + 16 to the stack, runs two steps; answers 2 */
static void swap_EffectRunIfFiveA(SwapCtx &x) {
    const uint32_t data = A(x, 2), kind = A(x, 3);
    open(x, 80, 12);
    x.c->r[2] = 5; x.c->r[5] = data + 16;
    if (kind == 5) {
        go(x, kMemCopy, x.c->r[29] + 16, data + 16, 64);
        go(x, kEffectStepA);
        go(x, kEffectRunA, x.c->r[29] + 16);
        x.c->r[2] = 2;
    } else x.c->r[2] = 0;
    close(x, 80, 12);
}
REG(EffectRunIfFiveA, false, nullptr)
/* 08823F08 (.., .., data, kind): kind 5 copies 12 bytes of data + 16 to the stack, adds 1.0 and runs a step */
static void swap_EffectRunIfFiveB(SwapCtx &x) {
    const uint32_t data = A(x, 2), kind = A(x, 3);
    open(x, 32, 12);
    x.c->r[2] = 5; x.c->r[5] = data + 16;
    if (kind == 5) {
        go(x, kMemCopy, x.c->r[29] + 16, data + 16, 12);
        x.c->r[2] = 0x3F800000; W(x, x.c->r[29] + 28) = 0x3F800000;
        go(x, kEffectRunB, x.c->r[29] + 16);
    } else x.c->r[2] = 0;
    close(x, 32, 12);
}
REG(EffectRunIfFiveB, false, nullptr)
/* 0882ADF8 (.., slot, from): copies 15 words into effect slot (60 bytes each), then applies it */
static void swap_EffectSlotLoad(SwapCtx &x) {
    const uint32_t slot = A(x, 1), from = A(x, 2);
    const uint32_t to = kEffectSlots + slot * 60;
    for (uint32_t i = 0; i < 15; i++) { x.c->r[2] = W(x, from + i * 4); W(x, to + i * 4) = x.c->r[2]; }
    x.c->r[3] = 0; x.c->r[7] = from + 60; x.c->r[8] = to + 60;
    x.callLocal(kEffectSlotApply, R(x, 4), slot, from, x.c->r[7], x.c->r[8], R(x, 9), R(x, 10), R(x, 11));
}
REG(EffectSlotLoad, false, nullptr)

/* --- text --- */
/* 08846DBC: flushes the font's pending word (+0x50C44), pushes it as a draw list start, then clears it */
static void swap_FontFlushPush(SwapCtx &x) {
    const uint32_t font = W(x, kFont);
    open(x, 16, 12, 8, font);
    x.c->r[2] = font + 0x50000;
    const uint32_t list = go(x, kFontFlush, W(x, font + 0x50C44), 0x13000000);
    go(x, fn::DrawListPush, list);
    x.c->r[3] = font + 0x50000; W(x, font + 0x50C44) = 0;
    close(x, 16, 12, 8);
}
REG(FontFlushPush, false, nullptr)
/* 08846D4C (v): stores v as the font's pending word, passes it through the pending step and stores the answer */
static void swap_FontPendingSet(SwapCtx &x) {
    const uint32_t v = A(x, 0), font = W(x, kFont);
    open(x, 16, 12, 8, font);
    x.c->r[3] = font + 0x50000; W(x, font + 0x50C44) = v; x.c->r[2] = font + 0x50000;
    const uint32_t r = go(x, kFontPendingStep, v, W(x, font + 0x50C14));
    x.c->r[3] = font + 0x50000; W(x, font + 0x50C44) = r;
    close(x, 16, 12, 8);
}
REG(FontPendingSet, false, nullptr)

/* --- movie queue (a ring of words: +8 list, +12 write index, +16 read index, +20 count, +24 size, +36 value) --- */
/* 0885016C (queue, v): stores v (or the value plus the step, for v = -1) and writes it at the write index */
static void swap_MovieQueueSet(SwapCtx &x) {
    const uint32_t q = A(x, 0);
    uint32_t v = A(x, 1);
    x.c->r[2] = 0xFFFFFFFF;
    if (v == 0xFFFFFFFF) { x.c->r[3] = W(x, kMovieQueueAdd); x.c->r[2] = W(x, q + 36); v = x.c->r[2] + x.c->r[3]; }
    W(x, q + 36) = v; x.c->r[5] = v;
    x.c->r[6] = W(x, q + 12); x.c->r[4] = x.c->r[6] << 2; x.c->r[3] = W(x, q + 8) + x.c->r[4];
    W(x, x.c->r[3]) = v;
    x.ret(0);
}
REG(MovieQueueSet, false, nullptr)
/* 08850990 (queue, out): takes the word at the read index into out, counts down and moves the read index on */
static void swap_MovieQueuePop(SwapCtx &x) {
    const uint32_t q = A(x, 0), out = A(x, 1);
    x.c->r[6] = W(x, q + 16) << 2; W(x, out) = W(x, W(x, q + 8) + x.c->r[6]);
    W(x, q + 20) = W(x, q + 20) - 1;
    x.c->r[5] = W(x, q + 16) + 1;
    const int32_t n = (int32_t)x.c->r[5], size = (int32_t)W(x, q + 24);
    /* the processor's divide: no crash for size 0 or the one overflowing case */
    if (size == 0) { x.c->lo = n < 0 ? 1u : 0xFFFFFFFFu; x.c->hi = (uint32_t)n; }
    else if (n == INT32_MIN && size == -1) { x.c->lo = 0x80000000u; x.c->hi = 0; }
    else { x.c->lo = (uint32_t)(n / size); x.c->hi = (uint32_t)(n % size); }
    x.c->r[3] = x.c->hi; W(x, q + 16) = x.c->r[3];
    x.ret(0);
}
REG(MovieQueuePop, false, nullptr)

/* --- network --- */
/* 0886C174: clears the 268-byte network block and stores its new 2048-byte pool at +264 */
static void swap_NetLocalInit(SwapCtx &x) {
    open(x, 16, 12, 8, kNetLocalBlock);
    go(x, kMemSet, kNetLocalBlock, 0, 268);
    W(x, kNetLocalBlock + 264) = go(x, kPoolInit, kNetLocalPool, 2048);
    close(x, 16, 12, 8);
}
REG(NetLocalInit, false, nullptr)
/* 0886A6FC: sends the waiting network data unless the send state is 1; answers whether it sent */
static void swap_NetSendIfNotOne(SwapCtx &x) {
    open(x, 16, 12);
    x.c->r[4] = W(x, kNetSendState); x.c->r[5] = kNetSendState; x.c->r[3] = 1; x.c->r[2] = 0;
    if (x.c->r[4] != 1) { go(x, kNetSend, kNetSendState + 4, kNetSendState + 80); x.c->r[2] = 1; }
    close(x, 16, 12);
}
REG(NetSendIfNotOne, false, nullptr)
/* 08867C58 / 08867C94: asks the network about one value and requests 10 when it is not negative, else another */
#define NETSTEP(Name, ask, onFail)                                                                                       \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        open(x, 16, 12);                                                                                                 \
        const uint32_t r = go(x, kNetQuery, ask);                                                                        \
        go(x, kNetRequest, (int32_t)r >= 0 ? 10u : (uint32_t)(onFail));                                                  \
        close(x, 16, 12);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
NETSTEP(NetStepA, 22, 33)
NETSTEP(NetStepB, 26, 38)

/* --- sound --- */
/* 0885EB80: the current sound entry (from the list after the index), or 0 when the index is negative */
static void swap_SoundCurrentEntry(SwapCtx &x) {
    const int32_t i = SH16(x, kSoundEntryIndex);
    if (i < 0) { x.ret(0); return; }
    x.c->r[3] = (uint32_t)i << 2;
    x.ret(W(x, kSoundEntryIndex + 4 + x.c->r[3]));
}
REG(SoundCurrentEntry, true, nullptr)
/* 0886014C (obj, n, a, b): applies sound entry n (10 bytes each, from +80) and marks the object (bit 8 of +40) */
static void swap_SoundEntryApply(SwapCtx &x) {
    const uint32_t obj = A(x, 0), n = A(x, 1), a = A(x, 2), b = A(x, 3);
    open(x, 16, 12, 8, obj);
    go(x, kSoundEntryStep, obj + n * 10 + 80, a, b);
    x.c->r[3] = H(x, obj + 40) | 0x100; x.at<uint16_t>(obj + 40) = (uint16_t)x.c->r[3];
    close(x, 16, 12, 8);
}
REG(SoundEntryApply, false, nullptr)
/* 08862FCC (a, b): when b is not negative, passes a to the sound heap call; answers whether it did */
static void swap_SoundHeapCallIfPositive(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1);
    open(x, 16, 12);
    if ((int32_t)b >= 0) { x.c->r[2] = 0x08C20000; go(x, kHeapCall, W(x, kSoundHeap), a); x.c->r[2] = 1; }
    else x.c->r[2] = 0;
    close(x, 16, 12);
}
REG(SoundHeapCallIfPositive, false, nullptr)
/* 088632A8 (a, add): finds sound a and starts it at found + add; 0 when not found */
static void swap_SoundFindStart(SwapCtx &x) {
    const uint32_t add = A(x, 1);
    open(x, 16, 12, 8, add);
    const uint32_t f = go(x, kSoundFind);
    if ((int32_t)f >= 0) go(x, kSoundStartAt, f + add, 0, 0);
    else x.c->r[2] = 0;
    close(x, 16, 12, 8);
}
REG(SoundFindStart, false, nullptr)
/* 0886351C: the first part's answer plus the second part's, or 0 when the first is 0 */
static void swap_SoundSumTwo(SwapCtx &x) {
    open(x, 16, 12, 8, R(x, 16));
    const uint32_t p = go(x, kSoundPartA);
    x.c->r[16] = p;
    if (p == 0) x.c->r[2] = 0;
    else x.c->r[2] = p + go(x, kSoundPartB);
    close(x, 16, 12, 8);
}
REG(SoundSumTwo, false, nullptr)
/* 08860360 (obj): (halfword +164 * signed halfword +152) >> 12, kept between 1 and 16384 */
static void swap_SoundScaleClamp(SwapCtx &x) {
    const uint32_t obj = A(x, 0);
    x.c->r[3] = H(x, obj + 164);
    const int64_t p = (int64_t)(int32_t)x.c->r[3] * (int32_t)SH16(x, obj + 152);
    x.c->lo = (uint32_t)p; x.c->hi = (uint32_t)(p >> 32);
    int32_t v = (int32_t)(uint32_t)p >> 12;
    if (v <= 0) v = 1;
    x.c->r[1] = v < 16385;
    x.ret(x.c->r[1] ? (uint32_t)v : 16384);
}
REG(SoundScaleClamp, true, nullptr)
/* 0885AE0C (samples): the average loudness of 256 samples (one every 4 bytes) */
static void swap_SoundAverageLevel(SwapCtx &x) {
    const uint32_t p = A(x, 0);
    uint32_t sum = 0, last = 0;
    for (uint32_t i = 0; i < 256; i++) { const int32_t s = SH16(x, p + i * 4); last = (uint32_t)(s < 0 ? -s : s); sum += last; }
    x.c->r[3] = last; x.c->r[4] = p + 1024; x.c->r[5] = sum;
    x.ret((uint32_t)((int32_t)sum >> 8));
}
REG(SoundAverageLevel, true, nullptr)
/* 088610C0: the sound call with 256 */
static void swap_SoundCall256(SwapCtx &x) {
    open(x, 16, 0);
    go(x, kSound256, 256);
    close(x, 16, 0);
}
REG(SoundCall256, false, nullptr)

/* --- matrices --- */
/* 0881BB2C (m): whether the 2x2 matrix is the identity (1, 0, 0, 1) */
static void swap_Mat2IsIdentity(SwapCtx &x) {
    const uint32_t m = A(x, 0);
    x.c->r[3] = W(x, m); x.c->r[6] = 0x3F800000; x.c->r[5] = 0;
    if (x.c->r[3] == 0x3F800000) {
        x.c->r[6] = W(x, m + 12);
        if (x.c->r[6] == x.c->r[3]) {
            x.c->r[5] = W(x, m + 4); x.c->r[2] = W(x, m + 8); x.c->r[4] = x.c->r[5] | x.c->r[2]; x.c->r[5] = x.c->r[4] == 0;
        }
    }
    x.ret(x.c->r[5]);
}
REG(Mat2IsIdentity, true, nullptr)
/* 0881C400 (to, from): copies a 4x4 matrix; answers to */
static void swap_Mat4Copy(SwapCtx &x) {
    const uint32_t to = A(x, 0), from = A(x, 1);
    for (uint32_t i = 0; i < 64; i += 16) {
        x.c->r[3] = W(x, from + i); x.c->r[4] = W(x, from + i + 4); x.c->r[5] = W(x, from + i + 8); x.c->r[10] = W(x, from + i + 12);
        W(x, to + i) = x.c->r[3]; W(x, to + i + 4) = x.c->r[4]; W(x, to + i + 8) = x.c->r[5]; W(x, to + i + 12) = x.c->r[10];
    }
    x.c->r[9] = to; x.c->r[6] = from + 64; x.c->r[7] = to + 64; x.c->r[8] = from + 64;
    x.ret(to);
}
REG(Mat4Copy, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 64}); })

/* --- C library and modules --- */
/* three-value C library wrappers: turn the first value into its handle, then pass everything on */
#define LIBCTHREE(Name, target)                                                                                          \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t a = A(x, 0), b = A(x, 1), c3 = A(x, 2);                                                           \
        x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[18];                         \
        W(x, x.c->r[29] + 4) = x.c->r[17]; W(x, x.c->r[29]) = x.c->r[16];                                                \
        x.c->r[18] = c3; x.c->r[17] = b; x.c->r[16] = a;                                                                 \
        go(x, target, go(x, kLibcHandle, a), a, b, c3);                                                                  \
        x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[18] = W(x, x.c->r[29] + 8);                                           \
        x.c->r[17] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 16;                              \
    }                                                                                                                    \
    REG(Name, false, nullptr)
LIBCTHREE(LibcPassThreeA, kLibcThreeA)
LIBCTHREE(LibcPassThreeB, kLibcThreeB)
/* 08852E84 (a, b): three module steps sharing a 280-byte stack buffer; answers the middle step's answer */
static void swap_ModuleStackCall(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1);
    x.c->r[29] -= 304; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = a; x.c->r[16] = b;
    const uint32_t buf = x.c->r[29] + 24;
    go(x, kModuleStackA, buf);
    x.c->r[17] = go(x, kModuleStackB, a, buf);
    go(x, kModuleStackC, b, buf);
    x.c->r[2] = x.c->r[17];
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 304;
}
REG(ModuleStackCall, false, nullptr)
/* 088331F8 (a, b): starts a script (b) once, storing a, unless one is already running; answers whether it did */
static void swap_ScriptStartOnce(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1);
    open(x, 16, 12);
    if (W(x, kScriptRunning) != 0) x.c->r[2] = 0;
    else { x.c->r[2] = 0x08900000; W(x, kScriptRunning) = a; go(x, kScriptStart, b, 1); x.c->r[2] = 1; }
    close(x, 16, 12);
}
REG(ScriptStartOnce, false, nullptr)

/* BOOT swaps: an eighth set of short call chains: more GPU command words, save data slots, card table reads and
 * checks, a 16-slot ring, handler and sound job helpers (see small.h, README.md). */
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

const uint32_t tGpuSend = off(0x08834A14), tSaveBase = off(0x0883D698), tFileHeader = off(0x0882F924),
               tCardIndex = off(0x0884B43C), tCardCount = off(0x0884BA50), tDisplayState = off(0x088340D4),
               tDisplaySet = off(0x0883482C), tMemSet = off(0x0880E140), tSaveA = off(0x08839098),
               tSaveB = off(0x08832F40), tSaveC = off(0x0882FF00), tSaveD = off(0x08832FB8), tSaveE = off(0x088391B0),
               tJobPost = off(0x0882EAD0), tSaveSlots = off(0x0883E534), tCheckLoad = off(0x08850C00),
               tCheckA = off(0x0884E764), tCheckB = off(0x0884E7EC), tQueueGet = off(0x0883CC7C),
               tQueueNote = off(0x088516A8), tQueueDone = off(0x0883BE7C);
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- GPU command words --- */
static void sendWords(SwapCtx &x, const uint32_t *words, uint32_t n) {
    const uint32_t a = A(x, 0);
    open(x, 32, 12);
    const uint32_t at = x.c->r[29] + 32 - 4 * n;
    for (uint32_t i = 0; i < 4 * n; i++) x.at<uint8_t>(at + i) = 0;
    for (uint32_t i = 0; i < n; i++) W(x, at + 4 * i) = words[i];
    go(x, tGpuSend, a, at, n);
    close(x, 32, 12);
}
/* (a, low, mid, high): the word is kind, high << 16, mid << 8, low */
#define GPUTRIPLE(Name, kind)                                                                                            \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t w = A(x, 3) << 16 | (uint32_t)(kind) << 24 | A(x, 2) << 8 | A(x, 1);                              \
        sendWords(x, &w, 1);                                                                                             \
    }                                                                                                                    \
    REG(Name, false, nullptr)
GPUTRIPLE(GpuTripleDB, 0xDB)
GPUTRIPLE(GpuTripleDC, 0xDC)
GPUTRIPLE(GpuTripleDD, 0xDD)
/* 0883B2F0 (a, b, c, d, e): kind 0xC5 with e << 16, d << 8, c << 2 and b */
static void swap_GpuWordC5(SwapCtx &x) {
    const uint32_t w = R(x, 8) << 16 | 0xC5000000 | A(x, 3) << 8 | A(x, 2) << 2 | A(x, 1);
    x.c->r[8] = R(x, 8) << 16; /* the original shifts the fifth value in its own register */
    sendWords(x, &w, 1);
}
REG(GpuWordC5, false, nullptr)
/* 0883A4D8 (a, b, c): two words, kind 0x4C with b << 4 and kind 0x4D with c << 4 */
static void swap_GpuPair4C4D(SwapCtx &x) {
    const uint32_t w[2] = {A(x, 1) << 4 | 0x4C000000, A(x, 2) << 4 | 0x4D000000};
    sendWords(x, w, 2);
}
REG(GpuPair4C4D, false, nullptr)
/* 088349A8 (p, word): stores word at p and answers p + 4; the first time a kind is seen, its word is added to a list */
static void swap_GpuWordNoteKind(SwapCtx &x) {
    const uint32_t p = A(x, 0), word = A(x, 1), kind = word >> 24;
    x.c->r[3] = kind;
    if (x.at<uint8_t>(kGpuKindSeen + kind) == 0) {
        x.at<uint8_t>(kGpuKindSeen + kind) = 1;
        const uint32_t n = W(x, kGpuKindCount);
        W(x, kGpuKindList + n * 4) = W(x, kGpuKindWords + kind * 4);
        x.c->r[3] = n + 1; W(x, kGpuKindCount) = n + 1;
    }
    W(x, p) = word;
    x.ret(p + 4);
}
REG(GpuWordNoteKind, false, [](SwapCtx &x, Regions &out) {
    out.push_back({kGpuKindSeen + (x.arg(1) >> 24), 1}); out.push_back({kGpuKindCount, 4});
    out.push_back({kGpuKindList + x.at<uint32_t>(kGpuKindCount) * 4, 4}); out.push_back({x.arg(0), 4});
})

/* --- files --- */
/* 0882FC4C (p): halfword +74 of a file header (through the header's own table when it is marked), or -1 */
static void swap_FileHeaderHalf74(SwapCtx &x) {
    const uint32_t p = A(x, 0);
    open(x, 16, 12);
    if (p == 0) x.c->r[2] = 0xFFFFFFFF;
    else {
        x.c->r[3] = W(x, p); x.c->r[2] = 0x1A464845;
        if (x.c->r[3] != 0x1A464845) x.c->r[2] = p;
        else go(x, tFileHeader);
        x.c->r[2] = H(x, x.c->r[2] + 74);
    }
    close(x, 16, 12);
}
REG(FileHeaderHalf74, false, nullptr)
/* 0882CC5C (f): a file's count less one when flag 2 is set; -1 with no file, -2 with no data */
static void swap_FileCountLess(SwapCtx &x) {
    const uint32_t f = A(x, 0);
    if (f == 0) { x.ret(0xFFFFFFFF); return; }
    const uint32_t d = W(x, f + 20);
    if (d == 0) { x.ret(0xFFFFFFFE); return; }
    x.c->r[3] = (W(x, f + 60) & 2) != 0;
    x.ret(W(x, d + 48) - x.c->r[3]);
}
REG(FileCountLess, true, nullptr)

/* --- save data --- */
/* 0883EEA4 (n): the address of save entry n (0..47, 42 bytes each), or 0 */
static void swap_SaveEntryAt(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12, 8, n);
    const uint32_t base = go(x, tSaveBase);
    if ((int32_t)n < 48) { x.c->r[4] = n * 7; x.c->r[3] = n * 42; x.c->r[2] = base + n * 42 + 36852; }
    else { x.c->r[3] = 0; x.c->r[2] = 0; }
    close(x, 16, 12, 8);
}
REG(SaveEntryAt, false, nullptr)
/* 0883EA38 (i, v) / 0883E9EC (i): one of three save halfwords (at +18740) */
static void swap_SaveTripleSet(SwapCtx &x) {
    const uint32_t i = A(x, 0), v = A(x, 1);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = i; x.c->r[16] = v;
    const uint32_t base = go(x, tSaveBase);
    if ((int32_t)i >= 0) {
        x.c->r[1] = (int32_t)i < 3;
        if (x.c->r[1]) { x.c->r[3] = (i << 1) + base; x.at<uint16_t>(x.c->r[3] + 18740) = (uint16_t)v; }
    }
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(SaveTripleSet, false, nullptr)
static void swap_SaveTripleGet(SwapCtx &x) {
    const uint32_t i = A(x, 0);
    open(x, 16, 12, 8, i);
    const uint32_t base = go(x, tSaveBase);
    if ((int32_t)i < 0) x.c->r[2] = 0;
    else {
        x.c->r[1] = (int32_t)i < 3;
        if (!x.c->r[1]) x.c->r[2] = 0;
        else { x.c->r[3] = i << 1; x.c->r[2] = H(x, x.c->r[3] + base + 18740); }
    }
    close(x, 16, 12, 8);
}
REG(SaveTripleGet, false, nullptr)
/* 0883E61C (n): word n-1 (n = 1..3) of the save slot record, or 0 */
static void swap_SaveSlotWord(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12, 8, n);
    const uint32_t p = go(x, tSaveSlots);
    if (n == 3) { x.c->r[3] = 3; x.c->r[2] = W(x, p + 8); }
    else if (n == 2) { x.c->r[3] = 2; x.c->r[2] = W(x, p + 4); }
    else { x.c->r[3] = 1; x.c->r[2] = n == 1 ? W(x, p) : 0; }
    close(x, 16, 12, 8);
}
REG(SaveSlotWord, false, nullptr)
/* 0883D22C: fills a 96-byte save info block (starting with the display state word) and passes it through five steps */
static void swap_SaveInfoSubmit(SwapCtx &x) {
    open(x, 112, 12);
    const uint32_t info = x.c->r[29] + 16;
    go(x, tMemSet, info, 0, 96);
    W(x, info) = W(x, go(x, tDisplayState));
    uint32_t r = go(x, tSaveA, 4, 0);
    r = go(x, tSaveB, r);
    r = go(x, tSaveC, r, W(x, kSaveInfoWord), info);
    r = go(x, tSaveD, r);
    go(x, tSaveE, r);
    close(x, 112, 12);
}
REG(SaveInfoSubmit, false, nullptr)

/* --- cards --- */
/* 0884B984 (card, out): copies the card's three halfwords from the table at +36 */
static void swap_CardTripleCopy(SwapCtx &x) {
    const uint32_t out = A(x, 1);
    open(x, 16, 12, 8, out);
    const uint32_t i = go(x, tCardIndex);
    x.c->r[6] = W(x, W(x, kCardTopList) + 36) + i * 6;
    for (uint32_t k = 0; k < 3; k++) { x.c->r[4] = H(x, x.c->r[6] + 2 * k); x.at<uint16_t>(out + 2 * k) = (uint16_t)x.c->r[4]; }
    x.c->r[7] = 3; x.c->r[5] = 4; x.c->r[3] = 0;
    close(x, 16, 12, 8);
}
REG(CardTripleCopy, false, nullptr)
/* 0884BA64 / 0884BAB4 (n): halfword +2 / +4 of entry n in the table at +40, when n is below the count, else 0 */
#define CARDPAIRHALF(Name, at)                                                                                           \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t n = A(x, 0) & 0xFFFF;                                                                             \
        open(x, 16, 12, 8, n);                                                                                           \
        const uint32_t count = go(x, tCardCount) & 0xFFFF;                                                               \
        x.c->r[1] = (int32_t)count < (int32_t)n;                                                                         \
        if (x.c->r[1]) x.c->r[2] = 0;                                                                                    \
        else { x.c->r[3] = n << 2; x.c->r[2] = H(x, W(x, W(x, kCardTopList) + 40) + x.c->r[3] + (at)); }                  \
        close(x, 16, 12, 8);                                                                                             \
    }                                                                                                                    \
    REG(Name, false, nullptr)
CARDPAIRHALF(CardPairHalfA, 2)
CARDPAIRHALF(CardPairHalfB, 4)
/* "is the card one of these four" checks */
#define CARDQUAD(Name, c1, c2, c3, c4)                                                                                   \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t n = A(x, 0);                                                                                      \
        x.ret(n == (c1) || n == (c2) || n == (c3) || n == (c4));                                                         \
    }                                                                                                                    \
    REG(Name, true, nullptr)
CARDQUAD(CardIsQuadA, 6767, 6766, 6765, 6653)
CARDQUAD(CardIsQuadB, 6591, 6498, 6419, 6199)
CARDQUAD(CardIsQuadC, 6308, 6304, 6303, 6302)
CARDQUAD(CardIsQuadD, 6829, 6828, 6827, 6826)
CARDQUAD(CardIsQuadE, 5399, 6759, 5276, 4658)
/* 0884E794 (obj): loads the object's check data, then answers 1 when the first check says 1, else whether the second
 * check says 0 */
static void swap_CardCheckChain(SwapCtx &x) {
    const uint32_t obj = A(x, 0);
    open(x, 32, 12, 8, obj);
    go(x, tCheckLoad, W(x, obj + 12), x.c->r[29] + 28);
    const uint32_t first = go(x, tCheckA, obj);
    x.c->r[3] = 1;
    if (first == 1) x.c->r[2] = 1;
    else x.c->r[2] = go(x, tCheckB, obj) == 0;
    close(x, 32, 12, 8);
}
REG(CardCheckChain, false, nullptr)

/* --- the 16-slot ring --- */
/* 0882EF78: from the ring's start slot onwards (wrapping), the address of the first slot word +8 that is set, or 0 */
static void swap_RingFindUsed(SwapCtx &x) {
    const uint32_t start = W(x, kRingStart);
    x.c->r[4] = start; x.c->r[5] = kRingSlots;
    uint32_t i = start, at = i << 6;
    for (;;) {
        x.c->r[2] = kRingSlots + at + 8;
        if (W(x, x.c->r[2]) != 0) { x.c->r[3] = 0; return; }
        i++;
        x.c->r[3] = i < 16; x.c->r[2] = 0;
        if (!x.c->r[3]) i = 0;
        if (i == start) return;
        at = i << 6;
    }
}
REG(RingFindUsed, true, nullptr)
/* 0882F048: 1 when any of the 16 ring slots has its word +8 set, else 0 */
static void swap_RingAnyUsed(SwapCtx &x) {
    x.c->r[3] = kRingSlots;
    for (uint32_t i = 0; i < 16; i++) {
        x.c->r[4] = i;
        if (W(x, kRingSlots + (i << 6) + 8) != 0) { x.ret(1); return; }
    }
    x.c->r[4] = 16; x.ret(0);
}
REG(RingAnyUsed, true, nullptr)
/* 08832594 (p): the first 40-byte entry (from +80, up to the end the header gives) whose word +8 is 0; its word +16
 * is cleared. 0 when there is none */
static void swap_EntryFindFree40(SwapCtx &x) {
    const uint32_t p = A(x, 0);
    x.c->r[3] = p + W(x, W(x, p + 4) + 12);
    const uint32_t end = x.c->r[3] - 40;
    x.c->r[4] = end;
    for (uint32_t e = p + 80;; e += 40) {
        x.c->r[1] = end < e;
        if (x.c->r[1]) { x.ret(0); return; }
        x.c->r[3] = W(x, e + 8);
        if (x.c->r[3] == 0) { W(x, e + 16) = 0; x.ret(e); return; }
    }
}
REG(EntryFindFree40, false, nullptr)

/* --- other --- */
/* 08827FC0 (node, .., .., mode): for mode 2, links node in front of the current handler pair and answers 8; mode 1
 * answers 8, others 0 */
static void swap_HandlerChainPush(SwapCtx &x) {
    const uint32_t node = A(x, 0), mode = A(x, 3), h = W(x, kHandlerChain);
    x.c->r[6] = h;
    if (mode == 2) {
        W(x, node) = W(x, h); x.c->r[5] = W(x, h + 4); W(x, node + 4) = x.c->r[5];
        x.c->r[3] = 0x08827F2C; W(x, h) = 0x08827F2C; W(x, h + 4) = node; x.ret(8);
    } else x.ret(mode == 1 ? 8 : 0);
}
REG(HandlerChainPush, false, nullptr)
/* 08859F20 (n): the address module entry n points at (low 28 bits, from the data area), or 0 */
static void swap_ModuleEntryAddress(SwapCtx &x) {
    const uint32_t n = A(x, 0), t = W(x, kModuleEntries);
    x.c->r[6] = t;
    if (t == 0) { x.ret(0); return; }
    x.c->r[3] = n & 0xFFFF; x.c->r[2] = W(x, t);
    x.c->r[5] = t + W(x, t + 4); x.c->r[4] = t + W(x, t + 8);
    x.c->r[1] = x.c->r[3] < x.c->r[2];
    if (!x.c->r[1]) { x.ret(0); return; }
    x.ret(x.c->r[4] + (W(x, x.c->r[5] + (x.c->r[3] << 2)) & 0x0FFFFFFF));
}
REG(ModuleEntryAddress, true, nullptr)
/* 08834160 (a): sets display mode 3 for a, with 0x88000 when the display state's bit 1 is clear */
static void swap_DisplayModeSet(SwapCtx &x) {
    const uint32_t a = A(x, 0);
    open(x, 16, 12, 8, a);
    const uint32_t flags = (W(x, go(x, tDisplayState)) & 1) ? 0 : 0x88000;
    x.c->r[2] = flags ? 0x80000 : 0;
    x.callLocal(tDisplaySet, a, 3, flags, 0x110000, 512, R(x, 9), R(x, 10), R(x, 11));
    close(x, 16, 12, 8);
}
REG(DisplayModeSet, false, nullptr)
/* 088608F4 (n): a sound random number below n (0 when n is below 2) */
static void swap_SoundRandomBelow(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12, 8, n);
    x.c->r[1] = (int32_t)n < 2;
    if (x.c->r[1]) x.c->r[2] = 0;
    else {
        const uint32_t v = go(x, fn::SoundRandomStep) & 0xFFFF;
        const int64_t prod = (int64_t)(int32_t)n * (int32_t)v;
        x.c->lo = (uint32_t)prod; x.c->hi = (uint32_t)(prod >> 32);
        x.c->r[2] = x.c->lo >> 16;
    }
    close(x, 16, 12, 8);
}
REG(SoundRandomBelow, false, nullptr)
/* 08862EDC (a, b, c, d): posts sound job 7 (with a raw callback); a stays when d is -1 or a is a real address,
 * otherwise a built-in default is used */
static void swap_SoundJobPost(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c3 = A(x, 2);
    uint32_t d = A(x, 3), p = a;
    x.c->r[2] = 0xFFFFFFFF;
    if (d != 0xFFFFFFFF) {
        x.c->r[2] = (int32_t)a < 0x08000000;
        if (x.c->r[2]) p = 0x088EEFBC;
        else d = 0;
    } else d = 0;
    x.callLocal(tJobPost, 7, p, b, d, c3, 0x08862F24, a, R(x, 11));
}
REG(SoundJobPost, false, nullptr)
/* 0885180C (a, b): takes the next queue entry, fills it in (kind 2, a, the stored value, b), counts it down and
 * passes it on */
static void swap_QueueEntryAdd(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = a; x.c->r[16] = b;
    const uint32_t q = go(x, tQueueGet);
    const uint32_t n = W(x, q);
    x.at<uint16_t>(q + 4) = 2; x.at<uint16_t>(q + 6) = (uint16_t)a;
    x.c->r[3] = H(x, q + ((n - 1) << 3) + 14);
    x.at<uint16_t>(q + 8) = (uint16_t)x.c->r[3]; x.at<uint16_t>(q + 10) = (uint16_t)b;
    x.c->r[3] = W(x, q) - 1; W(x, q) = x.c->r[3];
    const uint32_t r = go(x, tQueueNote, H(x, q + 8));
    go(x, tQueueDone, r);
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(QueueEntryAdd, false, nullptr)

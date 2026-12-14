/* BOOT swaps: a sixth set of short call chains: card record fields and checks, graphics table loads, sound
 * voices and levels, movie queue peeks and small helpers (see small.h, README.md). */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }
uint16_t H(SwapCtx &x, uint32_t address) { return x.at<uint16_t>(address); }
uint8_t B(SwapCtx &x, uint32_t address) { return x.at<uint8_t>(address); }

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

const uint32_t tCardRecord = off(0x0884B4F8), tSoundJobOwner = off(0x0885BDD4), tHeapTake = off(0x088372CC),
               tJobStart = off(0x0882EAD0), tMovieRead = off(0x08850C00), tMovieStep = off(0x0884E758),
               tSoundEntryIndex = off(0x0885BCC4), tGfxTableLoad = off(0x08820A74), tLibcHandle = off(0x0880CDD4),
               tLibcFour = off(0x088164DC), tSoundEntryStep = off(0x08860110), tMovieFlagStep = off(0x0885141C),
               tMemSet = off(0x0880E140), tHeapGive = off(0x08837404), tQueueCountA = off(0x0885022C),
               tQueueCountB = off(0x088513B4), tCardCheck = off(0x0884D9B4), tMarkIndex = off(0x088403FC),
               tStrAdd = off(0x0881106C), tGpuSend = off(0x08834A14);
const uint32_t tSoundJobRoutine = 0x08862FCC;  /* passed as a value: a raw guest address */
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- cards --- */
/* 0884B830 / 0884B874 / 0884B8B8 (card): a 9-bit field of the card's record times 10; 511 means none */
#define CARDFIELD(Name, half, none)                                                                                      \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        open(x, 16, 12);                                                                                                 \
        const uint32_t rec = go(x, tCardRecord);                                                                         \
        x.c->r[3] = (half) ? ((uint32_t)H(x, rec + 2) << 17) >> 23 : (W(x, rec) << 10) >> 23;                            \
        x.c->r[2] = x.c->r[3] != 511 ? x.c->r[3] * 10 : (uint32_t)(none);                                                \
        close(x, 16, 12);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
CARDFIELD(CardHalfFieldTimes10, true, 0)
CARDFIELD(CardFieldTimes10Or, false, 0xFFFF)
CARDFIELD(CardHalfFieldTimes10Or, true, 0xFFFF)
/* 0884B9EC (card, bit): whether flag bit is set in the card's 6-byte flag entry */
static void swap_CardHasFlag(SwapCtx &x) {
    const uint32_t bit = A(x, 1);
    open(x, 16, 12, 8, bit);
    const uint32_t index = go(x, fn::CardIndexOf);
    x.c->r[6] = index * 6;
    x.c->r[5] = W(x, W(x, kCardTopList) + 36) + x.c->r[6];
    x.c->r[4] = x.c->r[5] + ((uint32_t)((int32_t)bit >> 4) << 1);
    x.c->r[3] = H(x, x.c->r[4]);
    x.c->r[2] = (x.c->r[3] & (1u << (bit & 15))) != 0;
    close(x, 16, 12, 8);
}
REG(CardHasFlag, false, nullptr)
#define CARDTRIO(Name, a, b, c3)                                                                                         \
    static void swap_##Name(SwapCtx &x) { const uint32_t n = A(x, 0); x.ret(n == (a) || n == (b) || n == (c3)); }        \
    REG(Name, true, nullptr)
CARDTRIO(CardIsTrioA, 6703, 6428, 6339)
CARDTRIO(CardIsTrioB, 6773, 6772, 6768)
CARDTRIO(CardIsTrioC, 6098, 5898, 5714)
/* 0884DA18 (card): 0 for card 6084, else whether the card check answers 0 */
static void swap_CardCheckNot6084(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12);
    x.c->r[2] = 6084;
    if (n == 6084) x.c->r[2] = 0;
    else x.c->r[2] = go(x, tCardCheck) == 0;
    close(x, 16, 12);
}
REG(CardCheckNot6084, false, nullptr)

/* --- graphics --- */
/* 08820954..08820038 (a): loads a graphics table with fixed sizes and four fixed data addresses */
#define GFXTABLE(Name, s0, s1, s2, s3, a1, a2, a3, a4, a6)                                                               \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        open(x, 32, 28);                                                                                                 \
        const uint32_t sp = x.c->r[29];                                                                                  \
        W(x, sp) = (s0); W(x, sp + 4) = (s1); W(x, sp + 8) = (s2); W(x, sp + 12) = (s3); x.c->r[2] = (s3);               \
        x.callLocal(tGfxTableLoad, A(x, 0), (a1), (a2), (a3), (a4), 2, (a6), 16);                                        \
        close(x, 32, 28);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
GFXTABLE(GfxTableLoadA, 0x088EB3D0, 16, 0x088EB4D0, 8, 0x001F0000, 0x001E0000, 256, 0x088EB2B0, 0x088EB2D0)
GFXTABLE(GfxTableLoadB, 0x088EB670, 16, 0x088EB770, 8, 0x001F0000, 0x001E0000, 256, 0x088EB550, 0x088EB570)
GFXTABLE(GfxTableLoadC, 0x088EB910, 16, 0x088EBA10, 8, 0x001F0000, 0x001E0000, 256, 0x088EB7F0, 0x088EB810)
GFXTABLE(GfxTableLoadD, 0x088EA390, 16, 0x088EA490, 4, 0x001F8000, 0x001F0000, 128, 0x088EA270, 0x088EA290)
GFXTABLE(GfxTableLoadE, 0x088EA5F0, 64, 0x088EA9F0, 8, 0x001F0000, 0x001E0000, 256, 0x088EA4D0, 0x088EA4F0)
/* 0883A93C (a, v): sends one GPU command word (kind 0x5E with value v) */
static void swap_GpuCommandOne(SwapCtx &x) {
    const uint32_t a = A(x, 0), v = A(x, 1);
    open(x, 32, 12);
    const uint32_t word = x.c->r[29] + 28;
    for (int i = 0; i < 4; i++) x.at<uint8_t>(word + i) = 0;
    x.c->r[3] = word + 4;
    x.c->r[2] = v | 0x5E000000; W(x, word) = x.c->r[2];
    go(x, tGpuSend, a, word, 1);
    close(x, 32, 12);
}
REG(GpuCommandOne, false, nullptr)
/* 0884B140 (text, n): adds the mark for n (a letter from the mark table) and a fixed ending to text */
static void swap_TextAddMark(SwapCtx &x) {
    const uint32_t text = A(x, 0);
    open(x, 32, 12, 8, text);
    const uint32_t i = go(x, tMarkIndex);
    x.c->r[3] = i << 3;
    x.c->r[2] = (uint32_t)(int32_t)(int8_t)B(x, kMarkTable + x.c->r[3]) - 32;
    const uint32_t mark = x.c->r[29] + 28;
    x.at<uint8_t>(mark) = (uint8_t)x.c->r[2]; x.at<uint8_t>(mark + 1) = 0;
    go(x, tStrAdd, text, mark);
    go(x, tStrAdd, text, 0x088ED730);
    close(x, 32, 12, 8);
}
REG(TextAddMark, false, nullptr)

/* --- sound --- */
/* 08862F70: takes 64 bytes from the sound heap and starts sound job 7 with it */
static void swap_SoundJobStart(SwapCtx &x) {
    open(x, 16, 12, 8, R(x, 16));
    const uint32_t owner = go(x, tSoundJobOwner);
    x.c->r[16] = owner;
    const uint32_t mem = go(x, tHeapTake, W(x, kSoundHeap), 64);
    x.callLocal(tJobStart, 7, 0x088EEFBC, mem, owner, 0, tSoundJobRoutine, mem, R(x, 11));
    close(x, 16, 12, 8);
}
REG(SoundJobStart, false, nullptr)
/* 0885BD30 / 0885BE3C: the current sound entry's word (16 bytes each) or halfword; 0 / -1 when there is none */
static void swap_SoundEntryWordAt(SwapCtx &x) {
    open(x, 16, 12);
    const uint32_t i = go(x, tSoundEntryIndex);
    if ((int32_t)i >= 0) {
        x.c->r[4] = W(x, 0x08C2414C); x.c->r[3] = i << 4;
        x.c->r[2] = W(x, W(x, x.c->r[4] + 24) + x.c->r[3]);
    } else x.c->r[2] = 0;
    close(x, 16, 12);
}
REG(SoundEntryWordAt, false, nullptr)
static void swap_SoundEntryHalfAt(SwapCtx &x) {
    open(x, 16, 12);
    const uint32_t i = go(x, tSoundEntryIndex);
    if ((int32_t)i >= 0) {
        x.c->r[4] = W(x, 0x08C2414C); x.c->r[3] = i << 1;
        x.c->r[2] = H(x, W(x, x.c->r[4] + 32) + x.c->r[3]);
    } else x.c->r[2] = 0xFFFFFFFF;
    close(x, 16, 12);
}
REG(SoundEntryHalfAt, false, nullptr)
/* 0885EF38 (level, b): sets the sound level (level * 0x8103 >> 8) and answers twice the old level */
static void swap_SoundLevelSet(SwapCtx &x) {
    const uint32_t level = A(x, 0), b = A(x, 1);
    const uint32_t old = (uint32_t)(int32_t)x.at<int16_t>(kSoundLevel);
    open(x, 16, 12, 8, old << 1);
    x.c->r[3] = old; x.c->r[6] = b;
    const int64_t p = (int64_t)(int32_t)level * 0x8103;
    x.c->lo = (uint32_t)p; x.c->hi = (uint32_t)(p >> 32);
    x.c->r[2] = x.c->lo >> 8;
    go(x, tSoundEntryStep, kSoundLevel, (uint32_t)(int32_t)(int16_t)x.c->r[2], b);
    x.c->r[2] = x.c->r[16];
    close(x, 16, 12, 8);
}
REG(SoundLevelSet, false, nullptr)
/* 0885BBE4 (voice): clears the voice's 16 words and its 16 KB buffer */
static void swap_SoundVoiceClear(SwapCtx &x) {
    const uint32_t k = (uint32_t)(int32_t)(int8_t)B(x, A(x, 0) + 48) - 28;
    const uint32_t rec = kSoundVoices + (k << 6);
    for (uint32_t i = 0; i < 16; i++) { x.at<uint16_t>(rec + i * 4 + 2) = 0; x.at<uint16_t>(rec + i * 4) = 0; }
    x.c->r[2] = kSoundVoiceBuffers; x.c->r[3] = (k * 3) << 13;
    x.callLocal(tMemSet, kSoundVoiceBuffers + x.c->r[3], 0, 16384, R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
}
REG(SoundVoiceClear, false, nullptr)

/* --- movie --- */
/* 0884E83C (obj): reads the movie byte; when it is 255, runs step 3; answers 0 */
static void swap_MovieCheckByte255(SwapCtx &x) {
    const uint32_t obj = A(x, 0);
    open(x, 32, 12, 8, obj);
    go(x, tMovieRead, W(x, obj + 12), x.c->r[29] + 28);
    x.c->r[3] = B(x, x.c->r[29] + 28); x.c->r[2] = 255;
    if (x.c->r[3] == 255) go(x, tMovieStep, obj, 3);
    x.c->r[2] = 0;
    close(x, 32, 12, 8);
}
REG(MovieCheckByte255, false, nullptr)
/* 088513CC (obj): reads the movie word; when bit 3 is set, runs the flag step with 255 and answers 1, else 0 */
static void swap_MovieCheckFlag8(SwapCtx &x) {
    const uint32_t obj = A(x, 0);
    open(x, 32, 12, 8, obj);
    go(x, tMovieRead, W(x, obj + 36), x.c->r[29] + 28);
    x.c->r[3] = W(x, x.c->r[29] + 28) & 8; x.c->r[2] = 8;
    if (x.c->r[3] != 8) x.c->r[2] = 0;
    else { go(x, tMovieFlagStep, obj, 255); x.c->r[2] = 1; }
    close(x, 32, 12, 8);
}
REG(MovieCheckFlag8, false, nullptr)
/* 0885011C / 088512C4 (queue, out): the word at the queue's index when it holds any, else 0 */
#define QUEUEPEEK(Name, count, list, index)                                                                              \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t q = A(x, 0), out = A(x, 1);                                                                       \
        x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];                         \
        W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[16] = out; x.c->r[17] = q;                                             \
        const uint32_t n = go(x, count);                                                                                 \
        if ((int32_t)n <= 0) W(x, out) = 0;                                                                              \
        else {                                                                                                           \
            x.c->r[4] = W(x, q + (index)) << 2; x.c->r[3] = W(x, W(x, q + (list)) + x.c->r[4]); W(x, out) = x.c->r[3];   \
        }                                                                                                                \
        x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);         \
        x.c->r[29] += 16;                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
QUEUEPEEK(MovieQueuePeekA, tQueueCountA, 4, 12)
QUEUEPEEK(MovieQueuePeekB, tQueueCountB, 8, 16)

/* --- memory and C library --- */
/* 0883560C (n): takes n bytes from the simple allocator; answers the old used count, or 0 when it is full */
static void swap_BumpAlloc(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    x.c->r[5] = W(x, kBumpArea + 4) + n; x.c->r[3] = W(x, kBumpArea);
    x.c->r[2] = x.c->r[3] + W(x, kBumpArea + 8); x.c->r[6] = kBumpArea;
    x.c->r[1] = x.c->r[2] < x.c->r[5];
    if (x.c->r[1]) { x.c->r[2] = 0; return; }
    x.c->r[2] = W(x, kBumpArea + 4); x.c->r[3] = x.c->r[2] + n; W(x, kBumpArea + 4) = x.c->r[3];
}
REG(BumpAlloc, false, [](SwapCtx &, Regions &out) { out.push_back({kBumpArea + 4, 4}); })
/* 08841E5C (slot, heap): gives the slot's memory back to the heap and empties the slot */
static void swap_HeapFreeSlot(SwapCtx &x) {
    const uint32_t slot = A(x, 0), heap = A(x, 1);
    open(x, 16, 12, 8, slot);
    x.c->r[3] = W(x, slot);
    if (x.c->r[3] != 0) { go(x, tHeapGive, heap, x.c->r[3]); W(x, slot) = 0; }
    close(x, 16, 12, 8);
}
REG(HeapFreeSlot, false, nullptr)
/* 08841664 (table, i): entry i of an offset table (count, offsets list, data start), or 0 */
static void swap_TableEntryAt(SwapCtx &x) {
    const uint32_t t = A(x, 0), i = A(x, 1);
    if (t == 0) { x.ret(0); return; }
    x.c->r[2] = W(x, t); x.c->r[6] = t + W(x, t + 4); x.c->r[3] = t + W(x, t + 8);
    x.c->r[1] = i < x.c->r[2];
    if (!x.c->r[1]) { x.ret(0); return; }
    x.ret(x.c->r[3] + W(x, x.c->r[6] + (i << 2)));
}
REG(TableEntryAt, true, nullptr)
/* 08816634 (a, b, c, d): four-value C library wrapper (the first value's handle, then all four) */
static void swap_LibcPassFour(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c3 = A(x, 2), d = A(x, 3);
    x.c->r[29] -= 32; W(x, x.c->r[29] + 16) = x.c->r[31]; W(x, x.c->r[29] + 12) = x.c->r[19];
    W(x, x.c->r[29] + 8) = x.c->r[18]; W(x, x.c->r[29] + 4) = x.c->r[17]; W(x, x.c->r[29]) = x.c->r[16];
    x.c->r[19] = d; x.c->r[18] = c3; x.c->r[17] = b; x.c->r[16] = a;
    const uint32_t h = go(x, tLibcHandle, a);
    x.callLocal(tLibcFour, h, a, b, c3, d, R(x, 9), R(x, 10), R(x, 11));
    x.c->r[31] = W(x, x.c->r[29] + 16); x.c->r[19] = W(x, x.c->r[29] + 12); x.c->r[18] = W(x, x.c->r[29] + 8);
    x.c->r[17] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 32;
}
REG(LibcPassFour, false, nullptr)
/* 0882C194 (a, b): sets the two C library routine slots, or the built-in pair when a is 0 */
static void swap_LibcHooksSet(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1);
    x.c->r[3] = 0x088F0000;
    if (a != 0) { W(x, kLibcHooks) = a; W(x, kLibcHooks + 4) = b; return; }
    W(x, kLibcHooks) = 0x0882C0BC; x.c->r[4] = 0x0882C0C8; W(x, kLibcHooks + 4) = 0x0882C0C8;
}
REG(LibcHooksSet, false, [](SwapCtx &, Regions &out) { out.push_back({kLibcHooks, 8}); })

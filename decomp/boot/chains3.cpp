/* BOOT swaps: a third set of short call chains: save item marks, save settings bits, card text and table entries,
 * sound slots and cues, small checks and a graphics command write (see small.h, README.md). */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }
uint8_t B(SwapCtx &x, uint32_t address) { return x.at<uint8_t>(address); }
uint16_t H(SwapCtx &x, uint32_t address) { return x.at<uint16_t>(address); }

/* The game's stack frame (size bytes): the return address at raSlot and, when keepSlot >= 0, r16 at keepSlot with
 * keep loaded into r16. close() undoes it. */
void open(SwapCtx &x, uint32_t size, uint32_t raSlot, int keepSlot = -1, uint32_t keep = 0) {
    x.c->r[29] -= size; W(x, x.c->r[29] + raSlot) = x.c->r[31];
    if (keepSlot >= 0) { W(x, x.c->r[29] + keepSlot) = x.c->r[16]; x.c->r[16] = keep; }
}
void close(SwapCtx &x, uint32_t size, uint32_t raSlot, int keepSlot = -1) {
    x.c->r[31] = W(x, x.c->r[29] + raSlot);
    if (keepSlot >= 0) x.c->r[16] = W(x, x.c->r[29] + keepSlot);
    x.c->r[29] += size;
}
/* calls target with r4..r6 set (the rest as they are); answers its r2 */
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1, uint32_t a2) {
    x.callLocal(target, a0, a1, a2, R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    return x.c->r[2];
}
uint32_t go(SwapCtx &x, uint32_t target) { return go(x, target, R(x, 4), R(x, 5), R(x, 6)); }
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0) { return go(x, target, a0, R(x, 5), R(x, 6)); }
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1) { return go(x, target, a0, a1, R(x, 6)); }

const uint32_t kSaveItem = off(0x0883DE3C), kSaveEntry = off(0x0883EEA4), kMemCopy = off(0x0880DD1C),
               kMovieStatus = off(0x08850C00), kTextCompare = off(0x08811218), kMovieStop = off(0x0884EA00),
               kSearch = off(0x0880A694), kSoundStart = off(0x0885F988),
               kSoundCueApply = off(0x0885F084), kCardIndex = off(0x0884B43C), kCardText = off(0x0884B648),
               kLibcFlush = off(0x0880C040), kEffectStepA = off(0x088364F4), kEffectStepB = off(0x08835F00);
/* a routine handed to the search as a value, so it stays the game address (not off()) */
const uint32_t kModuleCompare = 0x088572BC;
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- save items (found by their 16-bit number through 0883DE3C) --- */
/* sets bits in the item's first byte (clear, then set); nothing when there is no item */
#define ITEMMARK(Name, clear, set)                                                                                       \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        open(x, 16, 12);                                                                                                 \
        const uint32_t p = go(x, kSaveItem, A(x, 0) & 0xFFFF);                                                           \
        if (p != 0) {                                                                                                    \
            x.c->r[5] = B(x, p); x.c->r[4] = (set); x.c->r[3] = (x.c->r[5] & ~(uint32_t)(clear)) | (set);                \
            x.at<uint8_t>(p) = (uint8_t)x.c->r[3];                                                                       \
        }                                                                                                                \
        close(x, 16, 12);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
ITEMMARK(SaveItemMark2, 0x6, 0x4)
ITEMMARK(SaveItemMarkTop, 0x80, 0x80)
ITEMMARK(SaveItemMarkLow, 0x1, 0x1)
ITEMMARK(SaveItemMark3, 0x8, 0x8)
/* 0883E088 (n): whether bits 1-2 of the item's first byte are exactly 1; 0 when there is no item */
static void swap_SaveItemBits12IsOne(SwapCtx &x) {
    open(x, 16, 12);
    const uint32_t p = go(x, kSaveItem, A(x, 0) & 0xFFFF);
    x.c->r[2] = p == 0 ? 0 : ((B(x, p) >> 1) & 3) == 1;
    close(x, 16, 12);
}
REG(SaveItemBits12IsOne, false, nullptr)
/* 0883EEF8 (n, v): stores byte v in save entry n, when it exists */
static void swap_SaveEntrySetByte(SwapCtx &x) {
    const uint32_t n = A(x, 0), v = A(x, 1);
    open(x, 16, 12, 8, v);
    const uint32_t p = go(x, kSaveEntry, n, v);
    if (p != 0) x.at<uint8_t>(p) = (uint8_t)v;
    close(x, 16, 12, 8);
}
REG(SaveEntrySetByte, false, nullptr)

/* --- save settings bits (the settings block from SaveConfig) --- */
#define CONFIGSET(Name, where, mask, shift)                                                                                 \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t v = A(x, 0);                                                                                      \
        open(x, 16, 12, 8, v);                                                                                           \
        const uint32_t p = go(x, fn::SaveConfig, v) + (where);                                                              \
        x.c->r[4] = (v & (mask)) << (shift); x.c->r[5] = B(x, p);                                                        \
        x.c->r[3] = (x.c->r[5] & ~((uint32_t)(mask) << (shift))) | x.c->r[4]; x.at<uint8_t>(p) = (uint8_t)x.c->r[3];     \
        close(x, 16, 12, 8);                                                                                             \
    }                                                                                                                    \
    REG(Name, false, nullptr)
CONFIGSET(SaveConfigLow3Set, 1, 0x7, 0)
CONFIGSET(SaveConfigTop2Set, 0, 0x3, 6)
/* 0883F238 (at, v): stores the low 4 bits of v in settings byte at + 3 */
static void swap_SaveConfigNibbleSet(SwapCtx &x) {
    const uint32_t at = A(x, 0), v = A(x, 1);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = at; x.c->r[16] = v;
    const uint32_t config = go(x, fn::SaveConfig, at, v);
    x.c->r[4] = v & 0xF; x.c->r[3] = at + config; x.at<uint8_t>(x.c->r[3] + 3) = (uint8_t)x.c->r[4];
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(SaveConfigNibbleSet, false, nullptr)

/* --- cards --- */
/* 0884B46C / 0884B4B8 (card): from the card list block, base (+4 or +20) plus the card's word (+0 or +4) in the
 * 8-byte entry table at +12 */
#define CARDTOP(Name, baseAt, wordAt)                                                                                    \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t list = W(x, kCardTopList);                                                                        \
        open(x, 16, 12, 8, list);                                                                                        \
        x.c->r[2] = 0x088F0000;                                                                                          \
        const uint32_t i = go(x, kCardIndex, A(x, 0));                                                                   \
        x.c->r[4] = i << 3; x.c->r[3] = W(x, list + (baseAt));                                                           \
        x.c->r[2] = x.c->r[3] + W(x, W(x, list + 12) + x.c->r[4] + (wordAt));                                            \
        close(x, 16, 12, 8);                                                                                             \
    }                                                                                                                    \
    REG(Name, false, nullptr)
CARDTOP(CardTopEntryA, 4, 0)
CARDTOP(CardTopEntryB, 20, 4)
/* card texts: text number + 500/550/530/570 from 0884B648, or the empty text for card 0 */
#define CARDTEXT(Name, add)                                                                                              \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t card = A(x, 0);                                                                                   \
        open(x, 16, 12);                                                                                                 \
        if (card == 0) x.c->r[2] = kCardEmptyText;                                                                       \
        else go(x, kCardText, card + (add));                                                                             \
        close(x, 16, 12);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
CARDTEXT(CardText500, 500)
CARDTEXT(CardText550, 550)
CARDTEXT(CardText530, 530)
CARDTEXT(CardText570, 570)
/* 088499D4 (card state, v): low 4 bits of byte 211 = v, sets bit 1 of byte 232 and byte 233 = 4 */
static void swap_CardStateBytesSet(SwapCtx &x) {
    const uint32_t s = A(x, 0), v = A(x, 1);
    x.c->r[7] = B(x, s + 211); x.c->r[3] = (x.c->r[7] & 0xF0) | (v & 0xF); x.at<uint8_t>(s + 211) = (uint8_t)x.c->r[3];
    x.c->r[7] = B(x, s + 232); x.c->r[6] = 2; x.c->r[5] = (x.c->r[7] & ~2u) | 2; x.c->r[3] = 4;
    x.at<uint8_t>(s + 232) = (uint8_t)x.c->r[5]; x.at<uint8_t>(s + 233) = 4;
}
REG(CardStateBytesSet, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0) + 208, 28}); })

/* --- sound --- */
/* 0885C008: clears the 16 sound slots (word +4, halfword +8, byte +10 of each) */
static void swap_SoundSlotsClear(SwapCtx &x) {
    for (uint32_t i = 0; i < 16; i++) {
        const uint32_t s = kSoundSlots + i * 16;
        W(x, s + 4) = 0; x.at<uint16_t>(s + 8) = 0; x.at<uint8_t>(s + 10) = 0;
    }
    x.c->r[4] = 16; x.c->r[5] = kSoundSlots + 256; x.c->r[3] = 0;
}
REG(SoundSlotsClear, false, [](SwapCtx &, Regions &out) { out.push_back({kSoundSlots, 256}); })
/* 08862F24 (sound, count): starts the sound when count is above 0; answers whether it did */
static void swap_SoundStartIfPositive(SwapCtx &x) {
    const uint32_t s = A(x, 0), n = A(x, 1);
    open(x, 16, 12);
    if ((int32_t)n > 0) { go(x, kSoundStart, s, 0); x.c->r[2] = 1; }
    else x.c->r[2] = 0;
    close(x, 16, 12);
}
REG(SoundStartIfPositive, false, nullptr)
/* 08863720 (channel): word 20 of the channel's 128-byte record, or 0 when the channel is not in use */
static void swap_SoundChannelField20(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    x.c->r[3] = kSoundChannels;
    x.ret(W(x, kSoundChannels + n * 4) == 0 ? 0 : W(x, kSoundChannels + n * 128 + 20));
}
REG(SoundChannelField20, true, nullptr)
/* 0885F0CC (a, b): when the sound system is idle, stores the two cue bytes and applies them; answers 1 when busy */
static void swap_SoundCueSetPair(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1);
    open(x, 16, 12);
    if (H(x, kSoundBusy) != 0) x.c->r[2] = 1;
    else {
        x.at<uint8_t>(kSoundCuePair + 1) = (uint8_t)a; x.at<uint8_t>(kSoundCuePair) = (uint8_t)b;
        x.c->r[2] = 0x08C20000;
        go(x, kSoundCueApply, a, b);
    }
    close(x, 16, 12);
}
REG(SoundCueSetPair, false, nullptr)
/* 0885F1D8 (object): a key made of byte 48 and halfword 28 with the top marker 0x20000000; 0 for no object */
static void swap_SoundObjectKey(SwapCtx &x) {
    const uint32_t p = A(x, 0);
    if (p == 0) { x.ret(0); return; }
    x.c->r[5] = (uint32_t)(int32_t)x.at<int8_t>(p + 48); x.c->r[3] = H(x, p + 28);
    x.c->r[4] = x.c->r[5] << 16; x.c->r[3] |= x.c->r[4];
    x.ret(x.c->r[3] | 0x20000000);
}
REG(SoundObjectKey, true, nullptr)

/* --- movie and modules --- */
/* 0884F944 (movie): 1 when status bit 8 is on, else -1 */
static void swap_MovieStatusIs8(SwapCtx &x) {
    const uint32_t m = A(x, 0);
    open(x, 32, 12);
    go(x, kMovieStatus, m, x.c->r[29] + 28);
    x.c->r[3] = W(x, x.c->r[29] + 28) & 8;
    x.c->r[2] = x.c->r[3] == 8 ? 1 : 0xFFFFFFFF;
    close(x, 32, 12);
}
REG(MovieStatusIs8, false, nullptr)
/* 088506EC (movie): stops the movie when the name at +4 matches the fixed name; answers 0 */
static void swap_MovieNameCheck(SwapCtx &x) {
    const uint32_t m = A(x, 0);
    open(x, 16, 12);
    if (go(x, kTextCompare, m + 4, kMovieNameText) == 0) go(x, kMovieStop);
    x.c->r[2] = 0;
    close(x, 16, 12);
}
REG(MovieNameCheck, false, nullptr)
/* 08857228 (key): searches the module table (76-byte records) for key */
static void swap_ModuleTableFind(SwapCtx &x) {
    const uint32_t key = A(x, 0);
    open(x, 32, 12);
    W(x, x.c->r[29] + 28) = key;
    x.c->r[2] = 0x08BF0000;
    x.callLocal(kSearch, x.c->r[29] + 28, kModuleRecords, W(x, kModuleTableCount), 76, kModuleCompare, R(x, 9), R(x, 10),
                R(x, 11));
    close(x, 32, 12);
}
REG(ModuleTableFind, false, nullptr)
/* 0885746C: when the fade's current step is below its target, sets the step to target + 1 */
static void swap_FadeStepBump(SwapCtx &x) {
    x.c->r[4] = H(x, kFadeTarget + 2); x.c->r[3] = H(x, kFadeTarget);
    x.c->r[1] = (int32_t)x.c->r[3] < (int32_t)x.c->r[4];
    if (x.c->r[1]) { x.c->r[4] += 1; x.c->r[3] = 0x08BF0000; x.at<uint16_t>(kFadeTarget) = (uint16_t)x.c->r[4]; }
}
REG(FadeStepBump, false, [](SwapCtx &, Regions &out) { out.push_back({kFadeTarget, 4}); })

/* --- other --- */
/* 08838C4C (a, b): stores pad repeat byte a (when not negative) and b (when above 0) */
static void swap_PadRepeatSet(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1);
    if ((int32_t)a >= 0) { x.c->r[3] = 0x08900000; x.at<uint8_t>(kPadRepeat + 1) = (uint8_t)a; }
    if ((int32_t)b > 0) { x.c->r[3] = 0x08900000; x.at<uint8_t>(kPadRepeat) = (uint8_t)b; }
}
REG(PadRepeatSet, false, [](SwapCtx &, Regions &out) { out.push_back({kPadRepeat, 2}); })
/* 0886C2A4 (from): copies 256 bytes into this console's own network record and marks it changed */
static void swap_NetLocalCopy(SwapCtx &x) {
    const uint32_t from = A(x, 0);
    open(x, 16, 12, 8, from);
    go(x, kMemCopy, go(x, fn::NetLocalRecord, from), from, 256);
    x.c->r[4] = 1; x.c->r[3] = 0x08E40000; W(x, kNetLocalChanged) = 1;
    close(x, 16, 12, 8);
}
REG(NetLocalCopy, false, nullptr)
/* 08869364: when bit 0 of the control word is on, clears it and answers the second word; else 0 */
static void swap_NetControlTake(SwapCtx &x) {
    x.c->r[3] = W(x, kNetControlA);
    if ((x.c->r[3] & 1) == 0) { x.ret(0); return; }
    x.c->r[3] &= ~1u; W(x, kNetControlA) = x.c->r[3];
    x.ret(W(x, kNetControlA + 4));
}
REG(NetControlTake, false, [](SwapCtx &, Regions &out) { out.push_back({kNetControlA, 8}); })
/* 0886A73C (n): 1 when n is 1 or 2 */
static void swap_IsOneOrTwo(SwapCtx &x) { const uint32_t n = A(x, 0); x.ret(n == 1 || n == 2); }
REG(IsOneOrTwo, true, nullptr)
/* 0881B428 (to, from): the 4D vector with every sign flipped; answers to */
static void swap_Vec4Negate(SwapCtx &x) {
    const uint32_t to = A(x, 0), from = A(x, 1);
    x.c->r[6] = W(x, from); x.c->r[12] = W(x, from + 8); x.c->r[3] = W(x, from + 12); const uint32_t y = W(x, from + 4);
    x.c->r[7] = 0x80000000; x.c->r[10] = y ^ x.c->r[7]; x.c->r[5] = x.c->r[3] ^ x.c->r[7];
    x.c->r[11] = x.c->r[6] ^ x.c->r[7]; x.c->r[9] = x.c->r[12] ^ x.c->r[7]; x.c->r[2] = to;
    W(x, to) = x.c->r[11]; W(x, to + 4) = x.c->r[10]; W(x, to + 8) = x.c->r[9]; W(x, to + 12) = x.c->r[5];
}
REG(Vec4Negate, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 16}); })
/* 08810904 (file): flushes the file when both its flags 1 and 8 are on; answers the flush result or 0 */
static void swap_LibcFlushIfWriting(SwapCtx &x) {
    const uint32_t f = A(x, 0);
    open(x, 16, 0);
    x.c->r[2] = 9; x.c->r[3] = H(x, f + 12) & 9; x.c->r[5] = 0;
    if (x.c->r[3] == 9) x.c->r[5] = go(x, kLibcFlush, f);
    x.c->r[2] = x.c->r[5];
    close(x, 16, 0);
}
REG(LibcFlushIfWriting, false, nullptr)
/* 0881F94C (data): 1 when the data starts with the gzip mark 1F 8B */
static void swap_IsGzipHeader(SwapCtx &x) {
    const uint32_t p = A(x, 0);
    x.c->r[6] = 31; x.c->r[5] = 0;
    if (B(x, p) == 0x1F) { x.c->r[6] = B(x, p + 1); x.c->r[4] = 139; x.c->r[5] = x.c->r[6] == 139; }
    x.ret(x.c->r[5]);
}
REG(IsGzipHeader, true, nullptr)
/* 08823430 (.., .., .., kind): for kind 5 runs two effect steps and answers 2; else 0 */
static void swap_EffectStepIfFive(SwapCtx &x) {
    const uint32_t kind = A(x, 3);
    open(x, 16, 12);
    x.c->r[2] = 5;
    if (kind == 5) { go(x, kEffectStepA); go(x, kEffectStepB); x.c->r[2] = 2; }
    else x.c->r[2] = 0;
    close(x, 16, 12);
}
REG(EffectStepIfFive, false, nullptr)
/* 08837290 (block): clears its first word; when its back-offset (bits 2-7 of byte 4) is below 17, frees the
 * block start; answers 1 */
static void swap_AllocFreeSmall(SwapCtx &x) {
    const uint32_t b = A(x, 0);
    open(x, 16, 12);
    W(x, b) = 0;
    const uint32_t k = (B(x, b + 4) >> 2) & 0x3F;
    x.c->r[2] = k; x.c->r[1] = (int32_t)k < 17;
    if (x.c->r[1]) go(x, fn::LibcPassOneB, b - k);
    x.c->r[2] = 1;
    close(x, 16, 12);
}
REG(AllocFreeSmall, false, nullptr)
/* 08839EC0 (address): writes a graphics jump (two command words) at the waiting slot and clears the slot */
static void swap_GpuJumpWrite(SwapCtx &x) {
    const uint32_t a = A(x, 0);
    x.c->r[6] = W(x, kGpuJumpSlot);
    x.c->r[5] = a & 0xFFFFFF; x.c->r[3] = 0x09000000 | x.c->r[5];
    W(x, x.c->r[6]) = 0x10000000 | (((a >> 24) & 0xF) << 16); W(x, x.c->r[6] + 4) = x.c->r[3];
    x.c->r[3] = 0x08900000; W(x, kGpuJumpSlot) = 0;
    x.ret(a);
}
REG(GpuJumpWrite, false, nullptr)
/* 088486EC (.., v): lowers the font's low-water word (+0x50C10) to v (stores v unless the word is already below it) */
static void swap_FontLowerTo(SwapCtx &x) {
    const uint32_t v = A(x, 1);
    x.c->r[4] = W(x, kFont); x.c->r[3] = W(x, x.c->r[4] + 0x50C10); x.c->r[1] = x.c->r[3] < v;
    if (!x.c->r[1]) { x.c->r[3] = x.c->r[4] + 0x50000; W(x, x.c->r[4] + 0x50C10) = v; }
}
REG(FontLowerTo, false, nullptr)

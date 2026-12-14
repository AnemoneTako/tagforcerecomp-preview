/* BOOT swaps: short call chains: lookups that ask another function for a record and read one field of it (card tables,
 * save data entries, sound cues), setters for the network record and the sound heap, and a few small leaf steps
 * (see small.h, README.md). */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }
uint8_t B(SwapCtx &x, uint32_t address) { return x.at<uint8_t>(address); }

/* The game's stack frame (size bytes): the return address at raSlot and, when keepSlot >= 0, r16 at keepSlot with
 * keep loaded into r16 (the value the game holds across its calls). close() undoes it. */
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
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0) { return go(x, target, a0, R(x, 5), R(x, 6)); }

const uint32_t kCardIndex = off(0x0884B43C), kSaveEntry = off(0x0883EEA4), kSaveItem = off(0x0883DE3C),
               kSoundCue = off(0x0885BE7C), kMemCopy = off(0x0880DD1C), kSoundHeapCall = off(0x0885F8D8),
               kMovieQueueStep = off(0x0885039C), kNetStart = off(0x088331F8), kModuleColour = off(0x088573A0),
               kTextBoxA = off(0x08841A3C), kTextBoxB = off(0x0884185C), kModuleOpen = off(0x088392D4),
               kModuleB = off(0x0883AE84), kModuleC = off(0x0883A9E4), kTextureA = off(0x0882AB10),
               kTextureB = off(0x0882B20C);
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- leaf steps --- */
/* 08844770 (out a, out b): reads the two font settings bytes (+0x50C2A, +0x50C2B) */
static void swap_FontGetBytePair(SwapCtx &x) {
    const uint32_t outA = A(x, 0), outB = A(x, 1), font = W(x, kFont);
    x.c->r[7] = font; x.c->r[6] = B(x, font + 0x50C2A); x.at<uint8_t>(outA) = (uint8_t)x.c->r[6];
    x.c->r[3] = B(x, font + 0x50C2B); x.at<uint8_t>(outB) = (uint8_t)x.c->r[3];
}
REG(FontGetBytePair, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 1}); out.push_back({x.arg(1), 1}); })
/* 08856D68 / 08856D84 (where, value): stores value when it is >= 0 (or > 0); answers 1, otherwise -1 */
static void swap_StoreIfNotNegative(SwapCtx &x) {
    const uint32_t where = A(x, 0), value = A(x, 1);
    if ((int32_t)value >= 0) { W(x, where) = value; x.ret(1); } else x.ret(0xFFFFFFFF);
}
REG(StoreIfNotNegative, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 4}); })
static void swap_StoreIfPositive(SwapCtx &x) {
    const uint32_t where = A(x, 0), value = A(x, 1);
    if ((int32_t)value > 0) { W(x, where) = value; x.ret(1); } else x.ret(0xFFFFFFFF);
}
REG(StoreIfPositive, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 4}); })
/* 0881AD18 (to, from): the 3D vector with every sign flipped; answers to */
static void swap_Vec3Negate(SwapCtx &x) {
    const uint32_t to = A(x, 0), from = A(x, 1);
    x.c->r[6] = 0x80000000; x.c->r[2] = to;
    x.c->r[10] = W(x, from); x.c->r[3] = x.c->r[10] ^ 0x80000000; W(x, to) = x.c->r[3];
    x.c->r[9] = W(x, from + 4); x.c->r[7] = x.c->r[9] ^ 0x80000000; W(x, to + 4) = x.c->r[7];
    x.c->r[8] = W(x, from + 8); x.c->r[3] = x.c->r[8] ^ 0x80000000; W(x, to + 8) = x.c->r[3];
}
REG(Vec3Negate, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 12}); })
/* 088391F4 (at): zeroes words from at up to the next 64-byte boundary; answers that boundary */
static void swap_ZeroToBlockEnd(SwapCtx &x) {
    uint32_t at = A(x, 0);
    while ((at & 0x3F) != 0) { W(x, at) = 0; at += 4; }
    x.c->r[4] = at; x.ret(at);
}
REG(ZeroToBlockEnd, false, [](SwapCtx &x, Regions &out) {
    const uint32_t at = x.arg(0); if (at & 0x3F) out.push_back({at, 64 - (at & 0x3F)}); })
/* 0884A5A4 (n): halfword n of the card group table, 0 when n is 352 or more */
static void swap_CardTableHalf(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    x.c->r[1] = (int32_t)n < 352;
    if (!x.c->r[1]) { x.ret(0); return; }
    x.c->r[3] = n << 1; x.ret(x.at<uint16_t>(kCardHalfTable + (n << 1)));
}
REG(CardTableHalf, true, nullptr)
/* 0885C238 (table, base): with a base, the word at base + table's halfword (+10) + 4; without, the table's first word */
static void swap_SoundTableWord(SwapCtx &x) {
    const uint32_t table = A(x, 0), base = A(x, 1);
    if (base != 0) x.ret(W(x, base + x.at<uint16_t>(table + 10) + 4));
    else x.ret(W(x, table));
}
REG(SoundTableWord, true, nullptr)

/* --- one field of a record that another function finds (null-checked) --- */
#define FIELD(Name, finder, mask16, onNull, read)                                                                        \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        open(x, 16, 12);                                                                                                 \
        const uint32_t p = mask16 ? go(x, finder, A(x, 0) & 0xFFFF) : go(x, finder, A(x, 0));                            \
        x.c->r[2] = p == 0 ? (uint32_t)(onNull) : (read);                                                                \
        close(x, 16, 12);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
FIELD(SaveEntryByte0, kSaveEntry, false, 0, B(x, p))
FIELD(SaveEntryName, kSaveEntry, false, 0, p + 2)
FIELD(SaveEntryByte1Low, kSaveEntry, false, 0, B(x, p + 1) & 3)
FIELD(SaveItemByte1, kSaveItem, true, 0, B(x, p + 1) & 0x7F)
FIELD(SaveItemBit0, kSaveItem, true, 0, B(x, p) & 1)
FIELD(SaveItemByte2, kSaveItem, true, 3, B(x, p + 2) & 3)
FIELD(SoundCueByte0, kSoundCue, false, 0, (uint32_t)(int32_t)x.at<int8_t>(p))
FIELD(SoundCueByte2, kSoundCue, false, 0xFFFFFFFF, B(x, p + 2))
FIELD(SoundCueByte7, kSoundCue, false, 0xFFFFFFFF, B(x, p + 7))

/* 0883F300: bit 3 of the first settings byte */
static void swap_SaveConfigBit3(SwapCtx &x) {
    open(x, 16, 12);
    const uint32_t bit = (B(x, go(x, fn::SaveConfig, A(x, 0))) >> 3) & 1;
    x.c->r[2] = (bit ^ 1) == 0;
    close(x, 16, 12);
}
REG(SaveConfigBit3, false, nullptr)

/* --- card tables (by the card's index from 0884B43C) --- */
#define CARDTABLE(Name, shift, tableOffset, read)                                                                        \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        open(x, 16, 12);                                                                                                 \
        x.c->r[3] = go(x, kCardIndex, A(x, 0)) << (shift);                                                               \
        const uint32_t at = W(x, W(x, kCardTopList) + (tableOffset)) + x.c->r[3];                                        \
        x.c->r[2] = read;                                                                                                \
        close(x, 16, 12);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
CARDTABLE(CardData, 3, 48, at)
CARDTABLE(CardTableA, 1, 24, x.at<uint16_t>(at))
CARDTABLE(CardTableB, 2, 52, W(x, at))
/* 0884B528 (card): 0xFFFF when the top bit of the card data's byte 3 is set, else 0 */
static void swap_CardByte3Mask(SwapCtx &x) {
    open(x, 16, 12);
    x.c->r[3] = B(x, go(x, fn::CardData, A(x, 0)) + 3) >> 7;
    x.c->r[2] = (x.c->r[3] << 16) - x.c->r[3];
    close(x, 16, 12);
}
REG(CardByte3Mask, false, nullptr)
/* 0884C0D8 (card): for a card above 0, whether the high half of its byte 4 is below 8; else 0 */
static void swap_CardField4HighSmall(SwapCtx &x) {
    const uint32_t card = A(x, 0);
    open(x, 16, 12);
    x.c->r[2] = 0 < card;
    if (x.c->r[2]) x.c->r[2] = (int32_t)go(x, fn::CardField4High, card) < 8;
    close(x, 16, 12);
}
REG(CardField4HighSmall, false, nullptr)

/* --- save data --- */
/* 0883FD60 (n): deck slot n (18 bytes each) */
static void swap_SaveDeckSlot(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12, 8, n);
    const uint32_t slots = go(x, fn::SaveDeckSlots, n);
    x.c->r[3] = n * 18; x.c->r[2] = slots + n * 18;
    close(x, 16, 12, 8);
}
REG(SaveDeckSlot, false, nullptr)
/* 088402C8 (n): byte n of the save state's area at +40628 */
static void swap_SaveByteHigh(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12, 8, n);
    x.c->r[3] = n + go(x, fn::SystemSaveState, n);
    x.c->r[2] = B(x, x.c->r[3] + 40628);
    close(x, 16, 12, 8);
}
REG(SaveByteHigh, false, nullptr)

/* --- network record and sound heap setters --- */
#define LOCALSET(Name, byte)                                                                                             \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t v = A(x, 0);                                                                                      \
        open(x, 16, 12, 8, v);                                                                                           \
        x.at<uint8_t>(go(x, fn::NetLocalRecord, v) + (byte)) = (uint8_t)v;                                               \
        x.c->r[4] = 1; x.c->r[3] = 0x08E40000; W(x, kNetLocalChanged) = 1;                                               \
        close(x, 16, 12, 8);                                                                                             \
    }                                                                                                                    \
    REG(Name, false, nullptr)
LOCALSET(NetLocalSetByte0, 0)
LOCALSET(NetLocalSetByte1, 1)
/* 08862E78 (value): makes the sound heap call (-261, 1), then stores value as the sound heap */
static void swap_SoundHeapSet(SwapCtx &x) {
    const uint32_t v = A(x, 0);
    open(x, 16, 12, 8, v);
    go(x, kSoundHeapCall, 0xFFFFFEFB, 1, R(x, 6));
    x.c->r[3] = 0x08C20000; W(x, kSoundHeap) = v;
    close(x, 16, 12, 8);
}
REG(SoundHeapSet, false, nullptr)
/* 08862EAC: the same call, then puts the saved sound heap value back */
static void swap_SoundHeapRestore(SwapCtx &x) {
    open(x, 16, 12);
    go(x, kSoundHeapCall, 0xFFFFFEFB, 1, R(x, 6));
    x.c->r[3] = 0x08C20000; x.c->r[4] = W(x, kSoundHeapSaved); W(x, kSoundHeap) = x.c->r[4];
    close(x, 16, 12);
}
REG(SoundHeapRestore, false, nullptr)

/* --- small call chains --- */
/* 088518DC (out): copies 8 bytes of the system information (+4) to out */
static void swap_SystemInfoCopy(SwapCtx &x) {
    const uint32_t out = A(x, 0);
    open(x, 16, 12, 8, out);
    const uint32_t info = go(x, fn::SystemInfo, out);
    go(x, kMemCopy, out, info + 4, 8);
    close(x, 16, 12, 8);
}
REG(SystemInfoCopy, false, nullptr)
/* 08850440 (queue): passes the queue's current entry (+4 list, +16 index) to the queue step; answers 0 */
static void swap_MovieQueueCall(SwapCtx &x) {
    const uint32_t q = A(x, 0);
    open(x, 16, 12);
    x.c->r[3] = W(x, q + 16) << 2; x.c->r[2] = W(x, q + 4) + x.c->r[3];
    go(x, kMovieQueueStep, q, W(x, x.c->r[2]), R(x, 6));
    x.c->r[2] = 0;
    close(x, 16, 12);
}
REG(MovieQueueCall, false, nullptr)
/* 08866638: marks the network as started and makes the start call (0, its value); answers 1 */
static void swap_NetStartCall(SwapCtx &x) {
    open(x, 16, 12);
    x.c->r[3] = 1; W(x, kNetStarted) = 1; x.c->r[2] = 0x08E20000;
    go(x, kNetStart, 0, W(x, kNetStartArg), R(x, 6));
    x.c->r[2] = 1;
    close(x, 16, 12);
}
REG(NetStartCall, false, nullptr)
/* 088589EC: makes the colour call (1, 0xFF000000, 16) and sets the card information mode to 3 */
static void swap_CardInfoOpen(SwapCtx &x) {
    open(x, 16, 12);
    go(x, kModuleColour, 1, 0xFF000000, 16);
    x.c->r[4] = 3; x.c->r[3] = 0x08BF0000; x.at<uint16_t>(kCardInfoMode) = 3;
    close(x, 16, 12);
}
REG(CardInfoOpen, false, nullptr)
/* 08849AD8 (box): resets a text box (two steps) and clears its byte at +233 */
static void swap_TextBoxReset(SwapCtx &x) {
    const uint32_t box = A(x, 0);
    open(x, 16, 12, 8, box);
    go(x, kTextBoxA, box, box + 76, R(x, 6));
    go(x, kTextBoxB, box);
    x.at<uint8_t>(box + 233) = 0;
    close(x, 16, 12, 8);
}
REG(TextBoxReset, false, nullptr)
/* 08857760 (n): opens module n with 9, then passes the answer along two more steps (0, 1) and (-1) */
static void swap_ModuleChainCall(SwapCtx &x) {
    open(x, 16, 12);
    const uint32_t a = go(x, kModuleOpen, A(x, 0), 9, R(x, 6));
    const uint32_t b = go(x, kModuleB, a, 0, 1);
    go(x, kModuleC, b, 0xFFFFFFFF, R(x, 6));
    close(x, 16, 12);
}
REG(ModuleChainCall, false, nullptr)
/* 0882AC98 (t): two texture steps on t, then sets the texture lookup to 0; answers the second step's answer */
static void swap_TextureLookupCall(SwapCtx &x) {
    const uint32_t t = A(x, 0);
    open(x, 16, 12, 8, t);
    go(x, kTextureA, t);
    const uint32_t v = go(x, kTextureB, t);
    x.c->r[16] = v;
    go(x, fn::TextureLookupSet, 0);
    x.c->r[2] = v;
    close(x, 16, 12, 8);
}
REG(TextureLookupCall, false, nullptr)

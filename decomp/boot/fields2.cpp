/* BOOT swaps: bit fields of card data, settings and sound entries, the network player's own record, graphics slot marks
 * and a few small steps (see small.h, README.md). */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
void regions_first(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 0x20}); }
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }
uint8_t B(SwapCtx &x, uint32_t address) { return x.at<uint8_t>(address); }
/* the game's 16-byte stack frame around one call, return address at +12; answers the callee's r2 */
uint32_t framed(SwapCtx &x, uint32_t target) {
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31];
    x.callLocal(target, R(x, 4), R(x, 5), R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[29] += 16;
    return x.c->r[2];
}
/* bits [low, low + count) of a value */
uint32_t bits(uint32_t v, int low, int count) { return (v >> low) & ((1u << count) - 1); }
/* the sound object list's entry (8 bytes) or group (16 bytes) for a number; r3 is left holding the offset */
uint32_t soundEntry(SwapCtx &x) { x.c->r[3] = (A(x, 0) & 0xFFFF) << 3; return W(x, W(x, kSoundObjects) + 20) + x.c->r[3]; }
uint32_t soundGroup(SwapCtx &x) { x.c->r[3] = (A(x, 0) & 0xFFFF) << 4; return W(x, W(x, kSoundObjects) + 24) + x.c->r[3]; }
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- sound entries and groups --- */
static void swap_SoundGroupData8(SwapCtx &x) { x.ret(W(x, soundGroup(x) + 8)); }
REG(SoundGroupData8, true, nullptr)
static void swap_SoundEntryByte5(SwapCtx &x) { x.ret(B(x, soundEntry(x) + 5)); }
REG(SoundEntryByte5, true, nullptr)
static void swap_SoundEntryKind(SwapCtx &x) { x.ret(B(x, soundEntry(x)) & 0xF); }
REG(SoundEntryKind, true, nullptr)
static void swap_SoundEntryByte1Low(SwapCtx &x) { x.ret(B(x, soundEntry(x) + 1) & 0x1F); }
REG(SoundEntryByte1Low, true, nullptr)
/* 0885BF28 / 0885BF9C (number, mask): the entry's byte 4 or 5 masked */
static void swap_SoundEntryTest4(SwapCtx &x) { const uint32_t mask = A(x, 1); x.ret(mask & B(x, soundEntry(x) + 4)); }
REG(SoundEntryTest4, true, nullptr)
static void swap_SoundEntryTest5(SwapCtx &x) { const uint32_t mask = A(x, 1); x.ret(mask & B(x, soundEntry(x) + 5)); }
REG(SoundEntryTest5, true, nullptr)

/* --- settings bits (the settings bytes in the save data, from SaveConfig) --- */
#define CONFIGBITS(Name, byte, low, count)                                                                               \
    static void swap_##Name(SwapCtx &x) { x.ret(bits(B(x, framed(x, fn::SaveConfig) + (byte)), low, count)); }          \
    REG(Name, false, nullptr)
CONFIGBITS(SaveConfigTop, 0, 6, 2)
CONFIGBITS(SaveConfigBits45, 0, 4, 2)
CONFIGBITS(SaveConfigBits34, 1, 3, 2)
CONFIGBITS(SaveConfigLow, 0, 0, 3)

/* --- card data fields (the card data from 0884B4F8) --- */
#define CARDBITS(Name, byte, low, count)                                                                                 \
    static void swap_##Name(SwapCtx &x) { x.ret(bits(B(x, framed(x, off(0x0884B4F8)) + (byte)), low, count)); }          \
    REG(Name, false, nullptr)
CARDBITS(CardField6, 6, 4, 3)
CARDBITS(CardField4High, 4, 4, 4)
CARDBITS(CardField5, 5, 4, 3)
/* 0884B72C (card): bits 15..19 of the word at +4 */
static void swap_CardField4Wide(SwapCtx &x) { x.ret(bits(W(x, framed(x, off(0x0884B4F8)) + 4), 15, 5)); }
REG(CardField4Wide, false, nullptr)
/* 0884C100 (card): whether its attribute is 0 */
static void swap_CardAttributeIs0(SwapCtx &x) { x.ret(framed(x, fn::CardAttribute) == 0); }
REG(CardAttributeIs0, false, nullptr)

/* --- network: this console's own player record (NetPeerSelf, then NetPeerRecord) --- */
#define SELFRECORD(Name, n)                                                                                              \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31];                                                            \
        x.callLocal(fn::NetPeerSelf, R(x, 4), R(x, 5), R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));          \
        x.callLocal(fn::NetPeerRecord, R(x, 2), R(x, 5), R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));        \
        x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[29] += 16;                                                            \
        x.ret((uint32_t)(int32_t)x.at<int8_t>(R(x, 2) + (n)));                                                           \
    }                                                                                                                    \
    REG(Name, false, nullptr)
SELFRECORD(NetSelfRecordByte0, 0)
SELFRECORD(NetSelfRecordByte1, 1)
SELFRECORD(NetSelfRecordByte2, 2)

/* --- graphics slots --- */
/* 08837084: clears the four graphics slot marks */
static void swap_GraphicsSlotsClear(SwapCtx &x) { x.c->r[3] = 0x08900000; for (int i : {3, 2, 1, 0}) W(x, kGraphicsSlots + 4 * i) = 0; }
REG(GraphicsSlotsClear, false, [](SwapCtx &, Regions &out) { out.push_back({kGraphicsSlots, 16}); })
/* 08837060: marks the slot of the current matrix mode */
static void swap_GraphicsSlotMark(SwapCtx &x) {
    x.c->r[4] = W(x, kMatrixMode) << 2; x.c->r[5] = 1; x.c->r[3] = kGraphicsSlots + x.c->r[4]; W(x, x.c->r[3]) = 1;
}
REG(GraphicsSlotMark, false, [](SwapCtx &x, Regions &out) { out.push_back({kGraphicsSlots + (x.at<uint32_t>(kMatrixMode) << 2), 4}); })

/* --- small steps --- */
/* 08850900 (object): clears its pending word (+8) if set; answers 0 */
static void swap_MovieClearPending(SwapCtx &x) { if (W(x, A(x, 0) + 8) != 0) W(x, A(x, 0) + 8) = 0; x.ret(0); }
REG(MovieClearPending, false, regions_first)
/* 0885671C (to, from): copies a module's area (four words at +140..+152 to +12..+24) */
static void swap_ModuleCopyArea(SwapCtx &x) {
    const uint32_t to = A(x, 0), from = A(x, 1);
    x.c->r[3] = W(x, from + 140); W(x, to + 12) = x.c->r[3]; x.c->r[3] = W(x, from + 152); W(x, to + 24) = x.c->r[3];
    x.c->r[3] = W(x, from + 144); W(x, to + 16) = x.c->r[3]; x.c->r[3] = W(x, from + 148); W(x, to + 20) = x.c->r[3];
}
REG(ModuleCopyArea, false, regions_first)
/* 08809B88 (low word, high word of a double): 1 when the double is "not a number" */
static void swap_DoubleIsNan(SwapCtx &x) {
    const uint32_t lo = A(x, 0), hi = A(x, 1);
    x.c->r[3] = ((0u - lo) | lo) >> 31; x.c->r[4] = 0x7FF00000;
    x.ret((x.c->r[4] - ((hi & 0x7FFFFFFF) | x.c->r[3])) >> 31);
}
REG(DoubleIsNan, true, nullptr)

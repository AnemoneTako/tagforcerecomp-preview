/* BOOT swaps: more short call chains: save item bits, network record setters, deck slot halfwords, C library
 * wrappers, movie status bits, the random number step and a few clears (see small.h, README.md). */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }
uint8_t B(SwapCtx &x, uint32_t address) { return x.at<uint8_t>(address); }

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
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0) { return go(x, target, a0, R(x, 5), R(x, 6)); }
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1) { return go(x, target, a0, a1, R(x, 6)); }

const uint32_t kSaveItem = off(0x0883DE3C), kMemSet = off(0x0880E140), kTextCopy = off(0x0881128C),
               kTextAppend = off(0x0881106C), kFileEntry = off(0x08833538), kLibcHandle = off(0x0880CDD4),
               kLibcTwoA = off(0x0880CE24), kLibcTwoB = off(0x0880D144), kLibcOneA = off(0x0880D554),
               kLibcOneB = off(0x0880C4D0), kLibcField = off(0x0880A820), kSoundMask = off(0x0885EA90),
               kNetHandleStep = off(0x08868730), kPadStateCall = off(0x0884038C), kEffectOn = off(0x088392D4),
               kEffectOff = off(0x088394BC), kFontFlush = off(0x088349A8), kModuleFree = off(0x08856FD8),
               kMovieStatus = off(0x08850C00);
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- save item bits (the item from 0883DE3C by its 16-bit number; onNull when there is none) --- */
#define ITEMBITS(Name, byte, low, count, onNull)                                                                         \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        open(x, 16, 12);                                                                                                 \
        const uint32_t p = go(x, kSaveItem, A(x, 0) & 0xFFFF);                                                           \
        x.c->r[2] = p == 0 ? (uint32_t)(onNull) : (B(x, p + (byte)) >> (low)) & ((1u << (count)) - 1);                   \
        close(x, 16, 12);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
ITEMBITS(SaveItemBits12, 0, 1, 2, 0)
ITEMBITS(SaveItemBit7, 0, 7, 1, 1)
ITEMBITS(SaveItemByte1Bit7, 1, 7, 1, 0)
ITEMBITS(SaveItemBit3, 0, 3, 1, 0)
ITEMBITS(SaveItemBits46, 0, 4, 3, 0)

/* --- this console's own network record: store a byte or word, then mark it changed --- */
#define LOCALSET(Name, Type, where)                                                                                         \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t v = A(x, 0);                                                                                      \
        open(x, 16, 12, 8, v);                                                                                           \
        x.at<Type>(go(x, fn::NetLocalRecord, v) + (where)) = (Type)v;                                                       \
        x.c->r[4] = 1; x.c->r[3] = 0x08E40000; W(x, kNetLocalChanged) = 1;                                               \
        close(x, 16, 12, 8);                                                                                             \
    }                                                                                                                    \
    REG(Name, false, nullptr)
LOCALSET(NetLocalSetByte2, uint8_t, 2)
LOCALSET(NetLocalSetWord, uint32_t, 0)

/* --- leaf steps --- */
/* 08809B54 (low word, high word of a double): 1 when the double is plus or minus infinity */
static void swap_DoubleIsInfinite(SwapCtx &x) {
    const uint32_t lo = A(x, 0), hi = A(x, 1);
    const uint32_t d = 0x7FF00000 - ((hi & 0x7FFFFFFF) | (((0u - lo) | lo) >> 31));
    x.c->r[4] = 0x7FF00000; x.c->r[3] = ((0u - d) | d) >> 31;
    x.ret(1 - x.c->r[3]);
}
REG(DoubleIsInfinite, true, nullptr)
/* 0883D658: the next random number (0..32767): state = state * 0x343FD + 0x269EC3 */
static void swap_RandomNextSecond(SwapCtx &x) {
    const int64_t p = (int64_t)(int32_t)W(x, kRandomSetState) * 0x343FD;
    x.c->lo = (uint32_t)p; x.c->hi = (uint32_t)(p >> 32);
    x.c->r[3] = (uint32_t)p + 0x269EC3; W(x, kRandomSetState) = x.c->r[3];
    x.ret((x.c->r[3] >> 16) & 0x7FFF);
}
REG(RandomNextSecond, false, [](SwapCtx &, Regions &out) { out.push_back({kRandomSetState, 4}); })
/* 0881B464 (to, from): the 4D vector with every sign cleared; answers to */
static void swap_Vec4Abs(SwapCtx &x) {
    const uint32_t to = A(x, 0), from = A(x, 1);
    x.c->r[8] = W(x, from + 12) & 0x7FFFFFFF; x.c->r[3] = W(x, from) & 0x7FFFFFFF;
    x.c->r[6] = W(x, from + 4) & 0x7FFFFFFF; x.c->r[7] = W(x, from + 8) & 0x7FFFFFFF;
    x.c->r[2] = to;
    W(x, to) = x.c->r[3]; W(x, to + 4) = x.c->r[6]; W(x, to + 8) = x.c->r[7]; W(x, to + 12) = x.c->r[8];
}
REG(Vec4Abs, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 16}); })

/* --- save data --- */
/* 0883CCD4 (n): whether bit n of the save state's flag word (+4) is set */
static void swap_SaveFlagBitTest(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12, 8, n);
    const uint32_t state = go(x, fn::SystemSaveState, n);
    x.c->r[3] = 1u << (n & 31); x.c->r[2] = (W(x, state + 4) & x.c->r[3]) != 0;
    close(x, 16, 12, 8);
}
REG(SaveFlagBitTest, false, nullptr)
/* 0883CD0C (n): sets bit n of the save state's flag word (+4) */
static void swap_SaveFlagBitSet(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12, 8, n);
    const uint32_t state = go(x, fn::SystemSaveState, n);
    x.c->r[4] = 1u << (n & 31); x.c->r[3] = W(x, state + 4) | x.c->r[4]; W(x, state + 4) = x.c->r[3];
    close(x, 16, 12, 8);
}
REG(SaveFlagBitSet, false, nullptr)
/* 0883F99C: sets bit 0 of the current deck byte */
static void swap_SaveCurrentDeckMark(SwapCtx &x) {
    open(x, 16, 12);
    const uint32_t at = go(x, fn::SaveCurrentDeck, A(x, 0));
    x.c->r[5] = B(x, at); x.c->r[4] = 1; x.c->r[3] = (x.c->r[5] & ~1u) | 1; x.at<uint8_t>(at) = (uint8_t)x.c->r[3];
    close(x, 16, 12);
}
REG(SaveCurrentDeckMark, false, nullptr)
/* 0883FC98 / 0883FD94 (n): a halfword (+0 or +16) of deck slot n (18 bytes each) */
#define SLOTHALF(Name, where)                                                                                               \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t n = A(x, 0);                                                                                      \
        open(x, 16, 12, 8, n);                                                                                           \
        const uint32_t slots = go(x, fn::SaveDeckSlots, n);                                                              \
        x.c->r[3] = n * 18; x.c->r[2] = x.at<uint16_t>(slots + n * 18 + (where));                                           \
        close(x, 16, 12, 8);                                                                                             \
    }                                                                                                                    \
    REG(Name, false, nullptr)
SLOTHALF(SaveDeckSlotHalf0, 0)
SLOTHALF(SaveDeckSlotHalf16, 16)

/* --- clears and small chains --- */
/* 088254A4: clears the 24-byte effect table */
static void swap_EffectTableClear(SwapCtx &x) {
    open(x, 16, 12);
    go(x, kMemSet, kEffectTable, 0, 24);
    x.c->r[3] = 0x08900000; W(x, kEffectTable) = 0; W(x, kEffectTable + 4) = 0;
    close(x, 16, 12);
}
REG(EffectTableClear, false, nullptr)
/* 08833AE4: clears the script area (4160 bytes) and the word before it */
static void swap_ScriptAreaClear(SwapCtx &x) {
    open(x, 16, 12);
    go(x, kMemSet, kScriptArea + 4, 0, 4160);
    x.c->r[3] = 0x08900000; W(x, kScriptArea) = 0;
    close(x, 16, 12);
}
REG(ScriptAreaClear, false, nullptr)
/* 0883BE7C (text): copies text into the path buffer and adds the path ending; answers 1 */
static void swap_PathBuild(SwapCtx &x) {
    const uint32_t text = A(x, 0);
    open(x, 16, 12);
    go(x, kTextCopy, kPathBuffer, text);
    go(x, kTextAppend, kPathBuffer, kPathSuffix);
    x.c->r[2] = 1;
    close(x, 16, 12);
}
REG(PathBuild, false, nullptr)
/* 088335CC (base): base plus the file entry's offset, or 0 when there is no entry */
static void swap_FileOffsetAdd(SwapCtx &x) {
    const uint32_t base = A(x, 0);
    open(x, 16, 12, 8, base);
    const uint32_t entry = go(x, kFileEntry, base);
    x.c->r[2] = entry == 0 ? 0 : base + W(x, entry);
    close(x, 16, 12, 8);
}
REG(FileOffsetAdd, false, nullptr)
/* C library wrappers: turn the first argument into its handle (0880CDD4), then pass the call on */
#define LIBCTWO(Name, target)                                                                                            \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t a = A(x, 0), b = A(x, 1);                                                                         \
        x.c->r[29] -= 16; W(x, x.c->r[29] + 8) = x.c->r[31]; W(x, x.c->r[29] + 4) = x.c->r[17];                          \
        W(x, x.c->r[29]) = x.c->r[16]; x.c->r[17] = b; x.c->r[16] = a;                                                   \
        go(x, target, go(x, kLibcHandle, a), a, b);                                                                      \
        x.c->r[31] = W(x, x.c->r[29] + 8); x.c->r[17] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]);             \
        x.c->r[29] += 16;                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
LIBCTWO(LibcPassTwoA, kLibcTwoA)
LIBCTWO(LibcPassTwoB, kLibcTwoB)
#define LIBCONE(Name, target, second)                                                                                    \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t a = A(x, 0);                                                                                      \
        x.c->r[29] -= 16; W(x, x.c->r[29] + 4) = x.c->r[31]; W(x, x.c->r[29]) = x.c->r[16]; x.c->r[16] = a;              \
        const uint32_t h = go(x, kLibcHandle, a);                                                                        \
        go(x, target, h, second);                                                                                        \
        x.c->r[31] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 16;                              \
    }                                                                                                                    \
    REG(Name, false, nullptr)
LIBCONE(LibcPassOneA, kLibcOneA, a)
LIBCONE(LibcPassOneB, kLibcOneB, a)
LIBCONE(LibcPassField14, kLibcField, (uint32_t)(int32_t)x.at<int16_t>(a + 14))
/* 0885EB68 (n): passes the mask 1 << n (all bits when n is negative) on to the sound mask step */
static void swap_SoundMaskBit(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    const uint32_t mask = (int32_t)n < 0 ? 0xFFFFFFFF : 1u << (n & 31);
    x.c->r[2] = mask;
    go(x, kSoundMask, mask);
}
REG(SoundMaskBit, false, nullptr)
/* 08867C34: passes the network handle to its step; answers 1 */
static void swap_NetHandleCall(SwapCtx &x) {
    open(x, 16, 12);
    x.c->r[2] = 0x08E20000;
    go(x, kNetHandleStep, W(x, kNetHandle));
    x.c->r[2] = 1;
    close(x, 16, 12);
}
REG(NetHandleCall, false, nullptr)
/* 08867DB8: whether pad 0's state is anything but 0x2000 */
static void swap_NetPadNotIdle(SwapCtx &x) {
    open(x, 16, 12);
    x.c->r[2] = ((go(x, kPadStateCall, 0) & 0xFFFF) ^ 0x2000) != 0;
    close(x, 16, 12);
}
REG(NetPadNotIdle, false, nullptr)
/* 0882AE38 / 0882AE60 (e): sets or clears bit 0 of the effect flags, then the effect call (e, 10) */
#define EFFECTFLAG(Name, bit, target)                                                                                    \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        x.c->r[5] = B(x, kEffectFlags); x.c->r[3] = (x.c->r[5] & ~1u) | (bit);                                           \
        x.c->r[2] = 0x08900000; x.at<uint8_t>(kEffectFlags) = (uint8_t)x.c->r[3];                                        \
        go(x, target, A(x, 0), 10);                                                                                      \
    }                                                                                                                    \
    REG(Name, false, nullptr)
EFFECTFLAG(EffectFlagOnCall, 1, kEffectOn)
EFFECTFLAG(EffectFlagOffCall, 0, kEffectOff)
/* 08846D98: takes the font's pending word (+0x50C44), clears it and flushes it */
static void swap_FontFlushPending(SwapCtx &x) {
    x.c->r[1] = 0x50C44; x.c->r[2] = W(x, kFont) + 0x50C44;
    const uint32_t pending = W(x, x.c->r[2]);
    W(x, x.c->r[2]) = 0;
    go(x, kFontFlush, pending, 0x13000000);
}
REG(FontFlushPending, false, nullptr)
/* 08844358: flushes the font's word at +0x50C20 and pushes the answer as a draw list start */
static void swap_FontDrawPush(SwapCtx &x) {
    open(x, 16, 12);
    x.c->r[3] = W(x, kFont); x.c->r[2] = x.c->r[3] + 0x50000;
    const uint32_t list = go(x, kFontFlush, W(x, x.c->r[3] + 0x50C20), 0x13000000);
    go(x, fn::DrawListPush, list);
    close(x, 16, 12);
}
REG(FontDrawPush, false, nullptr)
/* 0884EF64 / 0884EFA4: loads modules 2..5, or frees modules 5..2; answers 0 */
static void swap_ModuleLoadSet(SwapCtx &x) {
    open(x, 16, 12);
    for (uint32_t m : {2u, 3u, 4u, 5u}) go(x, fn::ModuleLoadById, m);
    x.c->r[2] = 0;
    close(x, 16, 12);
}
REG(ModuleLoadSet, false, nullptr)
static void swap_ModuleFreeSet(SwapCtx &x) {
    open(x, 16, 12);
    for (uint32_t m : {5u, 4u, 3u, 2u}) go(x, kModuleFree, m);
    x.c->r[2] = 0;
    close(x, 16, 12);
}
REG(ModuleFreeSet, false, nullptr)
/* movie status: asks 08850C00 for a status word (written to the stack) and tests one bit */
#define MOVIEBIT(Name, field, bit, read)                                                                                 \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t obj = A(x, 0);                                                                                    \
        open(x, 32, 12);                                                                                                 \
        const uint32_t who = (field) < 0 ? obj : W(x, obj + (field));                                                    \
        go(x, kMovieStatus, who, x.c->r[29] + 28);                                                                       \
        const uint32_t v = W(x, x.c->r[29] + 28) & (bit);                                                                \
        x.c->r[2] = read;                                                                                                \
        close(x, 32, 12);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
MOVIEBIT(MovieStatusBit4, 12, 0x4, (v ^ 0x4) == 0)
MOVIEBIT(MovieStatusBit8, 32, 0x8, (v ^ 0x8) == 0)
MOVIEBIT(MovieStatusBit800, -1, 0x800, 0u - (uint32_t)(v != 0))

/* BOOT swaps: small steps of the save data (parts, copies in and out), vectors, drawing and script tables, the font,
 * the movie and sound mute (see small.h, README.md). */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }
uint8_t B(SwapCtx &x, uint32_t address) { return x.at<uint8_t>(address); }
const uint32_t kMemCopy = off(0x0880DD1C), kMemSet = off(0x0880E140), kSoundVolume = off(0x0885EF38);

/* The game's 16-byte stack frame: the return address at raSlot and (when keep >= 0) r16 at keepSlot, holding the first
 * argument across the call as the game does. Calls target with a0..a3 and answers its r2. */
uint32_t framed(SwapCtx &x, uint32_t raSlot, int keepSlot, uint32_t target, uint32_t a0, uint32_t a1 = 0, uint32_t a2 = 0,
                bool passRest = true) {
    x.c->r[29] -= 16; W(x, x.c->r[29] + raSlot) = x.c->r[31];
    uint32_t keep = 0;
    if (keepSlot >= 0) { keep = x.c->r[16]; W(x, x.c->r[29] + keepSlot) = keep; x.c->r[16] = A(x, 0); }
    if (passRest) x.callLocal(target, a0, R(x, 5), R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    else x.callLocal(target, a0, a1, a2, R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.c->r[31] = W(x, x.c->r[29] + raSlot);
    if (keepSlot >= 0) x.c->r[16] = W(x, x.c->r[29] + keepSlot);
    x.c->r[29] += 16;
    return x.c->r[2];
}
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});
#define BYTES(base, n) [](SwapCtx &x, Regions &out) { out.push_back({(base), (n)}); }

/* --- leaf steps --- */
/* 0882F024 (start, length): the little-endian word made of the 4 bytes just before start + length */
static void swap_WordBeforeEnd(SwapCtx &x) {
    const uint32_t end = A(x, 0) + A(x, 1);
    const uint32_t b0 = B(x, end - 4), b1 = B(x, end - 3), b2 = B(x, end - 2), b3 = B(x, end - 1);
    x.c->r[5] = b1; x.c->r[4] = b2; x.c->r[3] = b3;
    x.ret(b0 | b1 << 8 | b2 << 16 | b3 << 24);
}
REG(WordBeforeEnd, true, nullptr)
/* 0882F924 (block): its data pointer (+56), or, when that is 0, the block plus its offset at +24 */
static void swap_EffectBlockData(SwapCtx &x) {
    const uint32_t block = A(x, 0), data = W(x, block + 56);
    x.c->r[3] = block + 16;
    x.ret(data != 0 ? data : block + W(x, block + 24));
}
REG(EffectBlockData, true, nullptr)
/* 08867D2C (out a, out b): hands out the two network pair words */
static void swap_NetGetPair(SwapCtx &x) {
    const uint32_t outA = A(x, 0), outB = A(x, 1);
    x.c->r[6] = W(x, kNetPairA); W(x, outA) = x.c->r[6];
    x.c->r[3] = W(x, kNetPairB); W(x, outB) = x.c->r[3];
}
REG(NetGetPair, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 4}); out.push_back({x.arg(1), 4}); })
/* 0884474C (a, b): stores two bytes of the font settings (+0x50C2A, +0x50C2B) */
static void swap_FontSetBytePair(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), font = W(x, kFont);
    x.c->r[7] = font; x.c->r[6] = x.c->r[3] = font + 0x50000;
    x.at<uint8_t>(font + 0x50C2A) = (uint8_t)a; x.at<uint8_t>(font + 0x50C2B) = (uint8_t)b;
}
REG(FontSetBytePair, false, BYTES(x.at<uint32_t>(kFont) + 0x50C2A, 2))
/* 08848688: points the font's write pointer (+0x50C10) back at its buffer (+0x20C10) */
static void swap_FontResetPointer(SwapCtx &x) {
    const uint32_t font = W(x, kFont);
    x.c->r[5] = font; x.c->r[1] = 0x20C10; x.c->r[4] = font + 0x20C10; x.c->r[3] = font + 0x50000;
    W(x, font + 0x50C10) = font + 0x20C10;
}
REG(FontResetPointer, false, BYTES(x.at<uint32_t>(kFont) + 0x50C10, 4))
/* 0884B648 (n): entry n of the card list block's offset table (+28), made absolute with its base (+32) */
static void swap_CardTopListEntry(SwapCtx &x) {
    const uint32_t list = W(x, kCardTopList), n4 = A(x, 0) << 2;
    x.c->r[4] = n4; x.c->r[3] = W(x, list + 32);
    x.ret(x.c->r[3] + W(x, W(x, list + 28) + n4));
}
REG(CardTopListEntry, true, nullptr)
/* 08850038 (object): clears the two movie words and the object's three words at +12..+20; answers 0 */
static void swap_MovieReset(SwapCtx &x) {
    const uint32_t obj = A(x, 0);
    W(x, kMovieWordA) = 0; W(x, kMovieWordB) = 0; W(x, obj + 12) = 0; W(x, obj + 16) = 0; W(x, obj + 20) = 0;
    x.ret(0);
}
REG(MovieReset, false, [](SwapCtx &x, Regions &out) { out.push_back({kMovieWordB, 8}); out.push_back({x.arg(0) + 12, 12}); })
/* 08839D68 (r4, a, b, c, d): stores the four drawing values; answers r4 */
static void swap_DrawStoreFour(SwapCtx &x) {
    const uint32_t first = A(x, 0);
    for (int i = 0; i < 4; i++) W(x, kDrawFour + 4 * i) = A(x, 1 + i);
    x.c->r[3] = 0x08900000; x.ret(first);
}
REG(DrawStoreFour, false, BYTES(kDrawFour, 16))
/* 0883C41C / 0883C444: word 0 or 1 of the current script thread's record */
#define THREADWORD(Name, offset)                                                                                         \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t n = W(x, kScriptThreadIndex);                                                                     \
        x.c->r[4] = n; x.c->r[3] = n * 12; x.ret(W(x, kScriptThreadTable + (offset) + n * 12));                          \
    }                                                                                                                    \
    REG(Name, true, nullptr)
THREADWORD(ScriptThreadWordA, 0)
THREADWORD(ScriptThreadWordB, 4)
/* 088391B0 (start): clears the draw list flag and stores start for the current layer; answers 1 */
static void swap_DrawListPush(SwapCtx &x) {
    const uint32_t start = A(x, 0);
    W(x, kDrawListFlag) = 0;
    x.c->r[5] = W(x, kDrawListLayer) << 2; x.c->r[3] = kDrawListSlots + x.c->r[5];
    W(x, x.c->r[3]) = start; x.ret(1);
}
REG(DrawListPush, false, [](SwapCtx &x, Regions &out) {
    out.push_back({kDrawListFlag, 4}); out.push_back({kDrawListSlots + (x.at<uint32_t>(kDrawListLayer) << 2), 4}); })
/* 0883C084 (thread, wait): stores a positive wait at +80; answers whether it did */
static void swap_ScriptSetWait(SwapCtx &x) {
    const uint32_t thread = A(x, 0), wait = A(x, 1);
    if ((int32_t)wait > 0) { W(x, thread + 80) = wait; x.ret(1); } else x.ret(0);
}
REG(ScriptSetWait, false, BYTES(x.arg(0) + 80, 4))

/* --- vectors --- */
/* 0881B9C4 / 0881E524 (to, from): copies four words; answers to */
#define COPY4(Name)                                                                                                      \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t to = A(x, 0), from = A(x, 1);                                                                     \
        x.c->r[7] = W(x, from); x.c->r[2] = to; W(x, to) = x.c->r[7];                                                    \
        x.c->r[6] = W(x, from + 4); W(x, to + 4) = x.c->r[6];                                                            \
        x.c->r[3] = W(x, from + 8); W(x, to + 8) = x.c->r[3];                                                            \
        x.c->r[6] = W(x, from + 12); W(x, to + 12) = x.c->r[6];                                                          \
    }                                                                                                                    \
    REG(Name, false, BYTES(x.arg(0), 16))
COPY4(Vec4Copy)
COPY4(QuatCopy)
/* 0881B750 / 0881D718 (v): 1 when all four float words are zero (the sign of a zero ignored) */
#define ISZERO4(Name)                                                                                                    \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t v = A(x, 0), w0 = W(x, v), w1 = W(x, v + 4), w2 = W(x, v + 8), w3 = W(x, v + 12);                 \
        x.c->r[5] = w0; x.c->r[8] = w2; x.c->r[7] = w3; x.c->r[6] = w0 | w1; x.c->r[4] = w0 | w1 | w2;                   \
        x.c->r[3] = (w0 | w1 | w2 | w3) & 0x7FFFFFFF; x.ret(x.c->r[3] == 0);                                             \
    }                                                                                                                    \
    REG(Name, true, nullptr)
ISZERO4(Vec4IsZero)
ISZERO4(QuatIsZero)
/* 0881AD48 (to, from): the 3D vector with every sign cleared; answers to */
static void swap_Vec3Abs(SwapCtx &x) {
    const uint32_t to = A(x, 0), from = A(x, 1);
    x.c->r[2] = to;
    x.c->r[3] = W(x, from) & 0x7FFFFFFF; W(x, to) = x.c->r[3];
    x.c->r[6] = W(x, from + 4) & 0x7FFFFFFF; W(x, to + 4) = x.c->r[6];
    x.c->r[3] = W(x, from + 8) & 0x7FFFFFFF; W(x, to + 8) = x.c->r[3];
}
REG(Vec3Abs, false, BYTES(x.arg(0), 12))
/* 0881B994 (v): zeroes two 2D vectors in a row; answers v */
static void swap_Vec2PairZero(SwapCtx &x) {
    const uint32_t v = A(x, 0);
    x.c->r[29] -= 16; W(x, x.c->r[29]) = x.c->r[16]; W(x, x.c->r[29] + 4) = x.c->r[31]; x.c->r[16] = v;
    x.callLocal(fn::Vec2Zero, v, R(x, 5), R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.callLocal(fn::Vec2Zero, v + 8, R(x, 5), R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.c->r[2] = v;
    x.c->r[31] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 16;
}
REG(Vec2PairZero, false, nullptr)

/* --- save data --- */
/* 0883F274 / 088630F4 (n): settings byte 3 + n */
#define CONFIGBYTE(Name)                                                                                                 \
    static void swap_##Name(SwapCtx &x) { const uint32_t n = A(x, 0); x.ret(B(x, framed(x, 12, 8, fn::SaveConfig, n) + n + 3)); } \
    REG(Name, false, nullptr)
CONFIGBYTE(SaveConfigByte)
CONFIGBYTE(SaveConfigByteB)
/* 0883F970 (out): copies the current deck number (a halfword) to out */
static void swap_SaveCurrentDeckGet(SwapCtx &x) {
    const uint32_t out = A(x, 0);
    const uint32_t at = framed(x, 12, 8, fn::SaveCurrentDeck, out);
    x.c->r[3] = (uint32_t)(int32_t)x.at<int16_t>(at); x.at<uint16_t>(out) = (uint16_t)x.c->r[3];
}
REG(SaveCurrentDeckGet, false, nullptr)
/* 0883FF78 (n): where deck name n's halfword is */
static void swap_SaveDeckName(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    const uint32_t names = framed(x, 12, 8, fn::SaveDeckNames, n);
    x.c->r[3] = n << 1; x.ret(names + (n << 1));
}
REG(SaveDeckName, false, nullptr)
/* 0883D11C (n): sets flag byte n (at +15932 of the save state) to 1 */
static void swap_SaveFlagSet(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    const uint32_t state = framed(x, 12, 8, fn::SystemSaveState, n);
    x.c->r[3] = n + state; x.c->r[4] = 1; x.at<uint8_t>(n + state + 15932) = 1;
}
REG(SaveFlagSet, false, nullptr)
/* 0883D908 (n): word n of the save state's table at +88 */
static void swap_SaveWordAt88(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    const uint32_t state = framed(x, 12, 8, fn::SystemSaveState, n);
    x.c->r[3] = n << 2; x.ret(W(x, state + (n << 2) + 88));
}
REG(SaveWordAt88, false, nullptr)
/* 0883E3B4: the save state's text area (+19322), or 0 when there is no save state */
static void swap_SaveTextArea(SwapCtx &x) {
    const uint32_t state = framed(x, 12, -1, fn::SystemSaveState, A(x, 0));
    x.ret(state != 0 ? state + 19322 : 0);
}
REG(SaveTextArea, false, nullptr)
/* 0883F844: the save state's word at +40652 */
static void swap_SaveWordHigh(SwapCtx &x) {
    const uint32_t state = framed(x, 12, -1, fn::SystemSaveState, A(x, 0));
    x.c->r[3] = state + 0x10000; x.ret(W(x, state + 40652));
}
REG(SaveWordHigh, false, nullptr)
/* copies between a buffer and a part of the save state (or the deck block): in = buffer to save data, out = back */
#define SAVECOPY(Name, source, offset, size, in)                                                                         \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t buffer = A(x, 0);                                                                                 \
        x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[16]; x.c->r[16] = buffer;    \
        x.callLocal(source, buffer, R(x, 5), R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));                     \
        const uint32_t part = x.c->r[2] + (offset);                                                                      \
        if (in) x.callLocal(kMemCopy, part, buffer, size, R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));                \
        else x.callLocal(kMemCopy, buffer, part, size, R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));                  \
        x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[16] = W(x, x.c->r[29] + 8); x.c->r[29] += 16;                          \
    }                                                                                                                    \
    REG(Name, false, nullptr)
SAVECOPY(SaveCopyIn28, fn::SystemSaveState, 28, 50, true)
SAVECOPY(SaveCopyOutA, fn::SystemSaveState, 18746, 64, false)
SAVECOPY(SaveCopyInA, fn::SystemSaveState, 18746, 64, true)
SAVECOPY(SaveCopyOutB, fn::SystemSaveState, 18810, 512, false)
SAVECOPY(SaveCopyInB, fn::SystemSaveState, 18810, 512, true)
SAVECOPY(SaveDecksCopyOut, fn::SaveDecks, 0, 264, false)
/* 0883E5F0: clears the deck block (264 bytes) */
static void swap_SaveDecksClear(SwapCtx &x) {
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31];
    x.callLocal(fn::SaveDecks, R(x, 4), R(x, 5), R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.callLocal(kMemSet, x.c->r[2], 0, 264, R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[29] += 16;
}
REG(SaveDecksClear, false, nullptr)

/* --- sound mute: sets or clears bit 0 of the sound flags, then sets the volume (0 or 127) --- */
static void swap_SoundMuteOn(SwapCtx &x) {
    x.c->r[3] = W(x, kSoundFlags) | 1; W(x, kSoundFlags) = x.c->r[3]; x.c->r[2] = 0x08C20000;
    x.callLocal(kSoundVolume, 0, 0, R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
}
REG(SoundMuteOn, false, nullptr)
static void swap_SoundMuteOff(SwapCtx &x) {
    x.c->r[3] = W(x, kSoundFlags) & ~1u; W(x, kSoundFlags) = x.c->r[3]; x.c->r[2] = 0x08C20000;
    x.callLocal(kSoundVolume, 127, 0, R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
}
REG(SoundMuteOff, false, nullptr)

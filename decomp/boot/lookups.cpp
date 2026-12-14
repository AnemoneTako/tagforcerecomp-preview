/* BOOT swaps: small lookups - card data fields and tests, font flag tests, save data fields, sound entry bytes, movie
 * queue peeks and a few settings (see small.h, README.md). Arguments are kept in locals before any register is reused. */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
void regions_first(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 0x20}); }
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }
/* the game's 16-byte stack frame around one call (return address at slot); answers the callee's r2 */
uint32_t framed(SwapCtx &x, uint32_t slot, uint32_t target, uint32_t a0, uint32_t a1) {
    x.c->r[29] -= 16; W(x, x.c->r[29] + slot) = x.c->r[31];
    x.callLocal(target, a0, a1, R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.c->r[31] = W(x, x.c->r[29] + slot); x.c->r[29] += 16;
    return x.c->r[2];
}
uint32_t framedPass(SwapCtx &x, uint32_t target) { return framed(x, 12, target, R(x, 4), R(x, 5)); }
uint32_t fontSettings(SwapCtx &x) { return W(x, kFont) + 0x50000; }
uint32_t soundList(SwapCtx &x, uint32_t offset) { return W(x, W(x, kSoundObjects) + offset); }
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- cards: 0884B4F8 answers a card's data --- */
/* 0884B77C / 0884B7C8 (card): its level (byte 5) and attribute (byte 4), low four bits */
static void swap_CardLevel(SwapCtx &x) { x.ret(x.at<uint8_t>(framedPass(x, off(0x0884B4F8)) + 5) & 0xF); }
REG(CardLevel, false, nullptr)
static void swap_CardAttribute(SwapCtx &x) { x.ret(x.at<uint8_t>(framedPass(x, off(0x0884B4F8)) + 4) & 0xF); }
REG(CardAttribute, false, nullptr)
/* 0884C174 / 0884C198 (card): whether its icon (0884BC2C) is 3 or 2 */
#define ICONIS(Name, value)                                                                                              \
    static void swap_##Name(SwapCtx &x) { x.ret(framedPass(x, off(0x0884BC2C)) == (value)); }                          \
    REG(Name, false, nullptr)
ICONIS(CardIconIs3, 3)
ICONIS(CardIconIs2, 2)
/* 0884C1BC .. 0884C228 (card): whether its attribute is 9, 6, 7 or 8 */
#define ATTRIS(Name, value)                                                                                              \
    static void swap_##Name(SwapCtx &x) { x.ret(framedPass(x, fn::CardAttribute) == (value)); }                        \
    REG(Name, false, nullptr)
ATTRIS(CardAttributeIs9, 9)
ATTRIS(CardAttributeIs6, 6)
ATTRIS(CardAttributeIs7, 7)
ATTRIS(CardAttributeIs8, 8)
/* 0884CE7C / 0884E648 (card id): whether it is card 6764 or card 6815 */
static void swap_CardIs6764(SwapCtx &x) { x.ret(A(x, 0) == 6764); }
REG(CardIs6764, true, nullptr)
static void swap_CardIs6815(SwapCtx &x) { x.ret(A(x, 0) == 6815); }
REG(CardIs6815, true, nullptr)

/* --- the font object's flags (a halfword at settings + 0xC40) and layer byte (+0xC2C) --- */
#define FONTFLAG(Name, bit)                                                                                              \
    static void swap_##Name(SwapCtx &x) { x.c->r[3] = W(x, kFont); x.ret((x.at<uint16_t>(fontSettings(x) + 0xC40) & (bit)) != 0); } \
    REG(Name, true, nullptr)
FONTFLAG(FontFlag1, 0x1)
FONTFLAG(FontFlag2, 0x2)
FONTFLAG(FontFlag4, 0x4)
FONTFLAG(FontFlag8, 0x8)
FONTFLAG(FontFlag4000, 0x4000)
FONTFLAG(FontFlag8000, 0x8000)
/* 08843DA0 (layer): sets the font layer byte and answers the previous one (signed) */
static void swap_FontSwapLayer(SwapCtx &x) {
    const uint32_t layer = A(x, 0);
    x.c->r[1] = 0x50C2C; x.c->r[3] = W(x, kFont) + 0x50C2C;
    x.ret((uint32_t)(int32_t)x.at<int8_t>(x.c->r[3])); x.at<uint8_t>(x.c->r[3]) = (uint8_t)layer;
}
REG(FontSwapLayer, false, [](SwapCtx &x, Regions &out) { out.push_back({fontSettings(x) + 0xC2C, 1}); })

/* --- save data: 0883D698 answers the save data block --- */
/* 0883D7C0: the next day (the day counter at +80, plus one) */
static void swap_SaveNextDay(SwapCtx &x) { x.ret(W(x, framedPass(x, off(0x0883D698)) + 80) + 1); }
REG(SaveNextDay, false, nullptr)
/* 0883F168: three setting bits (the low three bits of the second settings byte) */
static void swap_SaveConfigBits(SwapCtx &x) { x.ret(x.at<uint8_t>(framedPass(x, fn::SaveConfig) + 1) & 7); }
REG(SaveConfigBits, false, nullptr)
/* 0883F7B0 / 0883F820: where the current deck number and the one after it are (+38896, +38900) */
static void swap_SaveCurrentDeck(SwapCtx &x) { x.ret(framedPass(x, off(0x0883D698)) + 6136 + 32760); }
REG(SaveCurrentDeck, false, nullptr)
static void swap_SaveCurrentDeckNext(SwapCtx &x) { x.ret(framedPass(x, off(0x0883D698)) + 6140 + 32760); }
REG(SaveCurrentDeckNext, false, nullptr)

/* --- sound: the sound object list (kSoundObjects): +20 entries of 8 bytes, +24 groups of 16 bytes --- */
static void swap_SoundEntryByte2(SwapCtx &x) { x.c->r[3] = (A(x, 0) & 0xFFFF) << 3; x.ret(x.at<uint8_t>(x.c->r[3] + soundList(x, 20) + 2)); }
REG(SoundEntryByte2, true, nullptr)
static void swap_SoundEntryByte3(SwapCtx &x) { x.c->r[3] = (A(x, 0) & 0xFFFF) << 3; x.ret(x.at<uint8_t>(x.c->r[3] + soundList(x, 20) + 3)); }
REG(SoundEntryByte3, true, nullptr)
static void swap_SoundGroupData(SwapCtx &x) { x.c->r[3] = (A(x, 0) & 0xFFFF) << 4; x.ret(W(x, soundList(x, 24) + x.c->r[3])); }
REG(SoundGroupData, true, nullptr)

/* --- movie --- */
/* 088501A8 / 08851330 (queue, out): copy the time in the queue's current read slot to *out; answer 0 */
#define PEEK(Name, slots, index)                                                                                         \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t q = A(x, 0), out = A(x, 1);                                                                       \
        x.c->r[6] = W(x, q + (index)); x.c->r[4] = x.c->r[6] << 2;                                                       \
        x.c->r[3] = W(x, W(x, q + (slots)) + x.c->r[4]); x.ret(0); W(x, out) = x.c->r[3];                                \
    }                                                                                                                    \
    REG(Name, false, [](SwapCtx &x, Regions &o) { o.push_back({x.arg(1), 4}); })
PEEK(MovieSoundPeekTime, 8, 16)
PEEK(MoviePicturePeekTime, 12, 20)
/* 0884E7F4 / 0884E818 (reader): signal the movie control (08850BF8) with an error (3072) or done (4); answer 0 */
static void swap_MovieReaderSignalError(SwapCtx &x) { framed(x, 12, off(0x08850BF8), W(x, A(x, 0) + 12), 3072); x.ret(0); }
REG(MovieReaderSignalError, false, nullptr)
static void swap_MovieReaderSignalDone(SwapCtx &x) { framed(x, 12, off(0x08850BF8), W(x, A(x, 0) + 12), 4); x.ret(0); }
REG(MovieReaderSignalDone, false, nullptr)

/* --- effects, graphics, input, script --- */
/* 0882AA78 (-, -, -, command): 1 when the effect command is 5 (none) */
static void swap_EffectCommandIsNone(SwapCtx &x) { x.ret(A(x, 3) == 5); }
REG(EffectCommandIsNone, true, nullptr)
/* 08833600 (file): 1 when the effect file starts with its 3-byte tag "EHP" (the top byte ignored) */
static void swap_EffectFileIsValid(SwapCtx &x) { x.c->r[3] = W(x, A(x, 0)) & 0xFFFFFF; x.ret(x.c->r[3] == 0x504845); }
REG(EffectFileIsValid, true, nullptr)
/* 0881FFB0 (depth): the post effect's depth clear: sets the clear depth (with 0), then 0883B95C with (its answer, 18) */
static void swap_PostEffectClearDepth(SwapCtx &x) {
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31];
    x.callLocal(fn::DrawSetClearDepth, A(x, 0), 0, A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7));
    x.callLocal(off(0x0883B95C), R(x, 2), 18, R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[29] += 16;
}
REG(PostEffectClearDepth, false, nullptr)
/* 08838C74: the pad repeat value (second byte, signed, in the top half; first byte, signed, in the low 16 bits) */
static void swap_PadRepeat(SwapCtx &x) {
    x.c->r[3] = (uint32_t)(int32_t)x.at<int8_t>(kPadRepeat + 1) << 16;
    x.ret(x.c->r[3] | ((uint32_t)(int32_t)x.at<int8_t>(kPadRepeat) & 0xFFFF));
}
REG(PadRepeat, true, nullptr)
/* 0883BE5C (a, b, c): registers the three script callbacks; answers 1 */
static void swap_ScriptRegister(SwapCtx &x) {
    W(x, kScriptCallbacks) = A(x, 0); W(x, kScriptCallbacks + 4) = A(x, 1); W(x, kScriptCallbacks + 8) = A(x, 2); x.ret(1);
}
REG(ScriptRegister, false, [](SwapCtx &, Regions &out) { out.push_back({kScriptCallbacks, 12}); })
/* 0881AFF8 (vector): 1 when all three parts are zero (plus or minus) */
static void swap_Vec3IsZero(SwapCtx &x) {
    const uint32_t v = A(x, 0), y = W(x, v + 4);
    x.c->r[5] = W(x, v); x.c->r[6] = W(x, v + 8); x.c->r[4] = x.c->r[5] | y;
    x.c->r[3] = (x.c->r[4] | x.c->r[6]) & 0x7FFFFFFF; x.ret(x.c->r[3] == 0);
}
REG(Vec3IsZero, true, nullptr)
/* 0880C30C: the C library clean-up for the library's own state */
static void swap_LibcCleanup(SwapCtx &x) {
    x.c->r[2] = 0x088F0000; const uint32_t state = W(x, kLibcState);
    x.c->r[29] -= 16; W(x, x.c->r[29]) = x.c->r[31];
    x.callLocal(fn::LibcCleanupWith, state, A(x, 1), A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7));
    x.c->r[31] = W(x, x.c->r[29]); x.c->r[29] += 16;
}
REG(LibcCleanup, false, nullptr)

/* BOOT swaps: short functions, many with a small stack frame that calls one or two other functions and adjusts the answer
 * (save data parts, movie and sound steps, the C library), plus a few small field steps (see small.h, README.md). */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
void regions_first(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 0x20}); }
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }

/* Opens the game's small stack frame (size bytes, the return address kept at slot), calls target with these arguments
 * and closes the frame again. Answers the callee's r2. */
uint32_t framed(SwapCtx &x, uint32_t size, uint32_t slot, uint32_t target, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) {
    x.c->r[29] -= size; W(x, x.c->r[29] + slot) = x.c->r[31];
    x.callLocal(target, a0, a1, a2, a3, R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.c->r[31] = W(x, x.c->r[29] + slot); x.c->r[29] += size;
    return x.c->r[2];
}
/* the same, with the arguments passed on unchanged */
uint32_t framedPass(SwapCtx &x, uint32_t slot, uint32_t target) { return framed(x, 16, slot, target, R(x, 4), R(x, 5), R(x, 6), R(x, 7)); }
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});
#define WORDS(...) [](SwapCtx &, Regions &out) { for (uint32_t a : {__VA_ARGS__}) out.push_back({a, 4}); }

/* --- save data parts: each asks 0883D698 for the save data block and answers a part of it --- */
#define SAVEPART(Name, offset)                                                                                           \
    static void swap_##Name(SwapCtx &x) { x.ret(framedPass(x, 12, off(0x0883D698)) + (offset)); }                     \
    REG(Name, false, nullptr)
SAVEPART(SaveName, 28)
SAVEPART(SaveDuelRecords, 3752)
SAVEPART(SaveDecks, 18468)
SAVEPART(SaveConfig, 96)
SAVEPART(SaveDeckSlots, 104)
SAVEPART(SaveDeckNames, 2984)
/* 0883DA7C: the second part of the duel records (the duel records + 1308) */
static void swap_SaveDuelRecordsMore(SwapCtx &x) { x.ret(framedPass(x, 12, fn::SaveDuelRecords) + 1308); }
REG(SaveDuelRecordsMore, false, nullptr)
/* 0883E8E8: how many partners there are (a halfword in the save data) */
static void swap_SavePartnerCount(SwapCtx &x) { x.ret(x.at<uint16_t>(framedPass(x, 12, off(0x0883D698)) + 18732)); }
REG(SavePartnerCount, false, nullptr)

/* --- C library --- */
/* 0880C2EC (state): the library clean-up with the handler at 0880C040 (through 0880CCCC) */
static void swap_LibcCleanupWith(SwapCtx &x) { framed(x, 16, 0, off(0x0880CCCC), A(x, 0), 0x0880C040, A(x, 2), A(x, 3)); }
REG(LibcCleanupWith, false, nullptr)
/* 0880CF10: the locale settings: 0880CDD4 finds the state, 0880CEC4 answers its locale */
static void swap_LibcLocale(SwapCtx &x) {
    x.c->r[29] -= 16; W(x, x.c->r[29]) = x.c->r[31];
    x.callLocal(off(0x0880CDD4), A(x, 0), A(x, 1), A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7));
    x.callLocal(off(0x0880CEC4), R(x, 2), R(x, 5), R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.c->r[31] = W(x, x.c->r[29]); x.c->r[29] += 16;
}
REG(LibcLocale, false, nullptr)
/* 08815284: reading formatted input: passes everything on to 088152A0 */
static void swap_LibcScanWith(SwapCtx &x) { framedPass(x, 0, off(0x088152A0)); }
REG(LibcScanWith, false, nullptr)

/* --- movie and card pictures --- */
/* 0884F9A4 (control): stops the movie control (08850BF8 with 255); answers 0 */
static void swap_MovieControlAbort(SwapCtx &x) { framed(x, 16, 12, off(0x08850BF8), A(x, 0), 255, A(x, 2), A(x, 3)); x.ret(0); }
REG(MovieControlAbort, false, nullptr)
/* 08850840: ends reading the movie from the disc (0884EA00); answers 0 */
static void swap_MovieDiscEnd(SwapCtx &x) { framedPass(x, 12, off(0x0884EA00)); x.ret(0); }
REG(MovieDiscEnd, false, nullptr)
/* 088508E0 (video): resets the movie video: +28 to 0, then the video clear; answers 0 */
static void swap_MovieVideoReset(SwapCtx &x) { W(x, A(x, 0) + 28) = 0; framedPass(x, 12, fn::MovieVideoClear); x.ret(0); }
REG(MovieVideoReset, false, regions_first)
/* 08851314 (picture queue, time): stores a time in the queue's current slot; answers 0 */
static void swap_MoviePictureSetTime(SwapCtx &x) {
    const uint32_t queue = A(x, 0), time = A(x, 1); /* r4 is reused below, so the arguments are kept first */
    x.c->r[6] = W(x, queue + 16); x.c->r[4] = x.c->r[6] << 2; x.c->r[3] = W(x, queue + 12) + x.c->r[4];
    x.ret(0); W(x, x.c->r[3]) = time;
}
REG(MoviePictureSetTime, false, [](SwapCtx &x, Regions &out) { out.push_back({W(x, x.arg(0) + 12) + (W(x, x.arg(0) + 16) << 2), 4}); })
/* 088524E4 (picture): 1 when the card picture is compressed (its tag at +172) */
static void swap_CardPictureIsCompressed(SwapCtx &x) { x.c->r[3] = W(x, A(x, 0) + 172); x.ret(x.c->r[3] == kCompressedPicture); }
REG(CardPictureIsCompressed, true, nullptr)
/* 08851B18 (picture): marks the card picture closed (bit 3 of +136 on) */
static void swap_CardPictureClose(SwapCtx &x) {
    x.c->r[6] = (uint32_t)(int32_t)x.at<int8_t>(A(x, 0) + 136); x.c->r[5] = 8;
    x.c->r[3] = (x.c->r[6] & 0xFFFFFFF7u) | 8; x.at<uint8_t>(A(x, 0) + 136) = (uint8_t)x.c->r[3];
}
REG(CardPictureClose, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0) + 136, 1}); })

/* --- sound --- */
/* 08850CA0 (output, a, b, c, d): stores the audio output's four settings (a, b, c, d at +0, +4, +8, +12); answers 0 */
static void swap_AudioOutputInit(SwapCtx &x) {
    W(x, A(x, 0)) = A(x, 1); W(x, A(x, 0) + 8) = A(x, 3); W(x, A(x, 0) + 4) = A(x, 2); W(x, A(x, 0) + 12) = A(x, 4); x.ret(0);
}
REG(AudioOutputInit, false, regions_first)
/* 0885C258 (callbacks): clears the five sound callbacks */
static void swap_SoundCallbacksClear(SwapCtx &x) { for (int i = 0; i < 5; i++) W(x, A(x, 0) + 4 * i) = 0; }
REG(SoundCallbacksClear, false, regions_first)
/* 0885BEE4 (data, entry, number): the address of an entry's item (data + offset at +12 + entry offset at +8 + number * 8) */
static void swap_SoundDataPointerC(SwapCtx &x) {
    const uint32_t d = A(x, 0), e = A(x, 1), n = A(x, 2);
    x.c->r[5] = W(x, d + 12); x.c->r[4] = d + x.c->r[5]; x.c->r[3] = x.c->r[4] + W(x, e + 8); x.ret(x.c->r[3] + (n << 3));
}
REG(SoundDataPointerC, true, nullptr)
/* 0885EC20 (id): 1 when that sound object exists (0885EBB0 finds it) */
static void swap_SoundObjectExists(SwapCtx &x) { x.ret(framedPass(x, 12, off(0x0885EBB0)) != 0); }
REG(SoundObjectExists, false, nullptr)
/* 0885ECF8 (number): a sound object's base id (a halfword list in the sound object list) */
static void swap_SoundObjectBaseId(SwapCtx &x) {
    x.c->r[3] = A(x, 0) << 1; x.ret(x.at<uint16_t>(W(x, W(x, kSoundObjects) + 32) + x.c->r[3]));
}
REG(SoundObjectBaseId, true, nullptr)
/* 088600D8 / 088600F4 (fader, level): start a volume fader at this level (16-bit and 8-bit kinds); step 128 */
static void swap_SoundFaderInit(SwapCtx &x) {
    const uint32_t f = A(x, 0);
    x.at<uint16_t>(f) = (uint16_t)A(x, 1); x.at<uint16_t>(f + 2) = (uint16_t)A(x, 1); x.c->r[3] = 128;
    x.at<uint8_t>(f + 4) = 128; x.at<uint16_t>(f + 8) = 0; x.at<uint16_t>(f + 6) = 0;
}
REG(SoundFaderInit, false, regions_first)
static void swap_SoundFader8Init(SwapCtx &x) {
    const uint32_t f = A(x, 0);
    x.at<uint8_t>(f) = (uint8_t)A(x, 1); x.at<uint8_t>(f + 1) = (uint8_t)A(x, 1); x.c->r[3] = 128;
    x.at<uint8_t>(f + 2) = 128; x.at<uint16_t>(f + 6) = 0; x.at<uint16_t>(f + 4) = 0;
}
REG(SoundFader8Init, false, regions_first)

/* --- modules, fade, graphics --- */
/* 08856E28 (id): loads a module by its id: 08856E40 with (id, 0, 0, the module table, 0) */
static void swap_ModuleLoadById(SwapCtx &x) { x.callLocal(off(0x08856E40), A(x, 0), 0, 0, kModuleTable, 0, A(x, 5), A(x, 6), A(x, 7)); }
REG(ModuleLoadById, false, nullptr)
/* 08857454: compares the two screen fade values: 1 when the second is below the first */
static void swap_FadeIsDone(SwapCtx &x) { x.c->r[3] = x.at<uint16_t>(kFadeTarget); x.ret((int32_t)x.at<uint16_t>(kFadeStep) < (int32_t)x.c->r[3]); }
REG(FadeIsDone, true, nullptr)
/* 0881B2B0 (vector): sets a 4D vector to minus zero; answers the vector */
static void swap_Vec4NegZero(SwapCtx &x) {
    x.c->r[5] = 0x80000000; x.ret(A(x, 0)); for (int i : {3, 0, 1, 2}) W(x, A(x, 0) + 4 * i) = 0x80000000;
}
REG(Vec4NegZero, false, regions_first)
/* 08828010 (to, -, -, from): a particle's constant velocity: copies three words (f0 is left holding the last) */
static void swap_ParticleVelocityConst(SwapCtx &x) {
    for (int i = 0; i < 3; i++) { x.c->f[0].u = W(x, A(x, 3) + 4 * i); W(x, A(x, 0) + 4 * i) = x.c->f[0].u; }
}
REG(ParticleVelocityConst, false, regions_first)
/* 0882ACD4: ends the view: 0882ABD4, then 0882B318 with 0 */
static void swap_ViewEnd(SwapCtx &x) {
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31];
    x.callLocal(off(0x0882ABD4), A(x, 0), A(x, 1), A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7));
    x.callLocal(off(0x0882B318), 0, R(x, 5), R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[29] += 16;
}
REG(ViewEnd, false, nullptr)
/* 0882CC28 (model, to, bone): copies a bone's 64-byte matrix (0880DD1C copies) */
static void swap_ModelBoneCopy(SwapCtx &x) {
    x.c->r[3] = A(x, 2) << 6; x.c->r[2] = W(x, A(x, 0) + 12) + x.c->r[3];
    x.callLocal(off(0x0880DD1C), A(x, 1), x.c->r[2], 64, A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7));
}
REG(ModelBoneCopy, false, nullptr)
/* 0882F004 (data): 1 when the data is compressed (0881F94C checks) */
static void swap_FileIsCompressed(SwapCtx &x) { x.ret(framedPass(x, 12, off(0x0881F94C)) != 0); }
REG(FileIsCompressed, false, nullptr)

/* --- network --- */
/* 0886C500 / 0886C520 / 0886C540: the first three bytes (signed) of this console's player record */
#define SELFBYTE(Name, n)                                                                                                \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        x.ret((uint32_t)(int32_t)x.at<int8_t>(framed(x, 16, 12, fn::NetPeerRecord, 0, A(x, 1), A(x, 2), A(x, 3)) + (n))); \
    }                                                                                                                    \
    REG(Name, false, nullptr)
SELFBYTE(NetSelfByte0, 0)
SELFBYTE(NetSelfByte1, 1)
SELFBYTE(NetSelfByte2, 2)
/* 0886C560 (player): the first word of a player's record */
static void swap_NetPeerWord(SwapCtx &x) { x.ret(W(x, framedPass(x, 12, fn::NetPeerRecord))); }
REG(NetPeerWord, false, nullptr)
/* 0886C580 (a, b, c): sets up a network transfer: c, b, a and 0 */
static void swap_NetTransferSetup(SwapCtx &x) {
    x.c->r[3] = kNetTransfer; W(x, kNetTransfer) = A(x, 2); W(x, kNetTransfer + 4) = A(x, 1); W(x, kNetTransfer + 8) = A(x, 0); W(x, kNetTransfer + 12) = 0;
}
REG(NetTransferSetup, false, WORDS(kNetTransfer, kNetTransfer + 4, kNetTransfer + 8, kNetTransfer + 12))

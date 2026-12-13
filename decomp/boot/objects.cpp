/* BOOT swaps: more short functions - vector and colour setters, file helpers, the font object's settings, sound and network
 * resets (see small.h, README.md). Each leaves r2/r3 (and the other registers the game's code changes) as the original does. */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
void regions_first(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 0x20}); }
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
/* the font object's settings start 0x50000 bytes into it */
uint32_t fontSettings(SwapCtx &x) { return W(x, kFont) + 0x50000; }
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});
#define WORDS(...) [](SwapCtx &, Regions &out) { for (uint32_t a : {__VA_ARGS__}) out.push_back({a, 4}); }

/* --- vectors and colours --- */
/* 0881A5A0 (to, from): copies a 2D vector (through f1 and f2); answers "to" */
static void swap_Vec2Copy(SwapCtx &x) {
    x.c->f[1].u = W(x, A(x, 1) + 4); x.c->f[2].u = W(x, A(x, 1)); x.ret(A(x, 0));
    W(x, A(x, 0) + 4) = x.c->f[1].u; W(x, A(x, 0)) = x.c->f[2].u;
}
REG(Vec2Copy, false, regions_first)
/* 0881A968 (vector): 1 when both parts are zero (plus or minus) */
static void swap_Vec2IsZero(SwapCtx &x) {
    const uint32_t y = W(x, A(x, 0) + 4);
    x.c->r[5] = W(x, A(x, 0)); x.c->r[4] = (x.c->r[5] | y) & 0x7FFFFFFF; x.ret(x.c->r[4] == 0);
}
REG(Vec2IsZero, true, nullptr)
/* 0881AB64 (vector): sets a 3D vector to minus zero; answers the vector */
static void swap_Vec3NegZero(SwapCtx &x) {
    x.c->r[5] = 0x80000000; x.ret(A(x, 0)); W(x, A(x, 0) + 8) = 0x80000000; W(x, A(x, 0)) = 0x80000000; W(x, A(x, 0) + 4) = 0x80000000;
}
REG(Vec3NegZero, false, regions_first)
/* 0881B244 / 0881D2C8 (vector): set four parts (x, y, z, w or red, green, blue, alpha) from f12..f15; answer the vector */
#define SET4(Name)                                                                                                       \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        x.ret(A(x, 0));                                                                                                  \
        for (int i = 0; i < 4; i++) W(x, A(x, 0) + 4 * i) = x.c->f[12 + i].u;                                            \
    }                                                                                                                    \
    REG(Name, false, regions_first)
SET4(Vec4Set)
SET4(ColorSet)
/* 0881B298 / 0881D31C (vector): set all four parts to zero; answer the vector */
#define ZERO4(Name)                                                                                                      \
    static void swap_##Name(SwapCtx &x) { x.ret(A(x, 0)); for (int i = 0; i < 4; i++) W(x, A(x, 0) + 4 * i) = 0; }      \
    REG(Name, false, regions_first)
ZERO4(Vec4Zero)
ZERO4(ColorZero)
/* 0881C150 (3x3 matrix, rows of 16 bytes): the sum of its diagonal, in f0 (f2, f3, f4 used on the way) */
static void swap_Mat3Trace(SwapCtx &x) {
    auto &f = x.c->f;
    f[0].u = W(x, A(x, 0) + 16); f[2].u = W(x, A(x, 0)); f[4].u = W(x, A(x, 0) + 32);
    f[3].f = f[2].f + f[0].f; f[0].f = f[3].f + f[4].f;
}
REG(Mat3Trace, true, nullptr)

/* --- files --- */
/* 0882E9C0: the short form of the asynchronous file read (0882EAD0): inserts 0 as the fourth argument and moves the rest
 * one place on (r2 is left holding the old fifth argument) */
static void swap_FileReadAsyncShort(SwapCtx &x) {
    x.c->r[2] = A(x, 4);
    x.callLocal(off(0x0882EAD0), A(x, 0), A(x, 1), A(x, 2), 0, A(x, 3), A(x, 4), A(x, 5), A(x, 7));
}
REG(FileReadAsyncShort, false, nullptr)
/* 0882EBEC (number): the address of a directory from the directory table */
static void swap_FileDirectory(SwapCtx &x) { x.c->r[3] = A(x, 0) << 2; x.ret(W(x, W(x, kFileDirectories) + x.c->r[3])); }
REG(FileDirectory, true, nullptr)
/* 0882EFD0 (path): 1 when the path starts like a disc path */
static void swap_FileIsDiscPath(SwapCtx &x) { x.c->r[3] = W(x, A(x, 0)); x.ret(x.c->r[3] == W(x, kDiscPathTag)); }
REG(FileIsDiscPath, true, nullptr)
/* 0882EFE8 (from, to, size): decompresses a block through 0881F6E4, which writes its extra answer to a word on this
 * function's own stack frame (32 bytes; the return address is kept at +12) */
static void swap_FileDecompress(SwapCtx &x) {
    const uint32_t ra = x.c->r[31];
    x.c->r[29] -= 32; W(x, x.c->r[29] + 12) = ra;
    x.callLocal(off(0x0881F6E4), A(x, 0), A(x, 1), A(x, 2), x.c->r[29] + 28, A(x, 4), A(x, 5), A(x, 6), A(x, 7));
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[29] += 32;
}
REG(FileDecompress, false, nullptr)

/* --- graphics --- */
/* 088357B8: how much video memory is in use (next free address minus the start) */
static void swap_VideoMemoryUsed(SwapCtx &x) { x.c->r[3] = W(x, kVideoMemoryNext); x.ret(x.c->r[3] - W(x, kVideoMemoryStart)); }
REG(VideoMemoryUsed, true, nullptr)
/* 088357D0 (picture): checks a GIM picture through 088357E8 with (data at +16, the picture, the end of the data) */
static void swap_GimCheck(SwapCtx &x) {
    const uint32_t data = A(x, 0) + 16;
    x.c->r[2] = W(x, A(x, 0) + 20); x.c->r[3] = data;
    x.callLocal(off(0x088357E8), data, A(x, 0), data + x.c->r[2], A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7));
}
REG(GimCheck, false, nullptr)

/* --- system --- */
/* 0884024C (number): sets one request flag to 1 */
static void swap_RequestFlagSet(SwapCtx &x) {
    x.c->r[3] = kRequestFlags + A(x, 0); x.c->r[5] = 1; x.at<uint8_t>(x.c->r[3]) = 1;
}
REG(RequestFlagSet, false, [](SwapCtx &x, Regions &out) { out.push_back({kRequestFlags, 96}); })
/* 0884035C: puts back the default system state callbacks (the code at 08840374 and 0884037C) through 0883C1C8 */
static void swap_SystemStateDefaultCallbacks(SwapCtx &x) {
    x.callLocal(off(0x0883C1C8), 0, 0x08840374, 0x0884037C, A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7));
}
REG(SystemStateDefaultCallbacks, false, nullptr)

/* --- the font object's settings --- */
/* 088447EC / 08846D34 / 0884823C / 08848254: the text colour, the extra line space and the cursor position (r3 is left
 * holding the font object's address) */
#define FONTGET(Name, offset)                                                                                            \
    static void swap_##Name(SwapCtx &x) { x.c->r[3] = W(x, kFont); x.ret(W(x, fontSettings(x) + (offset))); }          \
    REG(Name, true, nullptr)
FONTGET(FontColor, 0xC14)
FONTGET(FontLineExtra, 0xC3C)
FONTGET(FontCursorX, 0xC34)
FONTGET(FontCursorY, 0xC38)
/* 08846A7C: the font flags (a halfword) */
static void swap_FontFlags(SwapCtx &x) { x.c->r[3] = W(x, kFont); x.ret(x.at<uint16_t>(fontSettings(x) + 0xC40)); }
REG(FontFlags, true, nullptr)
/* 08846D1C / 08846A64 (value): set the extra line space (a word) or the flags (a halfword) */
static void swap_FontSetLineExtra(SwapCtx &x) { x.c->r[5] = W(x, kFont); x.c->r[3] = fontSettings(x); W(x, x.c->r[3] + 0xC3C) = A(x, 0); }
REG(FontSetLineExtra, false, [](SwapCtx &x, Regions &out) { out.push_back({fontSettings(x) + 0xC3C, 4}); })
static void swap_FontSetFlags(SwapCtx &x) { x.c->r[5] = W(x, kFont); x.c->r[3] = fontSettings(x); x.at<uint16_t>(x.c->r[3] + 0xC40) = (uint16_t)A(x, 0); }
REG(FontSetFlags, false, [](SwapCtx &x, Regions &out) { out.push_back({fontSettings(x) + 0xC40, 2}); })

/* --- sound and network --- */
/* 08863280 (track, start): plays a music track from a position: 0885DFEC with (track, track, start, -1, 0) */
static void swap_MusicPlayFrom(SwapCtx &x) { x.callLocal(off(0x0885DFEC), A(x, 0), A(x, 0), A(x, 1), 0xFFFFFFFFu, 0, A(x, 5), A(x, 6), A(x, 7)); }
REG(MusicPlayFrom, false, nullptr)
/* 0886363C: clears the sound channel state (528 bytes) through 0880E140 */
static void swap_SoundChannelsReset(SwapCtx &x) { x.callLocal(off(0x0880E140), kSoundChannels, 0, 528, A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
REG(SoundChannelsReset, false, nullptr)
/* 08869284: clears the two network control values */
static void swap_NetControlReset(SwapCtx &x) { x.c->r[3] = 0x08E30000; W(x, kNetControlA) = 0; W(x, kNetControlB) = 0; }
REG(NetControlReset, false, WORDS(kNetControlA, kNetControlB))
/* 0886C290 (player): the address of that player's record */
static void swap_NetPeerRecord(SwapCtx &x) { x.c->r[3] = A(x, 0) << 8; x.ret(kNetPeerRecords + x.c->r[3]); }
REG(NetPeerRecord, true, nullptr)

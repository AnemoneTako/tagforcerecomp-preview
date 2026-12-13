/* BOOT swaps: more short functions: sound commands for fixed sound groups, network settings, small decimal-number helpers,
 * the draw clear values and a few comparisons (see small.h, README.md). Each leaves r2/r3 (and the float registers) as the game's
 * code does. */
#include "small.h"
#include "../../runtime/core/psp_rt.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
void regions_word(uint32_t addr, Regions &out) { out.push_back({addr, 4}); }
void regions_first(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 8}); }
void regions_second(SwapCtx &x, Regions &out) { out.push_back({x.arg(1), 8}); }
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
/* passes the call on to another BOOT function with these eight arguments */
void pass(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) {
    x.callLocal(target, a0, a1, a2, a3, A(x, 4), A(x, 5), A(x, 6), A(x, 7));
}
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});
/* the word at a fixed address (r2) */
#define GET(Name, address)                                                                                               \
    static void swap_##Name(SwapCtx &x) { x.ret(x.at<uint32_t>(address)); }                                              \
    REG(Name, true, nullptr)
/* stores the first argument at a fixed address; r3 keeps the address's upper half as the game's code loads it (rounded up when the lower half is negative) */
#define SET(Name, address)                                                                                               \
    static void swap_##Name(SwapCtx &x) { x.c->r[3] = ((address) + 0x8000u) & 0xFFFF0000u; x.at<uint32_t>(address) = x.arg(0); } \
    REG(Name, false, [](SwapCtx &, Regions &out) { regions_word(address, out); })

/* 088048E0 (file, status): the C library's "file status": marks every file as a character device (8192 at +4); answers 0 */
static void swap_FileStatus(SwapCtx &x) { x.c->r[3] = 8192; x.at<uint32_t>(x.arg(1) + 4) = 8192; x.ret(0); }
REG(FileStatus, false, regions_second)

/* 08819C18 (a float): rounds it up to a whole number (also left in f1) */
static void swap_FloatCeilToInt(SwapCtx &x) { x.c->f[1].i = f2i_(x.c->f[12].f, 2); x.ret(x.c->f[1].u); }
REG(FloatCeilToInt, true, nullptr)

/* 0881A590 (vector, x, y): sets a 2D vector from f12 and f13; answers the vector */
static void swap_Vec2Set(SwapCtx &x) { x.at<uint32_t>(x.arg(0)) = x.c->f[12].u; x.at<uint32_t>(x.arg(0) + 4) = x.c->f[13].u; x.ret(x.arg(0)); }
REG(Vec2Set, false, regions_first)
/* 0881A5B8 (vector): sets a 2D vector to zero; answers the vector */
static void swap_Vec2Zero(SwapCtx &x) { x.at<uint32_t>(x.arg(0)) = 0; x.at<uint32_t>(x.arg(0) + 4) = 0; x.ret(x.arg(0)); }
REG(Vec2Zero, false, regions_first)
/* 0881A914 / 0881BB64 (vector or 2x2 matrix): the sum of its two parts (x + y) or of its diagonal (+0 and +12), in f0 */
static void swap_Vec2Sum(SwapCtx &x) {
    x.c->f[3].u = x.at<uint32_t>(x.arg(0) + 4); x.c->f[2].u = x.at<uint32_t>(x.arg(0)); x.c->f[0].f = x.c->f[2].f + x.c->f[3].f;
}
REG(Vec2Sum, true, nullptr)
static void swap_Mat2Trace(SwapCtx &x) {
    x.c->f[3].u = x.at<uint32_t>(x.arg(0) + 12); x.c->f[2].u = x.at<uint32_t>(x.arg(0)); x.c->f[0].f = x.c->f[2].f + x.c->f[3].f;
}
REG(Mat2Trace, true, nullptr)

/* 08829A7C / 08829A8C: asks the effect system to remove all effects / to pause (stores 1; r4 is left at 1 too) */
static void swap_EffectSetKill(SwapCtx &x) { x.c->r[4] = 1; x.c->r[3] = 0x08900000; x.at<uint32_t>(kEffectKill) = 1; }
REG(EffectSetKill, false, [](SwapCtx &, Regions &out) { regions_word(kEffectKill, out); })
static void swap_EffectSetHold(SwapCtx &x) { x.c->r[4] = 1; x.c->r[3] = 0x08900000; x.at<uint32_t>(kEffectHold) = 1; }
REG(EffectSetHold, false, [](SwapCtx &, Regions &out) { regions_word(kEffectHold, out); })

/* 0882AA68 (a, b): compares two effect commands by their first words (a - b, for sorting) */
static void swap_EffectCompare(SwapCtx &x) {
    x.c->r[3] = x.at<uint32_t>(x.arg(0)); x.ret(x.c->r[3] - x.at<uint32_t>(x.arg(1)));
}
REG(EffectCompare, true, nullptr)
/* 0884A7E0 (a, b): compares two halfwords (a - b, for sorting) */
static void swap_CompareHalfwords(SwapCtx &x) {
    x.c->r[3] = x.at<uint16_t>(x.arg(0)); x.ret(x.c->r[3] - x.at<uint16_t>(x.arg(1)));
}
REG(CompareHalfwords, true, nullptr)

/* 0882AC88: loads the current camera's view (the camera + 64): passes on to 088365CC */
static void swap_CameraLoadView(SwapCtx &x) {
    x.c->r[2] = x.at<uint32_t>(kCamera);
    pass(x, off(0x088365CC), x.c->r[2] + 64, A(x, 1), A(x, 2), A(x, 3));
}
REG(CameraLoadView, false, nullptr)

/* 0883B92C / 0883B93C / 0883B94C (a, value): store the colour, stencil or depth the screen is cleared to; answer the first argument */
#define CLEAR(Name, address)                                                                                             \
    static void swap_##Name(SwapCtx &x) { x.c->r[3] = 0x08900000; x.ret(x.arg(0)); x.at<uint32_t>(address) = x.arg(1); } \
    REG(Name, false, [](SwapCtx &, Regions &out) { regions_word(address, out); })
CLEAR(DrawSetClearColor, kClearColor)
CLEAR(DrawSetClearStencil, kClearStencil)
CLEAR(DrawSetClearDepth, kClearDepth)

/* 0883CC88 (mask): which of these system flag bits are set */
static void swap_SystemFlagsTest(SwapCtx &x) { x.ret(x.at<uint32_t>(kSystemFlags) & x.arg(0)); }
REG(SystemFlagsTest, true, nullptr)

/* 0884B424: marks the card database as loaded (r2 left at 1) */
static void swap_CardDataSetLoaded(SwapCtx &x) { x.ret(1); x.c->r[3] = 0x08BF0000; x.at<uint32_t>(kCardDataLoaded) = 1; }
REG(CardDataSetLoaded, false, [](SwapCtx &, Regions &out) { regions_word(kCardDataLoaded, out); })

/* 08858A1C (layer): stores the card information screen's layer (a halfword) */
static void swap_CardInfoSetLayer(SwapCtx &x) { x.c->r[3] = 0x08BF0000; x.at<uint16_t>(kCardInfoLayer) = (uint16_t)x.arg(0); }
REG(CardInfoSetLayer, false, [](SwapCtx &, Regions &out) { out.push_back({kCardInfoLayer, 2}); })

/* 0885C8D4 (a, b): starts the sound thread: passes on to 0885C370 with 16 and 111 */
static void swap_SoundThreadStart(SwapCtx &x) { pass(x, off(0x0885C370), A(x, 0), A(x, 1), 16, 111); }
REG(SoundThreadStart, false, nullptr)
/* 08863254 / 08863260: switch sound group FEFB / FEFA on (passes on to 0885F8D8 with the group and 1) */
static void swap_SoundGroupFefbOn(SwapCtx &x) { pass(x, off(0x0885F8D8), 0xFFFFFEFB, 1, A(x, 2), A(x, 3)); }
REG(SoundGroupFefbOn, false, nullptr)
static void swap_SoundGroupFefaOn(SwapCtx &x) { pass(x, off(0x0885F8D8), 0xFFFFFEFA, 1, A(x, 2), A(x, 3)); }
REG(SoundGroupFefaOn, false, nullptr)
/* 08863294 (effect): plays a sound effect with no position (passes on to 0885E0F0 with two zeros) */
static void swap_EffectPlay(SwapCtx &x) { pass(x, off(0x0885E0F0), A(x, 0), 0, 0, A(x, 3)); }
REG(EffectPlay, false, nullptr)
/* sound group FEFB: a command to 0885E8A4 with 0, or with the value given */
static void swap_SoundGroupFefbZero(SwapCtx &x) { pass(x, off(0x0885E8A4), 0xFFFFFEFB, 0, A(x, 2), A(x, 3)); }
REG(SoundGroupFefbZero, false, nullptr)
static void swap_SoundGroupFefb(SwapCtx &x) { pass(x, off(0x0885E8A4), 0xFFFFFEFB, A(x, 0), A(x, 2), A(x, 3)); }
REG(SoundGroupFefb, false, nullptr)
/* sound group FEFA: a command to 0885E8A4 with 0, or with the value given */
static void swap_SoundGroupFefaZero(SwapCtx &x) { pass(x, off(0x0885E8A4), 0xFFFFFEFA, 0, A(x, 2), A(x, 3)); }
REG(SoundGroupFefaZero, false, nullptr)
static void swap_SoundGroupFefa(SwapCtx &x) { pass(x, off(0x0885E8A4), 0xFFFFFEFA, A(x, 0), A(x, 2), A(x, 3)); }
REG(SoundGroupFefa, false, nullptr)
/* sound group FEF7: a command to 0885E8A4 with 0, or with the value given */
static void swap_SoundGroupFef7Zero(SwapCtx &x) { pass(x, off(0x0885E8A4), 0xFFFFFEF7, 0, A(x, 2), A(x, 3)); }
REG(SoundGroupFef7Zero, false, nullptr)
static void swap_SoundGroupFef7(SwapCtx &x) { pass(x, off(0x0885E8A4), 0xFFFFFEF7, A(x, 0), A(x, 2), A(x, 3)); }
REG(SoundGroupFef7, false, nullptr)
/* sound group FEF9: a command to 0885E8A4 with 0, or with the value given */
static void swap_SoundGroupFef9Zero(SwapCtx &x) { pass(x, off(0x0885E8A4), 0xFFFFFEF9, 0, A(x, 2), A(x, 3)); }
REG(SoundGroupFef9Zero, false, nullptr)
static void swap_SoundGroupFef9(SwapCtx &x) { pass(x, off(0x0885E8A4), 0xFFFFFEF9, A(x, 0), A(x, 2), A(x, 3)); }
REG(SoundGroupFef9, false, nullptr)
/* sound group FEF8: a command to 0885E8A4 with 0, or with the value given */
static void swap_SoundGroupFef8Zero(SwapCtx &x) { pass(x, off(0x0885E8A4), 0xFFFFFEF8, 0, A(x, 2), A(x, 3)); }
REG(SoundGroupFef8Zero, false, nullptr)
static void swap_SoundGroupFef8(SwapCtx &x) { pass(x, off(0x0885E8A4), 0xFFFFFEF8, A(x, 0), A(x, 2), A(x, 3)); }
REG(SoundGroupFef8, false, nullptr)

/* 08867360 (a): the console's own network address as text: passes on to 0881128C with the text's address */
static void swap_NetOwnAddressText(SwapCtx &x) { pass(x, off(0x0881128C), A(x, 0), kNetOwnAddressText, A(x, 2), A(x, 3)); }
REG(NetOwnAddressText, false, nullptr)
GET(NetAlive, kNetAlive)                 /* 0886736C */
SET(NetSetWatch, kNetWatch)              /* 08867378 */
GET(NetState, kNetState)                 /* 0886749C */
SET(NetSyncSetMode, kNetSyncMode)        /* 0886C168 */
GET(NetPeerCount, kNetPeerCount)         /* 0886C3B4 */
GET(NetPeerSelf, kNetPeerSelf)           /* 0886C3C0 */
/* 0886C284: the address of this console's player record */
static void swap_NetLocalRecord(SwapCtx &x) { x.ret(kNetLocalRecord); }
REG(NetLocalRecord, true, nullptr)
/* 08867D20: deletes the network's memory pool */
static void swap_NetHoldDelete(SwapCtx &x) {
    x.c->r[2] = 0x08E20000;
    x.callImport("sceKernelDeleteFpl", x.at<uint32_t>(kNetHold), A(x, 1), A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7));
}
REG(NetHoldDelete, false, nullptr)

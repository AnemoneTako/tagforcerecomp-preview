/* BOOT swaps: wrappers that pass the call straight on to another function (often setting one argument first), and a few
 * one-line reads and stores of engine settings (see small.h, README.md). The arguments and the result pass through unchanged. */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
void regions_word(uint32_t addr, Regions &out) { out.push_back({addr, 4}); }
}  // namespace

/* passes the call on to another BOOT function with the same arguments */
#define PASS(Name, target)                                                                                               \
    static void swap_##Name(SwapCtx &x) { x.callLocal(target, A(x, 0), A(x, 1), A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); } \
    static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, false, nullptr});
PASS(TmsFree, off(0x0880D2FC))                          /* 0882C0C8: frees a texture set (tms) through the general free step (0880D2FC) */
PASS(ModelMatrixDirty, off(0x08837060))                 /* 0882CDDC: marks a model's matrices as changed (08837060) */
/* 0882CE28: ends a model's stencil pass (mode 3): passes on to 088394BC with argument 1 = 3 */
static void swap_ModelStencilEnd(SwapCtx &x) { x.callLocal(off(0x088394BC), A(x, 0), 3, A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_ModelStencilEnd({"BOOT.ModelStencilEnd", MODULE, fn::ModelStencilEnd, swap_ModelStencilEnd, false, nullptr});
/* 0882EC04: builds a file path (no extra flag): passes on to 0882EC0C with argument 3 = 0 */
static void swap_FileMakePath(SwapCtx &x) { x.callLocal(off(0x0882EC0C), A(x, 0), A(x, 1), A(x, 2), 0, A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_FileMakePath({"BOOT.FileMakePath", MODULE, fn::FileMakePath, swap_FileMakePath, false, nullptr});
/* 0882F80C: closes a file: passes on to sceIoClose */
static void swap_FileClose(SwapCtx &x) { x.callImport("sceIoClose", A(x, 0), A(x, 1), A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_FileClose({"BOOT.FileClose", MODULE, fn::FileClose, swap_FileClose, false, nullptr});
PASS(ScriptSetFrame, off(0x0882FAC0))                   /* 0882FC8C: sets a script object's frame (0882FAC0) */
/* 08833530: finds an entry in a pack file (entry wanted): passes on to 08833430 with argument 2 = 1 */
static void swap_PackFindEntry(SwapCtx &x) { x.callLocal(off(0x08833430), A(x, 0), A(x, 1), 1, A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_PackFindEntry({"BOOT.PackFindEntry", MODULE, fn::PackFindEntry, swap_PackFindEntry, false, nullptr});
/* 08833538: finds an entry's data in a pack file: passes on to 08833430 with argument 2 = 0 */
static void swap_PackFindData(SwapCtx &x) { x.callLocal(off(0x08833430), A(x, 0), A(x, 1), 0, A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_PackFindData({"BOOT.PackFindData", MODULE, fn::PackFindData, swap_PackFindData, false, nullptr});
/* 08834D34: sets a GIM picture as the texture: passes on to 08834DF0 with argument 2 = 0 */
static void swap_GimSetTexture(SwapCtx &x) { x.callLocal(off(0x08834DF0), A(x, 0), A(x, 1), 0, A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_GimSetTexture({"BOOT.GimSetTexture", MODULE, fn::GimSetTexture, swap_GimSetTexture, false, nullptr});
PASS(MatrixFlush, off(0x0883599C))                      /* 08835DD4: sends the matrix stack to the graphics chip (0883599C) */
PASS(RandomNext, off(0x0880FFA8))                       /* 0883CD5C: the next random number (0880FFA8) */
PASS(CardIsAttribute9, off(0x0884C1BC))                 /* 0883DE34: whether a card has attribute 9 (0884C1BC) */
PASS(FontTextToWide, off(0x08819660))                   /* 08843D98: converts text to wide characters (08819660) */
PASS(CardIndexFromId, off(0x0884B43C))                  /* 0884B434: a card's index from its id (0884B43C) */
/* 0884E7EC: free space in the movie reader's ring buffer: passes on to sceMpegRingbufferAvailableSize with argument 0 = the word at +8 of argument 0 */
static void swap_MovieReaderFree(SwapCtx &x) { x.callImport("sceMpegRingbufferAvailableSize", x.at<uint32_t>(x.arg(0) + 8), A(x, 1), A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_MovieReaderFree({"BOOT.MovieReaderFree", MODULE, fn::MovieReaderFree, swap_MovieReaderFree, false, nullptr});
PASS(ModulesNoneLoading, off(0x08856F7C))               /* 0884EF9C: whether no module is loading (08856F7C) */
/* 0884F08C: plays a movie with the default setting (32): passes on to 0884F094 with argument 3 = 32 */
static void swap_MoviePlayDefault(SwapCtx &x) { x.callLocal(off(0x0884F094), A(x, 0), A(x, 1), A(x, 2), 32, A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_MoviePlayDefault({"BOOT.MoviePlayDefault", MODULE, fn::MoviePlayDefault, swap_MoviePlayDefault, false, nullptr});
/* 08850838: moves the movie file's read position: passes on to sceIoLseek with argument 0 = the first word of argument 0 */
static void swap_MovieSeek(SwapCtx &x) { x.callImport("sceIoLseek", x.at<uint32_t>(x.arg(0) + 0), A(x, 1), A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_MovieSeek({"BOOT.MovieSeek", MODULE, fn::MovieSeek, swap_MovieSeek, false, nullptr});
/* 08850BF8: sets the movie's event flag: passes on to sceKernelSetEventFlag with argument 0 = the first word of argument 0 */
static void swap_MovieSetEvent(SwapCtx &x) { x.callImport("sceKernelSetEventFlag", x.at<uint32_t>(x.arg(0) + 0), A(x, 1), A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_MovieSetEvent({"BOOT.MovieSetEvent", MODULE, fn::MovieSetEvent, swap_MovieSetEvent, false, nullptr});
PASS(SystemFrameWait, off(0x0883BF24))                  /* 08856B08: waits for the next frame (0883BF24) */
PASS(SoundSequenceEntry, off(0x0885BD70))               /* 0885ECF0: a sound sequence entry (0885BD70) */
/* 0886324C: music command 3: passes on to 0885F86C with argument 1 = 1 */
static void swap_MusicCommand3(SwapCtx &x) { x.callLocal(off(0x0885F86C), A(x, 0), 1, A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_MusicCommand3({"BOOT.MusicCommand3", MODULE, fn::MusicCommand3, swap_MusicCommand3, false, nullptr});
/* 088632A0: plays a sound effect at a position: passes on to 0885E0F0 with argument 2 = 0 */
static void swap_EffectPlayAt(SwapCtx &x) { x.callLocal(off(0x0885E0F0), A(x, 0), A(x, 1), 0, A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_EffectPlayAt({"BOOT.EffectPlayAt", MODULE, fn::EffectPlayAt, swap_EffectPlayAt, false, nullptr});
/* 088632E8: stops the music at once: passes on to 0885E668 with argument 1 = 0 */
static void swap_MusicStop(SwapCtx &x) { x.callLocal(off(0x0885E668), A(x, 0), 0, A(x, 2), A(x, 3), A(x, 4), A(x, 5), A(x, 6), A(x, 7)); }
static SwapReg reg_MusicStop({"BOOT.MusicStop", MODULE, fn::MusicStop, swap_MusicStop, false, nullptr});
PASS(MusicFadeOut, off(0x0885E668))                     /* 088632F0: fades the music out (0885E668) */
PASS(SoundCountMusic, off(0x0885EC40))                  /* 08863370: how many music tracks there are (0885EC40) */
PASS(SoundCountEffects, off(0x0885EC98))                /* 08863378: how many sound effects there are (0885EC98) */
PASS(MusicSetPan, off(0x0885E2B8))                      /* 08863380: sets the music's left/right balance (0885E2B8) */
PASS(MusicSetVolume, off(0x0885E250))                   /* 08863388: sets the music's volume (0885E250) */
PASS(MusicQuery, off(0x0885EDCC))                       /* 08863390: asks about the music (0885EDCC) */
PASS(MusicStatus, off(0x0885EBB0))                      /* 08863398: the music's status (0885EBB0) */
PASS(SoundSequenceWord, off(0x0885ECF0))                /* 088633A0: a halfword of a sound sequence (0885ECF0) */
PASS(SoundBaseId, off(0x0885ECF8))                      /* 088633A8: the first sound id (0885ECF8) */
PASS(NetGetParam, off(0x088691BC))                      /* 08867334: a network setting (088691BC) */
PASS(NetSetState, off(0x088669D8))                      /* 088674A8: sets the network state (088669D8) */

/* 0880CEC4: the C library's number format details (a fixed table) */
static void swap_LocaleInfo(SwapCtx &x) { x.ret(kLocaleInfo); }
static SwapReg reg_LocaleInfo({"BOOT.LocaleInfo", MODULE, fn::LocaleInfo, swap_LocaleInfo, false, nullptr});
/* 08820E14 / 08820E20: the screen effect's setting, read and stored */
static void swap_PostEffectGet(SwapCtx &x) { x.ret(x.at<uint32_t>(kPostEffectParam)); }
static SwapReg reg_PostEffectGet({"BOOT.PostEffectGet", MODULE, fn::PostEffectGet, swap_PostEffectGet, false, nullptr});
static void swap_PostEffectSet(SwapCtx &x) { x.c->r[3] = 0x08900000; x.at<uint32_t>(kPostEffectParam) = x.arg(0); }
static SwapReg reg_PostEffectSet({"BOOT.PostEffectSet", MODULE, fn::PostEffectSet, swap_PostEffectSet, false,
                                  [](SwapCtx &, Regions &out) { regions_word(kPostEffectParam, out); }});
/* 0882ABD4 / 0882ABE0: the current camera, cleared and read */
static void swap_CameraClear(SwapCtx &x) { x.c->r[3] = 0x08900000; x.at<uint32_t>(kCamera) = 0; }
static SwapReg reg_CameraClear({"BOOT.CameraClear", MODULE, fn::CameraClear, swap_CameraClear, false,
                               [](SwapCtx &, Regions &out) { regions_word(kCamera, out); }});
static void swap_CameraGet(SwapCtx &x) { x.ret(x.at<uint32_t>(kCamera)); }
static SwapReg reg_CameraGet({"BOOT.CameraGet", MODULE, fn::CameraGet, swap_CameraGet, false, nullptr});

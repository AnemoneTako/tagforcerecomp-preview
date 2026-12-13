/* BOOT swaps: functions that read or store one engine setting (a word at a fixed address), give the address of an engine block,
 * or do a short step and pass the call on (see small.h, README.md). Each leaves r2/r3 as the game's code does. */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
void regions_word(uint32_t addr, Regions &out) { out.push_back({addr, 4}); }
void regions_first(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 0x80}); }
void regions_second(SwapCtx &x, Regions &out) { out.push_back({x.arg(1), 0x80}); }
}  // namespace

/* the word at a fixed address (r2) */
#define GET(Name, address)                                                                                               \
    static void swap_##Name(SwapCtx &x) { x.ret(x.at<uint32_t>(address)); }                                              \
    static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, true, nullptr});
/* the address of an engine block (r2) */
#define BLOCK(Name, address)                                                                                             \
    static void swap_##Name(SwapCtx &x) { x.ret(address); }                                                               \
    static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, true, nullptr});
/* stores a value at a fixed address; r3 is left holding the address's upper half, as in the game's code */
#define SET(Name, address, high, value)                                                                                  \
    static void swap_##Name(SwapCtx &x) { x.c->r[3] = (high); x.at<uint32_t>(address) = (value); }                       \
    static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, false,                                       \
                               [](SwapCtx &, Regions &out) { regions_word(address, out); }});

SET(TextureLookupSet, kTextureLookupSet, 0x08900000, x.arg(0))/* 0882B318: stores the texture set lookup (camera.c area) */
SET(ScriptHoldSet, kScriptHoldSet, 0x08900000, x.arg(0))/* 0882FCC8: stores the script "hold" object */
SET(ScriptHoldClear, kScriptHoldClear, 0x08900000, 0)/* 0882FD6C: clears the script "hold" object */
BLOCK(GraphicsState, kGraphicsState)                /* 088340D4: the graphics state block */
SET(GraphicsSetFrameRate, kGraphicsSetFrameRate, 0x08900000, x.arg(0))/* 088340E0: stores the frame rate setting */
GET(VideoMemorySize, kVideoMemorySize)              /* 088357AC: the video memory size in use */
GET(MatrixMode, kMatrixMode)                        /* 08836614: the matrix mode */
BLOCK(PadState, kPadState)                          /* 08838B6C: the controller state block */
SET(DrawListSetMode, kDrawListSetMode, 0x08900000, x.arg(0))/* 08838D9C: stores the draw list mode */
SET(DrawListSetBase, kDrawListSetBase, 0x08900000, x.arg(0))/* 088391DC: stores the current draw list start */
GET(DrawListBase, kDrawListBase)                    /* 088391E8: the current draw list start */
GET(DrawListLayer, kDrawListLayer)                  /* 08839214: the current draw layer */
GET(DrawListFlag, kDrawListFlag)                    /* 08839220: the draw list flag */
BLOCK(SystemInfo, kSystemInfo)                      /* 0883CC7C: the system information block */
SET(FrameCounterReset, kFrameCounterReset, 0x08A60000, 0)/* 0883CD44: resets the frame counter */
GET(FrameCounter, kFrameCounter)                    /* 0883CD50: the frame counter */
SET(SystemValueSetA, kSystemValueSetA, 0x08A60000, x.arg(0))/* 0883CE54: stores system value A */
GET(SystemValueA, kSystemValueA)                    /* 0883CE60: system value A */
SET(SystemValueSetB, kSystemValueSetB, 0x08A60000, x.arg(0))/* 0883CE6C: stores system value B */
GET(SystemValueB, kSystemValueB)                    /* 0883CE78: system value B */
SET(SystemValueSetC, kSystemValueSetC, 0x08A60000, x.arg(0))/* 0883CE84: stores system value C */
GET(SystemValueC, kSystemValueC)                    /* 0883CE90: system value C */
SET(SystemValueSetD, kSystemValueSetD, 0x08A60000, x.arg(0))/* 0883CE9C: stores system value D */
GET(SystemValueD, kSystemValueD)                    /* 0883CEA8: system value D */
SET(RandomSetState, kRandomSetState, 0x08A60000, x.arg(0))/* 0883D64C: stores the random number state */
BLOCK(SystemPack, kSystemPack)                      /* 0883D68C: the system pack data */
BLOCK(SystemSaveState, kSystemSaveState)            /* 0883D698: the system save state block */
BLOCK(GameState, kGameState)                        /* 0883F4EC: the game state block */
BLOCK(GameState2, kGameState2)                      /* 0883F814: the second game state block */
BLOCK(CardEmptyText, kCardEmptyText)                /* 0884B4AC: the empty card text */
SET(MovieSetVolume, kMovieSetVolume, 0x088F0000, x.arg(0))/* 08850470: stores the movie sound volume */

/* 0882B090 (light, colour): stores the ambient light colour, then passes on to 0883A984 (r2 left holding 0x08900000 first) */
static void swap_LightSetAmbient(SwapCtx &x) {
    x.c->r[2] = 0x08900000;
    x.at<uint32_t>(kLightAmbient) = x.arg(1);
    x.callLocal(off(0x0883A984), x.arg(0), x.arg(1), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
static SwapReg reg_LightSetAmbient({"BOOT.LightSetAmbient", MODULE, fn::LightSetAmbient, swap_LightSetAmbient, false,
                                    [](SwapCtx &, Regions &out) { regions_word(kLightAmbient, out); }});

/* 0882C0BC (size): reserves memory for a texture set: passes on to 0880D104 with 16 (the alignment) and the size */
static void swap_TmsAlloc(SwapCtx &x) { x.callLocal(off(0x0880D104), 16, x.arg(0), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7)); }
static SwapReg reg_TmsAlloc({"BOOT.TmsAlloc", MODULE, fn::TmsAlloc, swap_TmsAlloc, false, nullptr});

/* 0882C7BC (model, value): stores a model's value at +52 and clears +56 */
static void swap_ModelSetTgma(SwapCtx &x) { x.at<uint32_t>(x.arg(0) + 52) = x.arg(1); x.at<uint32_t>(x.arg(0) + 56) = 0; }
static SwapReg reg_ModelSetTgma({"BOOT.ModelSetTgma", MODULE, fn::ModelSetTgma, swap_ModelSetTgma, false, regions_first});

/* 0882D404 (a, model): ends a model's outline pass: clears the model's +84 and answers the first argument */
static void swap_ModelOutlineEnd(SwapCtx &x) { x.at<uint32_t>(x.arg(1) + 84) = 0; x.ret(x.arg(0)); }
static SwapReg reg_ModelOutlineEnd({"BOOT.ModelOutlineEnd", MODULE, fn::ModelOutlineEnd, swap_ModelOutlineEnd, false, regions_second});

/* 0882E9B4: reads a file: passes on to 0882E9D8 with the fourth argument moved to the fifth and 0 in its place */
static void swap_FileReadSimple(SwapCtx &x) { x.callLocal(off(0x0882E9D8), x.arg(0), x.arg(1), x.arg(2), 0, x.arg(3), x.arg(5), x.arg(6), x.arg(7)); }
static SwapReg reg_FileReadSimple({"BOOT.FileReadSimple", MODULE, fn::FileReadSimple, swap_FileReadSimple, false, nullptr});

/* 0882F2CC (a, b): compares two file entries by their first words: passes on to 08810FD0 */
static void swap_FileCompareSector(SwapCtx &x) {
    x.callLocal(off(0x08810FD0), x.at<uint32_t>(x.arg(0)), x.at<uint32_t>(x.arg(1)), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
static SwapReg reg_FileCompareSector({"BOOT.FileCompareSector", MODULE, fn::FileCompareSector, swap_FileCompareSector, false, nullptr});

/* 08834C80 (picture): clears a GIM picture's +8 and +12 */
static void swap_GimReset(SwapCtx &x) { x.at<uint32_t>(x.arg(0) + 8) = 0; x.at<uint32_t>(x.arg(0) + 12) = 0; }
static SwapReg reg_GimReset({"BOOT.GimReset", MODULE, fn::GimReset, swap_GimReset, false, regions_first});

/* 08835D34 (a): sends the matrices with the current matrix mode: passes on to 08835918 */
static void swap_MatrixCommit(SwapCtx &x) {
    x.c->r[2] = 0x08900000;
    x.callLocal(off(0x08835918), x.arg(0), x.at<uint32_t>(kMatrixMode), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
static SwapReg reg_MatrixCommit({"BOOT.MatrixCommit", MODULE, fn::MatrixCommit, swap_MatrixCommit, false, nullptr});

/* 0883BF24: wakes the main script thread */
static void swap_ScriptWakeMain(SwapCtx &x) {
    x.c->r[2] = 0x08900000;
    x.callImport("sceKernelWakeupThread", x.at<uint32_t>(kScriptMainThread), x.arg(1), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
static SwapReg reg_ScriptWakeMain({"BOOT.ScriptWakeMain", MODULE, fn::ScriptWakeMain, swap_ScriptWakeMain, false, nullptr});

/* 08843D8C: resets the text converter's state: enters the C library's converter (08819924) with two zeros */
static void swap_FontTextReset(SwapCtx &x) { x.callLocal(off(0x08819924), 0, 0, x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7)); }
static SwapReg reg_FontTextReset({"BOOT.FontTextReset", MODULE, fn::FontTextReset, swap_FontTextReset, false, nullptr});

/* 0884E758 / 0885141C (object, state): store the movie reader's (+4) or picture's (+32) state; answer 0 */
static void swap_MovieReaderSetState(SwapCtx &x) { x.at<uint32_t>(x.arg(0) + 4) = x.arg(1); x.ret(0); }
static SwapReg reg_MovieReaderSetState({"BOOT.MovieReaderSetState", MODULE, fn::MovieReaderSetState, swap_MovieReaderSetState, false, regions_first});
static void swap_MoviePictureSetState(SwapCtx &x) { x.at<uint32_t>(x.arg(0) + 32) = x.arg(1); x.ret(0); }
static SwapReg reg_MoviePictureSetState({"BOOT.MoviePictureSetState", MODULE, fn::MoviePictureSetState, swap_MoviePictureSetState, false, regions_first});

/* 08850A9C (a, movie): the movie's screen refresh handler: sets the value 3 (bits 0 and 1) in the movie's event flag (+4) */
static void swap_MovieVblankHandler(SwapCtx &x) {
    x.callImport("sceKernelSetEventFlag", x.at<uint32_t>(x.arg(1) + 4), 3, x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
static SwapReg reg_MovieVblankHandler({"BOOT.MovieVblankHandler", MODULE, fn::MovieVblankHandler, swap_MovieVblankHandler, false, nullptr});

/* 08851430 (picture): clears all bits of the picture's event flag (+4) */
static void swap_MovieClearDelay(SwapCtx &x) {
    x.callImport("sceKernelClearEventFlag", x.at<uint32_t>(x.arg(0) + 4), 0, x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
static SwapReg reg_MovieClearDelay({"BOOT.MovieClearDelay", MODULE, fn::MovieClearDelay, swap_MovieClearDelay, false, nullptr});

/* BOOT swaps: a fifth set of short call chains: font flag bits, module step pairs, matrix copies, text
 * matches, C library stream helpers and small checks (see small.h, README.md). */
#include "small.h"

#define MODULE "BOOT"
using namespace boot;

namespace {
uint32_t A(SwapCtx &x, int i) { return x.arg(i); }
uint32_t &W(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(address); }
uint32_t R(SwapCtx &x, int n) { return x.c->r[n]; }
uint16_t H(SwapCtx &x, uint32_t address) { return x.at<uint16_t>(address); }

void open(SwapCtx &x, uint32_t size, uint32_t raSlot, int keepSlot = -1, uint32_t keep = 0) {
    x.c->r[29] -= size; W(x, x.c->r[29] + raSlot) = x.c->r[31];
    if (keepSlot >= 0) { W(x, x.c->r[29] + keepSlot) = x.c->r[16]; x.c->r[16] = keep; }
}
void close(SwapCtx &x, uint32_t size, uint32_t raSlot, int keepSlot = -1) {
    x.c->r[31] = W(x, x.c->r[29] + raSlot);
    if (keepSlot >= 0) x.c->r[16] = W(x, x.c->r[29] + keepSlot);
    x.c->r[29] += size;
}
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) {
    x.callLocal(target, a0, a1, a2, a3, R(x, 8), R(x, 9), R(x, 10), R(x, 11));
    return x.c->r[2];
}
uint32_t go(SwapCtx &x, uint32_t target) { return go(x, target, R(x, 4), R(x, 5), R(x, 6), R(x, 7)); }
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0) { return go(x, target, a0, R(x, 5), R(x, 6), R(x, 7)); }
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1) { return go(x, target, a0, a1, R(x, 6), R(x, 7)); }
uint32_t go(SwapCtx &x, uint32_t target, uint32_t a0, uint32_t a1, uint32_t a2) { return go(x, target, a0, a1, a2, R(x, 7)); }

const uint32_t tStrCopy = off(0x0881128C), tStrAdd = off(0x0881106C), tTextCompare = off(0x08844EE0),
               tQuery = off(0x0881F7C0), tColourA = off(0x0883B578), tColourB = off(0x0883B5D0), tColourC = off(0x088392D4),
               tSaveBase = off(0x0883D698), tSoundName = off(0x08863938), tScriptFindA = off(0x08833530),
               tScriptFindB = off(0x08833538), tScriptRun = off(0x088338A8), tFontSize = off(0x088479D4),
               tRateSource = off(0x088340D4), tModuleA = off(0x088569A8), tModuleB = off(0x08856A24),
               tGpuFlush = off(0x08838E50), tGpuKick = off(0x0883BC14), tStreamClose = off(0x0880C8EC),
               tTexture = off(0x08839098), tFontPendingStep = off(0x088478FC), tMemSet = off(0x0880E140),
               tScriptOwner = off(0x0883D68C), tScriptMake = off(0x08833540), tCardRecord = off(0x0884B4F8);
const uint32_t tScriptSlotRoutine = 0x08873240;  /* passed as a value: a raw guest address */
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- text and names --- */
/* 0886733C (n, to): copies the name of network entry n (6 bytes each, names from +192) to to */
static void swap_NetEntryNameCopy(SwapCtx &x) {
    const uint32_t n = A(x, 0), to = A(x, 1);
    x.c->r[3] = n * 6; x.c->r[2] = 0x08E26F38 + x.c->r[3];
    x.callLocal(tStrCopy, to, x.c->r[2] + 192, R(x, 6), R(x, 7), R(x, 8), R(x, 9), R(x, 10), R(x, 11));
}
REG(NetEntryNameCopy, false, nullptr)
/* 08844E88 / 08844EB4 (text): whether the text starts with a fixed word (compared up to a length) */
#define TEXTMATCH(Name, word, length)                                                                                    \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        open(x, 16, 12);                                                                                                 \
        const uint32_t r = go(x, tTextCompare, A(x, 0), (word), (length));                                               \
        x.c->r[2] = r == 0;                                                                                              \
        close(x, 16, 12);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
TEXTMATCH(TextIsMatchA, 0x088ED1FC, 47)
TEXTMATCH(TextIsMatchB, 0x088ED25C, 10)
/* 088639D4 (to): builds a sound name: a fixed start, then a generated part added on */
static void swap_SoundNameBuild(SwapCtx &x) {
    const uint32_t to = A(x, 0);
    open(x, 48, 12, 8, to);
    go(x, tStrCopy, to, 0x088EEFF8);
    go(x, tSoundName, x.c->r[29] + 16);
    go(x, tStrAdd, to, x.c->r[29] + 16);
    close(x, 48, 12, 8);
}
REG(SoundNameBuild, false, nullptr)

/* --- queries that answer through a stack word --- */
/* 0881F914 / 0881F980 / 0881F9B8 (a): asks one value with the answer word given in a different place; 0 on error */
#define QUERYWORD(Name, slot)                                                                                            \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t a = A(x, 0);                                                                                      \
        open(x, 32, 16);                                                                                                 \
        const uint32_t sp = x.c->r[29];                                                                                  \
        x.c->r[8] = 0; x.c->r[9] = (slot) == 5 ? sp : 0;                                                                 \
        const uint32_t r = go(x, tQuery, a, 0, (slot) == 2 ? sp : 0, (slot) == 3 ? sp : 0);                              \
        x.c->r[4] = (int32_t)r < 0;                                                                                      \
        x.c->r[2] = x.c->r[4] ? 0 : W(x, sp);                                                                            \
        close(x, 32, 16);                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
QUERYWORD(QueryWordA, 5)
QUERYWORD(QueryWordB, 2)
QUERYWORD(QueryWordC, 3)

/* --- chains --- */
/* 0882CDE4 (a): three set-up steps, each passing on the last answer */
static void swap_ColourSetupChain(SwapCtx &x) {
    open(x, 16, 12);
    const uint32_t r1 = go(x, tColourA, A(x, 0), 1, 255, 255);
    const uint32_t r2 = go(x, tColourB, r1, 0, 0, 2);
    go(x, tColourC, r2, 3);
    close(x, 16, 12);
}
REG(ColourSetupChain, false, nullptr)
/* 08840200 (n): the save base plus 19452, plus n records of 348 bytes */
static void swap_SaveRecordAt(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12, 8, n);
    const uint32_t base = go(x, tSaveBase);
    const int64_t p = (int64_t)(int32_t)n * 348;
    x.c->lo = (uint32_t)p; x.c->hi = (uint32_t)(p >> 32);
    x.c->r[3] = x.c->lo; x.c->r[2] = base + x.c->r[3] + 19452;
    close(x, 16, 12, 8);
}
REG(SaveRecordAt, false, nullptr)
/* 0883393C / 08833974 (a): finds a script and runs it with a; -1 when none is found */
#define SCRIPTFINDRUN(Name, find)                                                                                        \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t a = A(x, 0);                                                                                      \
        open(x, 16, 12, 8, a);                                                                                           \
        const uint32_t s = go(x, find);                                                                                  \
        if (s == 0) x.c->r[2] = 0xFFFFFFFF;                                                                              \
        else go(x, tScriptRun, a, s);                                                                                    \
        close(x, 16, 12, 8);                                                                                             \
    }                                                                                                                    \
    REG(Name, false, nullptr)
SCRIPTFINDRUN(ScriptFindRunA, tScriptFindA)
SCRIPTFINDRUN(ScriptFindRunB, tScriptFindB)
/* 088416B0 (obj, v): clears a 76-byte script slot, makes its script and stores v */
static void swap_ScriptSlotInit(SwapCtx &x) {
    const uint32_t obj = A(x, 0), v = A(x, 1);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[16] = v; x.c->r[17] = obj;
    go(x, tMemSet, obj, 0, 76);
    const uint32_t owner = go(x, tScriptOwner);
    W(x, obj + 68) = go(x, tScriptMake, owner, tScriptSlotRoutine, 0);
    W(x, obj + 72) = v;
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(ScriptSlotInit, false, nullptr)
/* 0885596C: whether all four module ready words are set */
static void swap_ModuleAllLoaded(SwapCtx &x) {
    const uint32_t first = (W(x, kModuleFlags) == 0) | (W(x, kModuleFlags + 16) == 0);
    x.c->r[4] = first; x.c->r[3] = first | (W(x, kModuleFlags + 20) == 0);
    x.ret((x.c->r[3] | (W(x, kModuleFlags + 28) == 0)) == 0);
}
REG(ModuleAllLoaded, true, nullptr)
/* 08855774..08855918 (a, b, c, d): two module steps; the first takes kind K, the second its answer */
#define MODULEPAIR(Name, kind)                                                                                           \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t a = A(x, 0), b = A(x, 1), c3 = A(x, 2), d = A(x, 3);                                              \
        x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[18];                         \
        W(x, x.c->r[29] + 4) = x.c->r[17]; W(x, x.c->r[29]) = x.c->r[16];                                                \
        x.c->r[16] = d; x.c->r[18] = b; x.c->r[17] = c3;                                                                 \
        const uint32_t r = go(x, tModuleA, a, b, c3, (kind));                                                            \
        go(x, tModuleB, r, b + 12, c3 + 1, d);                                                                           \
        x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[18] = W(x, x.c->r[29] + 8);                                           \
        x.c->r[17] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 16;                              \
    }                                                                                                                    \
    REG(Name, false, nullptr)
MODULEPAIR(ModulePairStep0, 0)
MODULEPAIR(ModulePairStep1, 1)
MODULEPAIR(ModulePairStep2, 2)
MODULEPAIR(ModulePairStep3, 3)
MODULEPAIR(ModulePairStep4, 4)
MODULEPAIR(ModulePairStep5, 5)
/* 08838BF8: sets the pad repeat delays from a rate: rate * 30 / 60 and rate * 8 / 60 */
static void swap_PadRepeatFromRate(SwapCtx &x) {
    open(x, 16, 12);
    const uint32_t src = go(x, tRateSource);
    const uint32_t rate = W(x, src + 4);
    x.c->r[6] = rate; x.c->r[5] = 60;
    const int32_t first = (int32_t)(rate * 30), second = (int32_t)(rate << 3);
    x.at<uint8_t>(kPadRepeat + 1) = (uint8_t)(uint32_t)(first / 60);
    x.c->lo = (uint32_t)(second / 60); x.c->hi = (uint32_t)(second % 60);
    x.c->r[4] = x.c->lo; x.c->r[3] = 0x08900000; x.at<uint8_t>(kPadRepeat) = (uint8_t)x.c->r[4];
    close(x, 16, 12);
}
REG(PadRepeatFromRate, false, [](SwapCtx &, Regions &out) { out.push_back({kPadRepeat, 2}); })
/* 08838DA8 (p): stores a GPU command (kind 4) and value from p, flushes, clears the third word and kicks it off */
static void swap_GpuCommandSet(SwapCtx &x) {
    const uint32_t p = A(x, 0);
    open(x, 16, 12);
    x.c->r[5] = (W(x, p) & 0x0FFFFFFF) | 0x40000000; W(x, kGpuCommand) = x.c->r[5];
    x.c->r[3] = W(x, p + 4); W(x, kGpuCommand + 4) = x.c->r[3];
    x.c->r[2] = 0x08900000;
    go(x, tGpuFlush, 0);
    x.c->r[2] = 0x08900000; W(x, kGpuCommand + 8) = 0;
    go(x, tGpuKick);
    x.c->r[2] = 1;
    close(x, 16, 12);
}
REG(GpuCommandSet, false, nullptr)
/* 0884B7EC (card): a 9-bit field of the card's record times 10, or 0 when the field is 511 (none) */
static void swap_CardFieldTimes10(SwapCtx &x) {
    open(x, 16, 12);
    const uint32_t rec = go(x, tCardRecord);
    x.c->r[3] = (W(x, rec) << 10) >> 23;
    x.c->r[2] = x.c->r[3] != 511 ? x.c->r[3] * 10 : 0;
    close(x, 16, 12);
}
REG(CardFieldTimes10, false, nullptr)

/* --- font (the font block's flag halfword at +0x50C40, sizes and texture) --- */
#define FONTBIT(Name, bit)                                                                                               \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t on = A(x, 0), font = W(x, kFont), flags = font + 0x50C40;                                        \
        x.c->r[6] = font; x.c->r[3] = font + 0x50000;                                                                    \
        x.c->r[5] = H(x, flags) & (0xFFFFu & ~(uint32_t)(bit)); x.at<uint16_t>(flags) = (uint16_t)x.c->r[5];             \
        if (on != 0) { x.c->r[4] = H(x, flags) | (bit); x.at<uint16_t>(flags) = (uint16_t)x.c->r[4]; }                   \
    }                                                                                                                    \
    REG(Name, false, [](SwapCtx &x, Regions &out) { out.push_back({x.at<uint32_t>(kFont) + 0x50C40, 2}); })
FONTBIT(FontFlagBit0, 0x1)
FONTBIT(FontFlagBit1, 0x2)
FONTBIT(FontFlagBit2, 0x4)
FONTBIT(FontFlagBit3, 0x8)
FONTBIT(FontFlagBit14, 0x4000)
FONTBIT(FontFlagBit15, 0x8000)
/* 0884479C (size): stores the font size and the matching step answer; answers the size */
static void swap_FontSizeSet(SwapCtx &x) {
    const uint32_t size = A(x, 0), font = W(x, kFont);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[16] = font; x.c->r[17] = size;
    x.c->r[2] = font + 0x50000; W(x, font + 0x50C14) = size;
    const uint32_t r = go(x, tFontSize, size);
    x.c->r[3] = font + 0x50000; W(x, font + 0x50C48) = r;
    x.c->r[2] = size;
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(FontSizeSet, false, [](SwapCtx &x, Regions &out) {
    out.push_back({x.at<uint32_t>(kFont) + 0x50C14, 4}); out.push_back({x.at<uint32_t>(kFont) + 0x50C48, 4}); })
/* 08844300 (t): sets the font texture from t, then passes it through the size step */
static void swap_FontTextureSet(SwapCtx &x) {
    const uint32_t font = W(x, kFont);
    open(x, 16, 12, 8, font);
    x.c->r[2] = 0x088F0000;
    const uint32_t tex = go(x, tTexture, A(x, 0), 0);
    x.c->r[3] = font + 0x50000; W(x, font + 0x50C20) = tex; x.c->r[2] = font + 0x50000;
    const uint32_t r = go(x, tFontPendingStep, tex, W(x, font + 0x50C14));
    x.c->r[3] = font + 0x50000; W(x, font + 0x50C20) = r;
    close(x, 16, 12, 8);
}
REG(FontTextureSet, false, [](SwapCtx &x, Regions &out) { out.push_back({x.at<uint32_t>(kFont) + 0x50C20, 4}); })
/* 088486AC (.., n): moves the font's word pointer on by n bytes rounded up to words (at least one word) */
static void swap_FontReserveWords(SwapCtx &x) {
    const uint32_t n = A(x, 1), font = W(x, kFont);
    x.c->r[6] = font;
    const uint32_t words = n != 0 ? (n + 3) >> 2 : 1;
    x.c->r[2] = W(x, font + 0x50C10); x.c->r[3] = font + 0x50000;
    x.c->r[4] = x.c->r[2] + (words << 2); W(x, font + 0x50C10) = x.c->r[4];
}
REG(FontReserveWords, false, [](SwapCtx &x, Regions &out) { out.push_back({x.at<uint32_t>(kFont) + 0x50C10, 4}); })

/* --- matrices --- */
/* 0881BDA8 (to, from): writes the 3x3 matrix turned on its side (rows become columns) */
static void swap_Mat3Transpose(SwapCtx &x) {
    const uint32_t to = A(x, 0), from = A(x, 1);
    uint32_t m[9];
    for (int i = 0; i < 9; i++) m[i] = W(x, from + i * 4);
    const int order[9] = {0, 3, 6, 1, 4, 7, 2, 5, 8};
    for (int i = 0; i < 9; i++) W(x, to + i * 4) = m[order[i]];
    x.c->r[8] = m[0]; x.c->r[9] = m[1]; x.c->r[10] = m[2]; x.c->r[11] = m[3]; x.c->r[12] = m[4];
    x.c->r[13] = m[5]; x.c->r[14] = m[6]; x.c->r[15] = m[7]; x.c->r[24] = m[8];
    x.ret(to);
}
REG(Mat3Transpose, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 36}); })
/* 0881BC34 (to, from): copies a 3x3 matrix (9 words); answers to */
static void swap_Mat3Copy(SwapCtx &x) {
    const uint32_t to = A(x, 0), from = A(x, 1);
    for (uint32_t i = 0; i < 32; i += 16) {
        x.c->r[3] = W(x, from + i); x.c->r[4] = W(x, from + i + 4); x.c->r[5] = W(x, from + i + 8); x.c->r[10] = W(x, from + i + 12);
        W(x, to + i) = x.c->r[3]; W(x, to + i + 4) = x.c->r[4]; W(x, to + i + 8) = x.c->r[5]; W(x, to + i + 12) = x.c->r[10];
    }
    W(x, to + 32) = W(x, from + 32);
    x.c->r[9] = to; x.c->r[6] = from + 32; x.c->r[7] = to + 32; x.c->r[8] = from + 32;
    x.ret(to);
}
REG(Mat3Copy, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 36}); })

/* --- C library streams --- */
/* 0880C13C (stream, a, b): sets up a stream record with its four routines and empty fields */
static void swap_LibcStreamInit(SwapCtx &x) {
    const uint32_t s = A(x, 0), a = A(x, 1), b = A(x, 2);
    W(x, s + 44) = 0x08810FA0; W(x, s + 32) = 0x08810E24;
    x.at<uint16_t>(s + 12) = (uint16_t)a; x.at<uint16_t>(s + 14) = (uint16_t)b;
    W(x, s + 36) = 0x08810E9C; W(x, s + 40) = 0x08810F28;
    for (uint32_t i : {0u, 4u, 8u, 16u, 20u, 24u}) W(x, s + i) = 0;
    W(x, s + 28) = s;
    x.c->r[3] = 0x08810E9C; x.ret(0x08810F28);
}
REG(LibcStreamInit, false, [](SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 48}); })
/* 08813390 (a, stream): closes the stream's buffer when it has one and empties both fields */
static void swap_LibcStreamDrop(SwapCtx &x) {
    const uint32_t s = A(x, 1);
    x.c->r[29] -= 16; W(x, x.c->r[29]) = x.c->r[16]; W(x, x.c->r[29] + 4) = x.c->r[31];
    x.c->r[16] = s; x.c->r[3] = 0;
    if (W(x, s + 8) == 0) { W(x, s + 4) = 0; x.c->r[2] = 0; }
    else {
        const uint32_t r = go(x, tStreamClose);
        W(x, s + 4) = 0; x.c->r[3] = r; W(x, s + 8) = 0; x.c->r[2] = r;
    }
    x.c->r[31] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 16;
}
REG(LibcStreamDrop, false, nullptr)

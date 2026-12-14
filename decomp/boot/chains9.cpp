/* BOOT swaps: a ninth set of short call chains: two-word GPU commands, sound object and slot lookups, save data
 * entries and flags, panel and text drawing chains (see small.h, README.md). */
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
/* the MIPS divide's rules, also for 0 and the one overflowing case */
void divide(SwapCtx &x, int32_t n, int32_t d) {
    if (d == 0) { x.c->lo = n < 0 ? 1u : 0xFFFFFFFFu; x.c->hi = (uint32_t)n; }
    else if (n == INT32_MIN && d == -1) { x.c->lo = 0x80000000u; x.c->hi = 0; }
    else { x.c->lo = (uint32_t)(n / d); x.c->hi = (uint32_t)(n % d); }
}

const uint32_t tGpuSend = off(0x08834A14), tSaveBase = off(0x0883D698), tSaveTable = off(0x0883F7D4),
               tGpuMode = off(0x0883646C), tGpuFlush = off(0x0883655C), tGpuRun = off(0x08835D34),
               tPanelPrep = off(0x08834D34), tPanelPick = off(0x08856144), tDrawA = off(0x0883967C),
               tSaveFlags = off(0x0883F0DC), tDrawFind = off(0x0883794C), tDrawStepA = off(0x08837CA4),
               tDrawStepB = off(0x08837DBC), tSoundBanks = off(0x0883F4EC), tSoundBankRun = off(0x088632A8),
               tTextCopy = off(0x0881128C), tEventBegin = off(0x088364F4), tEventRead = off(0x0882CC28),
               tEventEnd = off(0x08836190), tTextMode = off(0x08846A7C), tTextModeSet = off(0x08846B6C),
               tTextArea = off(0x08844F40), tTextModeBack = off(0x08846A64), tDrawOwner = off(0x0883599C),
               tDrawC = off(0x08839778), tMovieFind = off(0x08869364), tMovieOpen = off(0x08868000),
               tMovieSignal = off(0x088669D8);
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- GPU --- */
static void sendWords(SwapCtx &x, const uint32_t *words, uint32_t n) {
    const uint32_t a = A(x, 0);
    open(x, 32, 12);
    const uint32_t at = x.c->r[29] + 32 - 4 * n;
    for (uint32_t i = 0; i < 4 * n; i++) x.at<uint8_t>(at + i) = 0;
    for (uint32_t i = 0; i < n; i++) W(x, at + 4 * i) = words[i];
    go(x, tGpuSend, a, at, n);
    close(x, 32, 12);
}
/* (a, v): two words, the low 24 bits of v with the first kind and the top 8 bits with the second */
#define GPUSPLIT(Name, k1, k2)                                                                                           \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t v = A(x, 1), w[2] = {(v & 0xFFFFFF) | (uint32_t)(k1) << 24, (v >> 24) | (uint32_t)(k2) << 24};    \
        sendWords(x, w, 2);                                                                                              \
    }                                                                                                                    \
    REG(Name, false, nullptr)
GPUSPLIT(GpuPair5C5D, 0x5C, 0x5D)
GPUSPLIT(GpuPair5558, 0x55, 0x58)
GPUSPLIT(GpuPairE8E9, 0xE8, 0xE9)
/* 08832FB8 (r): runs r with GPU mode 0, then puts back the saved GPU state if there is one */
static void swap_GpuStateRestore(SwapCtx &x) {
    const uint32_t r = A(x, 0);
    open(x, 16, 12, 8, r);
    go(x, tGpuMode, 0);
    go(x, tGpuFlush);
    const uint32_t res = go(x, tGpuRun, r);
    x.c->r[16] = res;
    const uint32_t saved = W(x, kGpuSavedState);
    x.c->r[4] = saved;
    if (saved != 0xFFFFFFFF) { go(x, tGpuMode, saved); x.c->r[3] = 0xFFFFFFFF; W(x, kGpuSavedState) = 0xFFFFFFFF; }
    x.c->r[2] = res;
    close(x, 16, 12, 8);
}
REG(GpuStateRestore, false, [](SwapCtx &, Regions &out) { out.push_back({kGpuSavedState, 4}); })

/* --- sound --- */
/* 0885BD90 / 0885BDD4 (n): the address of sound object n's 16-byte entry / word n of the word table, or 0 */
static void swap_SoundObjectEntry16(SwapCtx &x) {
    const uint32_t n = A(x, 0), t = W(x, kSoundObjects);
    x.c->r[5] = t;
    if (t == 0) { x.ret(0); return; }
    x.c->r[3] = n & 0xFFFF;
    if (!(x.c->r[3] < W(x, kSoundObjectCount))) { x.ret(0); return; }
    x.c->r[3] <<= 4; x.ret(W(x, t + 24) + x.c->r[3]);
}
REG(SoundObjectEntry16, true, nullptr)
static void swap_SoundObjectWord(SwapCtx &x) {
    const uint32_t n = A(x, 0), t = W(x, kSoundObjects);
    x.c->r[5] = t;
    if (t == 0) { x.ret(0); return; }
    x.c->r[3] = n & 0xFFFF;
    if (!(x.c->r[3] < W(x, kSoundObjectCount))) { x.ret(0); return; }
    x.c->r[3] <<= 2; x.ret(W(x, W(x, t + 28) + x.c->r[3]));
}
REG(SoundObjectWord, true, nullptr)
/* 0885C038 (id): the sound slot (of 16) that is in use with this id, or 0 */
static void swap_SoundSlotFind(SwapCtx &x) {
    const uint32_t id = A(x, 0);
    for (uint32_t i = 0; i < 16; i++) {
        const uint32_t p = kSoundSlots + 16 * i;
        if ((x.at<int8_t>(p + 10) & 0x80) && W(x, p) == id) { x.c->r[5] = i; x.c->r[3] = id; x.ret(p); return; }
    }
    x.c->r[5] = 16; x.c->r[3] = 0; x.ret(0);
}
REG(SoundSlotFind, true, nullptr)
/* 088635D8 (n, b): runs sound bank n's routine with b when the bank has one, else answers 0 */
static void swap_SoundBankCall(SwapCtx &x) {
    const uint32_t n = A(x, 0), b = A(x, 1);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = n; x.c->r[16] = b;
    const uint32_t base = go(x, tSoundBanks);
    x.c->r[3] = n * 396;
    const uint32_t w = W(x, base + n * 396 + 300);
    x.c->r[4] = w;
    if (w != 0) go(x, tSoundBankRun, w, b);
    else x.c->r[2] = 0;
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(SoundBankCall, false, nullptr)

/* --- save data --- */
/* 0883E948 (i): one of three save halfwords (at +18734), or 0 */
static void swap_SaveTripleGetB(SwapCtx &x) {
    const uint32_t i = A(x, 0);
    open(x, 16, 12, 8, i);
    const uint32_t base = go(x, tSaveBase);
    if ((int32_t)i < 0) x.c->r[2] = 0;
    else {
        x.c->r[3] = (int32_t)i < 3;
        if (!x.c->r[3]) x.c->r[2] = 0;
        else { x.c->r[3] = i << 1; x.c->r[2] = H(x, x.c->r[3] + base + 18734); }
    }
    close(x, 16, 12, 8);
}
REG(SaveTripleGetB, false, nullptr)
/* 0883FE9C: the save table entry (2..151, 18 bytes each) with the highest count at +16 */
static void swap_SaveBestEntry(SwapCtx &x) {
    open(x, 16, 12);
    const uint32_t base = go(x, tSaveTable);
    uint32_t best = 2, most = 0;
    for (uint32_t i = 2; i < 152; i++) {
        const uint32_t v = H(x, base + i * 18 + 16);
        if ((int32_t)most < (int32_t)v) { most = v; best = i; }
    }
    x.c->r[4] = best; x.c->r[5] = most; x.c->r[6] = 152; x.c->r[3] = 0; x.c->r[2] = best;
    close(x, 16, 12);
}
REG(SaveBestEntry, false, nullptr)
/* 0883F2A0 (on): sets or clears bit 3 of the save flags byte */
static void swap_SaveFlagBit3Set(SwapCtx &x) {
    const uint32_t on = A(x, 0);
    open(x, 16, 12, 8, on);
    const uint32_t p = go(x, tSaveFlags);
    x.c->r[4] = on ? 8 : 0; x.c->r[5] = x.at<uint8_t>(p);
    x.c->r[3] = (x.c->r[5] & 0xFFFFFFF7) | x.c->r[4]; x.at<uint8_t>(p) = (uint8_t)x.c->r[3];
    close(x, 16, 12, 8);
}
REG(SaveFlagBit3Set, false, nullptr)

/* --- drawing --- */
/* 08853C60 / 08853CDC (a, b, c, d): prepares a panel, picks from a six-entry table and draws it */
#define PANELDRAW(Name, table)                                                                                           \
    static void swap_##Name(SwapCtx &x) {                                                                                \
        const uint32_t a = A(x, 0), b = A(x, 1), c3 = A(x, 2), d = A(x, 3);                                             \
        x.c->r[29] -= 32; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];                         \
        W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = b; x.c->r[16] = c3;                                              \
        const uint32_t slot = x.c->r[29] + 28;                                                                           \
        W(x, slot) = a;                                                                                                  \
        W(x, slot) = go(x, tPanelPrep, a, d);                                                                            \
        x.callLocal(tPanelPick, slot, (table), 6, b, c3, R(x, 9), R(x, 10), R(x, 11));                                   \
        const uint32_t pick = x.c->r[2];                                                                                 \
        x.c->r[3] = 0x800000;                                                                                            \
        x.callLocal(tDrawA, W(x, slot), 6, 0x800102, 6, 0, pick, R(x, 10), R(x, 11));                                    \
        W(x, slot) = x.c->r[2];                                                                                          \
        x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);        \
        x.c->r[29] += 32;                                                                                                \
    }                                                                                                                    \
    REG(Name, false, nullptr)
PANELDRAW(PanelDrawA, kPanelTableA)
PANELDRAW(PanelDrawB, kPanelTableB)
/* 08837404 (obj): marks the object's draw item, raises its level (up to 3) and runs two draw steps; answers 1 */
static void swap_DrawItemRaise(SwapCtx &x) {
    const uint32_t obj = A(x, 0);
    open(x, 16, 12, 8, obj);
    const uint32_t p = go(x, tDrawFind);
    x.c->r[6] = x.at<uint8_t>(p + 3); x.at<uint8_t>(p + 3) = (uint8_t)((x.c->r[6] & 0xFFFFFF7F) | 0x80);
    const uint32_t b = x.at<uint8_t>(obj + 4), up = (b & 3) + 1, lvl = (3 < (int32_t)up ? 3 : up) & 3;
    x.c->r[3] = lvl; x.c->r[5] = p;
    x.at<uint8_t>(obj + 4) = (uint8_t)((b & 0xFFFFFFFC) | lvl);
    go(x, tDrawStepA, obj);
    go(x, tDrawStepB, obj);
    x.c->r[2] = 1;
    close(x, 16, 12, 8);
}
REG(DrawItemRaise, false, nullptr)
/* 088563D0 (x0, y, w): sets the text area (in 1/64 units, from x0 to 480) with text mode 1, then restores the mode */
static void swap_TextAreaDraw(SwapCtx &x) {
    const uint32_t x0 = A(x, 0), y = A(x, 1), w = A(x, 2);
    x.c->r[29] -= 32; W(x, x.c->r[29] + 28) = x.c->r[31];
    for (int i = 0; i < 4; i++) W(x, x.c->r[29] + 24 - 4 * i) = x.c->r[19 - i];
    x.c->r[19] = x0; x.c->r[18] = y; x.c->r[17] = w;
    const uint32_t mode = go(x, tTextMode) & 0xFFFF;
    x.c->r[16] = mode;
    go(x, tTextModeSet, 1);
    x.c->r[2] = 480 - x0;
    go(x, tTextArea, x0 << 6, y << 6, (480 - x0) << 6, w);
    go(x, tTextModeBack, mode);
    x.c->r[31] = W(x, x.c->r[29] + 28);
    for (int i = 0; i < 4; i++) x.c->r[19 - i] = W(x, x.c->r[29] + 24 - 4 * i);
    x.c->r[29] += 32;
}
REG(TextAreaDraw, false, nullptr)
/* 08836878 (.., b, c, d, e, f, g): gets the drawing owner and passes it on with six values */
static void swap_DrawWithC(SwapCtx &x) {
    uint32_t v[6] = {A(x, 1), A(x, 2), A(x, 3), R(x, 8), R(x, 9), R(x, 10)};
    x.c->r[29] -= 32; W(x, x.c->r[29] + 28) = x.c->r[31];
    for (int i = 0; i < 6; i++) { W(x, x.c->r[29] + 24 - 4 * i) = x.c->r[21 - i]; x.c->r[21 - i] = v[i]; }
    const uint32_t owner = go(x, tDrawOwner);
    x.callLocal(tDrawC, owner, v[0], v[1], v[2], v[3], v[4], v[5], R(x, 11));
    x.c->r[31] = W(x, x.c->r[29] + 28);
    for (int i = 0; i < 6; i++) x.c->r[21 - i] = W(x, x.c->r[29] + 24 - 4 * i);
    x.c->r[29] += 32;
}
REG(DrawWithC, false, nullptr)

/* --- other --- */
/* 0883BEB8 (obj): notes obj as the current error context object (0 when it looks like a code address); answers 1 */
static void swap_ErrorContextSet(SwapCtx &x) {
    const uint32_t obj = A(x, 0);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    x.c->r[17] = obj; W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[16] = kErrorContext;
    go(x, tTextCopy, kPathBuffer, kErrorFormat);
    x.c->r[4] = W(x, obj); x.c->r[3] = x.c->r[4] & 0xFC000000; x.c->r[2] = 0x08000000;
    if (x.c->r[3] != 0x08000000) W(x, kErrorContext + 84) = obj;
    else { x.c->r[2] = x.c->r[31]; W(x, kErrorContext + 84) = 0; }
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[2] = 1; x.c->r[29] += 16;
}
REG(ErrorContextSet, false, [](SwapCtx &, Regions &out) { out.push_back({kErrorContext + 84, 4}); })
/* 08823FD4 (.., .., ev, kind): for kind 5, reads the event's data between begin and end steps and answers 2, else 0 */
static void swap_EventKind5Run(SwapCtx &x) {
    const uint32_t ev = A(x, 2), kind = A(x, 3);
    open(x, 80, 12, 8, ev + 16);
    if (kind != 5) x.c->r[2] = 0;
    else {
        go(x, tEventBegin);
        const uint32_t d = W(x, ev + 16);
        x.c->r[2] = d;
        go(x, tEventRead, W(x, d), x.c->r[29] + 16, W(x, ev + 20));
        go(x, tEventEnd, x.c->r[29] + 16);
        x.c->r[2] = 2;
    }
    close(x, 80, 12, 8);
}
REG(EventKind5Run, false, nullptr)
/* 088698C8: finds the movie, opens it and, when that worked, signals 10; answers the open result (0 with no movie) */
static void swap_MovieStartChain(SwapCtx &x) {
    open(x, 16, 12);
    W(x, x.c->r[29] + 8) = x.c->r[16];
    const uint32_t m = go(x, tMovieFind);
    x.c->r[16] = m;
    if (m != 0) {
        const uint32_t r = go(x, tMovieOpen, m);
        x.c->r[16] = r;
        if ((int32_t)r >= 0) go(x, tMovieSignal, 10);
        x.c->r[2] = r;
    }
    x.c->r[16] = W(x, x.c->r[29] + 8);
    close(x, 16, 12);
}
REG(MovieStartChain, false, nullptr)

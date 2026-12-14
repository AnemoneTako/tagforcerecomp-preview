/* BOOT swaps: an eleventh set of short call chains: save entry writers and defaults, system call wrappers that
 * note the error code, a sound cue start, a draw block reservation, card texts and an event transform (see small.h,
 * README.md). */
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

/* the MIPS unsigned divide's rules, also for 0 */
void divideU(SwapCtx &x, uint32_t n, uint32_t d) {
    if (d == 0) { x.c->lo = 0xFFFFFFFFu; x.c->hi = n; }
    else { x.c->lo = n / d; x.c->hi = n % d; }
}

const uint32_t tSaveMarks = off(0x0883F7F4), tSaveTripleC = off(0x0883E534), tKernelA = off(0x0880485C),
               tKernelB = off(0x08804624), tSaveStepA = off(0x0883F1F4), tSaveStepB = off(0x0883F480),
               tSaveStepC = off(0x0883F330), tSoundBankSet = off(0x08863120), tCueFind = off(0x0885F360),
               tCueStop = off(0x0885F1D8), tCuePlay = off(0x0885E320), tCueAfter = off(0x0885E554),
               tDrawReserve = off(0x0883922C), tDrawA = off(0x0883967C), tCardText = off(0x0884B648),
               tEventPrep = off(0x0882CC28), tEventApply = off(0x0881C494);

void save3(SwapCtx &x, uint32_t size, uint32_t a, uint32_t b) {
    x.c->r[29] -= size; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = a; x.c->r[16] = b;
}
void restore3(SwapCtx &x, uint32_t size) {
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += size;
}
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- save data --- */
/* 0883FF00 (i, v): when mark i is not set yet, sets it and stores v (8 bits) next to it */
static void swap_SaveMarkSet(SwapCtx &x) {
    const uint32_t i = A(x, 0), v = A(x, 1);
    save3(x, 16, i, v);
    const uint32_t p = go(x, tSaveMarks) + 2 * i;
    x.c->r[3] = i << 1; x.c->r[7] = p;
    const uint32_t b = x.at<uint8_t>(p); x.c->r[6] = b;
    x.c->r[3] = b & 1;
    if (x.c->r[3] == 0) {
        x.at<uint8_t>(p) = (uint8_t)((b & 0xFE) | 1);
        x.c->r[4] = (v & 0xFF) << 1;
        x.c->r[5] = H(x, p);
        x.c->r[3] = (x.c->r[5] & 0xFFFFFE01) | x.c->r[4];
        x.at<uint16_t>(p) = (uint16_t)x.c->r[3];
    }
    restore3(x, 16);
}
REG(SaveMarkSet, false, nullptr)
/* 0883E668 (k, v): stores v as value k (1, 2 or 3) of the third save triple */
static void swap_SaveTripleSetC(SwapCtx &x) {
    const uint32_t k = A(x, 0), v = A(x, 1);
    save3(x, 16, k, v);
    const uint32_t p = go(x, tSaveTripleC);
    if (k == 3) { x.c->r[3] = 3; W(x, p + 8) = v; }
    else if (k == 2) { x.c->r[3] = 2; W(x, p + 4) = v; }
    else { x.c->r[3] = 1; if (k == 1) W(x, p) = v; }
    restore3(x, 16);
}
REG(SaveTripleSetC, false, nullptr)
/* 0883D298: puts the default settings into the save data */
static void swap_SaveDefaultsSet(SwapCtx &x) {
    open(x, 16, 12);
    go(x, fn::SaveFlagBit3Set, 1);
    go(x, tSaveStepA, 0);
    go(x, tSaveStepB, 1);
    go(x, tSaveStepC, 0, 1);
    go(x, tSaveStepC, 2, 1);
    go(x, tSaveStepC, 3, 0);
    for (uint32_t n = 0; n < 3; n++) go(x, tSoundBankSet, n, 12);
    close(x, 16, 12);
}
REG(SaveDefaultsSet, false, nullptr)

/* --- system calls --- */
/* (out, a): clears the error code, makes the call and, when it fails (-1) with an error code, stores that code */
static void kernelNote(SwapCtx &x, uint32_t target) {
    const uint32_t out = A(x, 0), a = A(x, 1);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 4) = x.c->r[17]; W(x, x.c->r[29]) = x.c->r[16];
    W(x, x.c->r[29] + 8) = x.c->r[31]; x.c->r[17] = out; x.c->r[16] = 0x08E40000;
    W(x, kKernelError) = 0;
    const uint32_t r = go(x, target, a);
    x.c->r[3] = r;
    if (r == 0xFFFFFFFF) { const uint32_t e = W(x, kKernelError); if (e != 0) W(x, out) = e; }
    x.c->r[2] = r;
    x.c->r[31] = W(x, x.c->r[29] + 8); x.c->r[17] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]);
    x.c->r[29] += 16;
}
/* 0880A820 */
static void swap_KernelCallNoteA(SwapCtx &x) { kernelNote(x, tKernelA); }
REG(KernelCallNoteA, false, nullptr)
/* 08810ADC */
static void swap_KernelCallNoteB(SwapCtx &x) { kernelNote(x, tKernelB); }
REG(KernelCallNoteB, false, nullptr)

/* --- other --- */
/* 0885E604 (id, b): finds a sound cue; when found, stops it, plays it again with b and answers 1, else 0 */
static void swap_SoundCueStart(SwapCtx &x) {
    const uint32_t b = A(x, 1);
    save3(x, 16, b, R(x, 16));
    const uint32_t cue = go(x, tCueFind);
    x.c->r[16] = cue;
    if (cue == 0) x.c->r[2] = 0;
    else {
        go(x, tCueStop, cue);
        go(x, tCuePlay, cue, b, 1);
        go(x, tCueAfter);
        x.c->r[2] = 1;
    }
    restore3(x, 16);
}
REG(SoundCueStart, false, nullptr)
/* 088481C0 (out, b, n): when n is positive, reserves room for n draw items (48 bytes each) and starts them;
 * answers the block after its 32-byte header */
static void swap_DrawBlockReserve(SwapCtx &x) {
    const uint32_t out = A(x, 0), b = A(x, 1), n = A(x, 2);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[18];
    W(x, x.c->r[29] + 4) = x.c->r[17]; W(x, x.c->r[29]) = x.c->r[16];
    x.c->r[16] = n; x.c->r[17] = b; x.c->r[18] = out;
    x.c->r[2] = 3 * n; x.c->r[5] = 48 * n;
    if ((int32_t)x.c->r[5] > 0) {
        go(x, tDrawReserve, out, 48 * n);
        x.c->r[2] = 0x800000;
        x.callLocal(tDrawA, W(x, out), 6, 0x800182, n << 1, 0, b, R(x, 10), R(x, 11));
        W(x, out) = x.c->r[2];
    }
    x.c->r[2] = W(x, out) + 32;
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[18] = W(x, x.c->r[29] + 8); x.c->r[17] = W(x, x.c->r[29] + 4);
    x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 16;
}
REG(DrawBlockReserve, false, nullptr)
/* 0884B940 (n): card text 701 + n for n from 0 to 36, else the empty text */
static void swap_CardText701(SwapCtx &x) {
    const uint32_t n = A(x, 0);
    open(x, 16, 12);
    if ((int32_t)n < 0) x.c->r[2] = kCardEmptyText;
    else {
        x.c->r[1] = (int32_t)n < 37;
        if (x.c->r[1]) go(x, tCardText, n + 701);
        else x.c->r[2] = kCardEmptyText;
    }
    close(x, 16, 12);
}
REG(CardText701, false, nullptr)
/* 088245BC (a, b, ev, kind): for kind 5, builds a transform from the event and applies it to its two objects */
static void swap_EventKind5Transform(SwapCtx &x) {
    const uint32_t ev = A(x, 2), kind = A(x, 3);
    open(x, 80, 12, 8, ev + 16);
    x.c->r[2] = 5;
    if (kind == 5) {
        const uint32_t e = ev + 16, tmp = x.c->r[29] + 16;
        go(x, tEventPrep, W(x, e + 8), tmp, W(x, e + 12));
        go(x, tEventApply, W(x, e), tmp, W(x, e));
        go(x, tEventApply, W(x, e + 4), tmp, W(x, e + 4));
    }
    x.c->r[2] = 0;
    close(x, 80, 12, 8);
}
REG(EventKind5Transform, false, nullptr)

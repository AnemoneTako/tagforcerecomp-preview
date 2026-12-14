/* BOOT swaps: a twelfth set of short call chains: a record queue, graphics commands, sound cue volumes, a system call
 * wrapper, entry flag writers, C library calls that set up their thread first and a pair pick (see small.h,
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

const uint32_t tGpuSend = off(0x08834A14), tRecordList = off(0x0883CC7C), tCopy = off(0x0880DD1C),
               tRecordNote = off(0x088516A8), tRecordDone = off(0x0883BE7C), tCueFind = off(0x0885F360),
               tCueFindB = off(0x0885EB80), tCueSet = off(0x0886014C), tKernelC = off(0x088048E0),
               tEntryFind = off(0x0883DE3C), tLibcHandle = off(0x0880CDD4), tLibcCallA = off(0x08813500),
               tLibcCallB = off(0x088152A0), tPairIndex = off(0x088403FC), tPairHigh = off(0x08844804),
               tPairLow = off(0x0884488C);

void save3(SwapCtx &x, uint32_t size, uint32_t a, uint32_t b) {
    x.c->r[29] -= size; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = a; x.c->r[16] = b;
}
void restore3(SwapCtx &x, uint32_t size) {
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += size;
}
void save4(SwapCtx &x, uint32_t a, uint32_t b, uint32_t c3) {
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[18];
    W(x, x.c->r[29] + 4) = x.c->r[17]; W(x, x.c->r[29]) = x.c->r[16];
    x.c->r[18] = a; x.c->r[17] = b; x.c->r[16] = c3;
}
void restore4(SwapCtx &x) {
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[18] = W(x, x.c->r[29] + 8); x.c->r[17] = W(x, x.c->r[29] + 4);
    x.c->r[16] = W(x, x.c->r[29]); x.c->r[29] += 16;
}
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* --- records and entries --- */
/* 08851788 (a, b, c): adds a record (1, a, b, c as halfwords) to the record list, then notes and finishes it */
static void swap_RecordPush(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c3 = A(x, 2);
    save4(x, a, b, c3);
    const uint32_t list = go(x, tRecordList);
    const uint32_t n = W(x, list);
    x.c->r[6] = n; x.c->r[3] = 1;
    W(x, list) = n + 1;
    const uint32_t rec = list + n * 8 + 12;
    x.at<uint16_t>(rec) = 1; x.at<uint16_t>(rec + 2) = (uint16_t)a;
    x.at<uint16_t>(rec + 4) = (uint16_t)b; x.at<uint16_t>(rec + 6) = (uint16_t)c3;
    x.c->r[2] = rec - 12;
    go(x, tCopy, list + 4, rec, 8);
    go(x, tRecordNote, b & 0xFFFF);
    go(x, tRecordDone, x.c->r[2]);
    restore4(x);
}
REG(RecordPush, false, nullptr)
/* 08832EE8 (obj, bytes): ORs one byte from the list into each 16-byte entry of the object; answers 1 */
static void swap_EntryFlagsOr(SwapCtx &x) {
    const uint32_t obj = A(x, 0), bytes = A(x, 1);
    x.c->r[6] = 0; x.c->r[3] = obj + 16;
    const uint32_t first = W(x, obj + 48);
    if (first != 0) {
        uint32_t e = obj + first;
        const uint32_t end = e + W(x, obj + 52);
        x.c->r[4] = end;
        for (; e < end; e += 16) {
            x.c->r[2] = bytes + x.c->r[6];
            x.c->r[3] = x.at<uint8_t>(x.c->r[2]);
            x.c->r[6]++;
            W(x, e + 12) |= x.c->r[3];
        }
        x.c->r[7] = e;
    }
    x.ret(1);
}
REG(EntryFlagsOr, false, nullptr)
/* 0883E2CC (id, v): stores v (0..7) in bits 4..6 of entry id's first byte, when the entry exists */
static void swap_EntryField3Set(SwapCtx &x) {
    const uint32_t id = A(x, 0), v = A(x, 1);
    open(x, 16, 12, 8, v);
    const uint32_t p = go(x, tEntryFind, id & 0xFFFF);
    if (p != 0 && (int32_t)v >= 0) {
        x.c->r[1] = (int32_t)v < 8;
        if (x.c->r[1]) {
            x.c->r[4] = (v & 7) << 4; x.c->r[5] = x.at<uint8_t>(p);
            x.c->r[3] = (x.c->r[5] & 0xFFFFFF8F) | x.c->r[4];
            x.at<uint8_t>(p) = (uint8_t)x.c->r[3];
        }
    }
    close(x, 16, 12, 8);
}
REG(EntryField3Set, false, nullptr)

/* --- graphics commands --- */
/* 0883B4B0 (a, x, y, z): sends three graphics commands 0xD8, 0xD9 and 0xDA */
static void swap_GpuTripleD8(SwapCtx &x) {
    const uint32_t a = A(x, 0), v1 = A(x, 1), v2 = A(x, 2), v3 = A(x, 3);
    open(x, 32, 12);
    const uint32_t buf = x.c->r[29] + 20;
    for (int i = 0; i < 12; i++) x.at<uint8_t>(buf + i) = 0;
    W(x, buf) = v1 | 0xD8000000;
    W(x, buf + 4) = ((v2 << 8) >> 8) | 0xD9000000;
    x.c->r[3] = (v3 << 8) >> 8;
    W(x, buf + 8) = x.c->r[3] | 0xDA000000;
    go(x, tGpuSend, a, buf, 3);
    close(x, 32, 12);
}
REG(GpuTripleD8, false, nullptr)
/* 0883B094 (a, v): sends graphics command 0xC0 with v and the stored base bits, and remembers v */
static void swap_GpuWordC0Note(SwapCtx &x) {
    const uint32_t a = A(x, 0), v = A(x, 1);
    open(x, 32, 12, 8, v);
    const uint32_t buf = x.c->r[29] + 28;
    for (int i = 0; i < 4; i++) x.at<uint8_t>(buf + i) = 0;
    x.c->r[3] = (v << 8) | 0xC0000000;
    W(x, buf) = x.c->r[3] | W(x, kGpuC0Base);
    go(x, tGpuSend, a, buf, 1);
    x.c->r[3] = 0x08900000;
    W(x, kGpuC0Last) = v;
    close(x, 32, 12, 8);
}
REG(GpuWordC0Note, false, nullptr)

/* --- sound --- */
/* sets a found cue's setting 3 to v scaled by 4129/128 (as a 16-bit value) with w; answers 1, or 0 when not found */
static void cueVolume(SwapCtx &x, uint32_t finder, uint32_t v, uint32_t w) {
    save3(x, 16, v, w);
    const uint32_t cue = go(x, finder);
    if (cue == 0) x.c->r[2] = 0;
    else {
        x.c->r[2] = (v * 4129) >> 7;
        go(x, tCueSet, cue, 3, (uint32_t)(int32_t)(int16_t)x.c->r[2], w);
        x.c->r[2] = 1;
    }
    restore3(x, 16);
}
/* 0885E250 (id, v, w) */
static void swap_SoundCueVolumeA(SwapCtx &x) { const uint32_t v = A(x, 1), w = A(x, 2); cueVolume(x, tCueFind, v, w); }
REG(SoundCueVolumeA, false, nullptr)
/* 0885E2B8 (v, w) */
static void swap_SoundCueVolumeB(SwapCtx &x) { const uint32_t v = A(x, 0), w = A(x, 1); cueVolume(x, tCueFindB, v, w); }
REG(SoundCueVolumeB, false, nullptr)

/* --- system and C library calls --- */
/* 0880C888 (out, a, b): clears the error code, makes the call and, when it fails (-1) with an error code, stores it */
static void swap_KernelCallNoteC(SwapCtx &x) {
    const uint32_t out = A(x, 0), a = A(x, 1), b = A(x, 2);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 4) = x.c->r[17]; W(x, x.c->r[29]) = x.c->r[16];
    W(x, x.c->r[29] + 8) = x.c->r[31]; x.c->r[17] = out; x.c->r[16] = 0x08E40000;
    W(x, kKernelError) = 0;
    x.c->r[2] = a;
    const uint32_t r = go(x, tKernelC, a, b);
    x.c->r[3] = r;
    if (r == 0xFFFFFFFF) { const uint32_t e = W(x, kKernelError); if (e != 0) W(x, out) = e; }
    x.c->r[2] = r;
    x.c->r[31] = W(x, x.c->r[29] + 8); x.c->r[17] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]);
    x.c->r[29] += 16;
}
REG(KernelCallNoteC, false, nullptr)
/* (a, b, c): makes sure the C library's thread block is set up, then passes the call on with its handle */
static void libcReady(SwapCtx &x, uint32_t target) {
    const uint32_t a = A(x, 0), b = A(x, 1), c3 = A(x, 2);
    save4(x, c3, b, a);
    const uint32_t h = go(x, tLibcHandle);
    x.c->r[3] = W(x, h + 56);
    if (x.c->r[3] == 0) go(x, fn::ThreadSetupThree, go(x, tLibcHandle));
    go(x, target, go(x, tLibcHandle), a, b, c3);
    restore4(x);
}
/* 08813484 */
static void swap_LibcCallReadyA(SwapCtx &x) { libcReady(x, tLibcCallA); }
REG(LibcCallReadyA, false, nullptr)
/* 088151B8 */
static void swap_LibcCallReadyB(SwapCtx &x) { libcReady(x, tLibcCallB); }
REG(LibcCallReadyB, false, nullptr)

/* --- other --- */
/* 08848610: copies 6 pairs to the stack, picks one and joins two answers about it into one word (high, low) */
static void swap_PairPickJoin(SwapCtx &x) {
    open(x, 48, 12, 8, R(x, 16));
    const uint32_t pairs = x.c->r[29] + 24;
    for (uint32_t k = 0; k < 6; k++) {
        x.c->r[3] = (uint32_t)(int32_t)x.at<int16_t>(kPairPickTable + 4 * k);
        x.c->r[2] = (uint32_t)(int32_t)x.at<int16_t>(kPairPickTable + 4 * k + 2);
        x.at<uint16_t>(pairs + 4 * k) = (uint16_t)x.c->r[3];
        x.at<uint16_t>(pairs + 4 * k + 2) = (uint16_t)x.c->r[2];
    }
    const uint32_t i = go(x, tPairIndex, 0, pairs + 24, kPairPickTable + 24);
    const uint32_t hi = go(x, tPairHigh, (i << 2) + x.c->r[29] + 24) & 0xFFFF;
    x.c->r[2] = hi; x.c->r[16] = hi << 16;
    const uint32_t lo = go(x, tPairLow) & 0xFFFF;
    x.c->r[2] = x.c->r[16] | lo;
    close(x, 48, 12, 8);
}
REG(PairPickJoin, false, nullptr)

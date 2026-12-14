/* BOOT swaps: a thirteenth set of short call chains: a font layout call, save entries, an address graphics command,
 * two kind 5 event steps, system call wrappers that keep the error code and a module record check (see small.h,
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

const uint32_t tGpuSend = off(0x08834A14), tMemSet = off(0x0880E140), tFontLayout = off(0x0884659C),
               tSaveBase = off(0x0883D698), tCopy = off(0x0880DD1C), tEventBuffer = off(0x08820E14),
               tEventBufferEnd = off(0x08820E20), tEntryFind = off(0x0883DE3C), tEventPoint = off(0x08823BBC),
               tStreamCall = off(0x08816694), tKernelD = off(0x0880442C), tKernelE = off(0x08804714),
               tKernelF = off(0x088047B8);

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

/* --- save data and entries --- */
/* 0883E994 (k, v): stores v as halfword k (0..2) of the second save triple */
static void swap_SaveTripleSetB(SwapCtx &x) {
    const uint32_t k = A(x, 0), v = A(x, 1);
    save3(x, 16, k, v);
    const uint32_t base = go(x, tSaveBase);
    if ((int32_t)k >= 0) {
        x.c->r[3] = (int32_t)k < 3;
        if (x.c->r[3]) { x.c->r[3] = (k << 1) + base; x.at<uint16_t>(x.c->r[3] + 18734) = (uint16_t)v; }
    }
    restore3(x, 16);
}
REG(SaveTripleSetB, false, nullptr)
/* 0883F03C (k, i): halfword i (0..19) of save entry k, or 0 */
static void swap_SaveEntryHalf(SwapCtx &x) {
    const uint32_t i = A(x, 1);
    open(x, 16, 12, 8, i);
    const uint32_t p = go(x, fn::SaveEntryAt);
    if (p == 0) x.c->r[2] = 0;
    else {
        x.c->r[3] = (int32_t)i < 20;
        if (x.c->r[3]) { x.c->r[3] = i << 1; x.c->r[2] = H(x, x.c->r[3] + p + 2); }
        else x.c->r[2] = 0;
    }
    close(x, 16, 12, 8);
}
REG(SaveEntryHalf, false, nullptr)
/* 0883E3DC (id, v): stores v (0..3) in the low 2 bits of entry id's third byte, when the entry exists */
static void swap_EntryField2Set(SwapCtx &x) {
    const uint32_t id = A(x, 0), v = A(x, 1);
    open(x, 16, 12, 8, v);
    const uint32_t p = go(x, tEntryFind, id & 0xFFFF);
    if (p != 0) {
        x.c->r[3] = v & 0xFFFF;
        x.c->r[1] = (int32_t)x.c->r[3] < 4;
        if (x.c->r[1]) {
            x.c->r[5] = x.at<uint8_t>(p + 2); x.c->r[4] = v & 3;
            x.c->r[3] = (x.c->r[5] & 0xFFFFFFFC) | x.c->r[4];
            x.at<uint8_t>(p + 2) = (uint8_t)x.c->r[3];
        }
    }
    close(x, 16, 12, 8);
}
REG(EntryField2Set, false, nullptr)
/* 08856F7C: 1 when no module record is busy (its word at +12 is 1), else 0 */
static void swap_ModuleRecordsIdle(SwapCtx &x) {
    const uint32_t count = W(x, kModuleTableCount);
    x.c->r[4] = count; x.c->r[5] = kModuleRecords; x.c->r[3] = 1;
    uint32_t i = 0;
    for (; (int32_t)i < (int32_t)count; i++) {
        x.c->r[6] = i;
        if (W(x, kModuleRecords + 76 * i + 12) == 1) { x.ret(0); return; }
    }
    x.c->r[6] = i; x.ret(1);
}
REG(ModuleRecordsIdle, true, nullptr)

/* --- graphics and font --- */
/* 0883B280 (a, b, addr): sends graphics commands 0xB0 and 0xB1 (a 32-bit address split 24 + 8) and 0xC4 with b */
static void swap_GpuAddressB0(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), addr = A(x, 2);
    open(x, 32, 12);
    const uint32_t buf = x.c->r[29] + 20;
    for (int i = 0; i < 12; i++) x.at<uint8_t>(buf + i) = 0;
    W(x, buf) = ((addr << 8) >> 8) | 0xB0000000;
    x.c->r[3] = ((addr >> 24) & 0xFF) << 16;
    W(x, buf + 4) = x.c->r[3] | 0xB1000000;
    W(x, buf + 8) = b | 0xC4000000;
    go(x, tGpuSend, a, buf, 3);
    close(x, 32, 12);
}
REG(GpuAddressB0, false, nullptr)
/* 08844804 (text): fills a 72-byte layout request (widest size, the font's two colours) and lays the text out */
static void swap_FontLayoutCall(SwapCtx &x) {
    const uint32_t text = A(x, 0);
    save3(x, 96, text, W(x, kFont));
    const uint32_t font = x.c->r[16], req = x.c->r[29] + 24;
    go(x, tMemSet, req, 0, 72);
    W(x, req + 12) = 0x7FFFFFFF;
    const uint8_t c1 = x.at<uint8_t>(font + 0x50C2A), c2 = x.at<uint8_t>(font + 0x50C2B);
    x.c->r[3] = c1;
    x.at<uint8_t>(req + 58) = c1; x.at<uint8_t>(req + 56) = c1;
    x.at<uint8_t>(req + 59) = c2; x.at<uint8_t>(req + 57) = c2;
    x.c->r[2] = c2;
    go(x, tFontLayout, font, req, text, 0);
    restore3(x, 96);
}
REG(FontLayoutCall, false, nullptr)

/* --- kind 5 events --- */
/* 08823148 (a, b, ev, kind): for kind 5, copies the event's words into the event buffer and marks their end */
static void swap_EventKind5Copy(SwapCtx &x) {
    const uint32_t ev = A(x, 2), kind = A(x, 3);
    save3(x, 16, ev, R(x, 16));
    x.c->r[2] = 5;
    if (kind == 5) {
        const uint32_t dst = go(x, tEventBuffer);
        x.c->r[16] = dst;
        x.c->r[2] = x.at<uint8_t>(ev + 3);
        go(x, tCopy, dst, ev + 16, x.c->r[2] << 2);
        x.c->r[2] = x.at<uint8_t>(ev + 3) << 2;
        go(x, tEventBufferEnd, dst + x.c->r[2]);
    }
    x.c->r[2] = 0;
    restore3(x, 16);
}
REG(EventKind5Copy, false, nullptr)
/* 08823D44 (a, b, ev, kind): for kind 5, turns the event's two 3-value points into (x, y, z, 1) and (x, y, z, 0)
 * and passes them on; else answers 0 */
static void swap_EventKind5Point(SwapCtx &x) {
    const uint32_t ev = A(x, 2), kind = A(x, 3);
    open(x, 48, 12, 8, ev + 16);
    x.c->r[2] = 5;
    if (kind == 5) {
        const uint32_t p = ev + 16, s = x.c->r[29];
        go(x, tCopy, s + 32, p, 12);
        x.c->r[2] = 0x3F800000; W(x, s + 44) = 0x3F800000;
        go(x, tCopy, s + 16, p + 12, 12);
        W(x, s + 28) = 0;
        go(x, tEventPoint, s + 32, s + 16);
    } else x.c->r[2] = 0;
    close(x, 48, 12, 8);
}
REG(EventKind5Point, false, nullptr)

/* --- system call wrappers --- */
/* (out, a, b, c): clears the error code, makes the call and, when it fails (-1) with an error code, stores it */
static void kernelNote3(SwapCtx &x, uint32_t target) {
    const uint32_t out = A(x, 0), a = A(x, 1), b = A(x, 2), c3 = A(x, 3);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 4) = x.c->r[17]; W(x, x.c->r[29]) = x.c->r[16];
    W(x, x.c->r[29] + 8) = x.c->r[31]; x.c->r[17] = out; x.c->r[16] = 0x08E40000;
    W(x, kKernelError) = 0;
    x.c->r[2] = a;
    const uint32_t r = go(x, target, a, b, c3);
    x.c->r[3] = r;
    if (r == 0xFFFFFFFF) { const uint32_t e = W(x, kKernelError); if (e != 0) W(x, out) = e; }
    x.c->r[2] = r;
    x.c->r[31] = W(x, x.c->r[29] + 8); x.c->r[17] = W(x, x.c->r[29] + 4); x.c->r[16] = W(x, x.c->r[29]);
    x.c->r[29] += 16;
}
/* 0880CF34 */
static void swap_KernelCallNoteD(SwapCtx &x) { kernelNote3(x, tKernelD); }
REG(KernelCallNoteD, false, nullptr)
/* 08810038 */
static void swap_KernelCallNoteE(SwapCtx &x) { kernelNote3(x, tKernelE); }
REG(KernelCallNoteE, false, nullptr)
/* 08816AB4 */
static void swap_KernelCallNoteF(SwapCtx &x) { kernelNote3(x, tKernelF); }
REG(KernelCallNoteF, false, nullptr)
/* 08816420 (out, buf, n, flag): makes the call (with a stack buffer when buf is 0); on -1 clears *flag and stores
 * error 138 in *out */
static void swap_StreamCallNote138(SwapCtx &x) {
    const uint32_t out = A(x, 0), buf = A(x, 1), flag = A(x, 3);
    x.c->r[29] -= 32; W(x, x.c->r[29] + 20) = x.c->r[17]; W(x, x.c->r[29] + 16) = x.c->r[16];
    W(x, x.c->r[29] + 24) = x.c->r[31]; x.c->r[17] = out; x.c->r[16] = flag;
    if (buf == 0) { x.c->r[5] = x.c->r[29]; x.c->r[6] = 0; }
    const uint32_t r = go(x, tStreamCall);
    x.c->r[3] = r; x.c->r[4] = r; x.c->r[2] = 138;
    if (r == 0xFFFFFFFF) { W(x, flag) = 0; x.c->r[4] = 0xFFFFFFFF; W(x, out) = 138; }
    x.c->r[31] = W(x, x.c->r[29] + 24); x.c->r[17] = W(x, x.c->r[29] + 20); x.c->r[16] = W(x, x.c->r[29] + 16);
    x.c->r[2] = x.c->r[4]; x.c->r[29] += 32;
}
REG(StreamCallNote138, false, nullptr)

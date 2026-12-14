/* BOOT swaps: a fourteenth set of short call chains: a full-screen colour fill, a file header size, a sound level,
 * an object check, a sound object attach, a four-word graphics command and two stream calls (see small.h, README.md). */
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

const uint32_t tGpuSend = off(0x08834A14), tFillBegin = off(0x088576F4), tFillRect = off(0x08839D68),
               tFillColour = off(0x08839B70), tFillEnd = off(0x08857760), tFileHeader = off(0x0882F924),
               tSoundBase = off(0x0885F2DC), tSoundLevel = off(0x0885DA64), tLibcHandle = off(0x0880CDD4);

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

/* 08857798 (h, colour): when the colour is not fully clear, fills the whole 480 x 272 screen with it */
static void swap_ScreenFillColor(SwapCtx &x) {
    const uint32_t h = A(x, 0), colour = A(x, 1);
    open(x, 16, 12);
    x.c->r[2] = (colour >> 24) & 0xFF;
    if (x.c->r[2] == 0) x.c->r[2] = h;
    else {
        const uint32_t a = go(x, tFillBegin);
        x.callLocal(tFillRect, a, 0, 0, 480, 272, R(x, 9), R(x, 10), R(x, 11));
        x.callLocal(tFillColour, x.c->r[2], 0, 0, 0, 0, 0, 0, 0);
        go(x, tFillEnd, x.c->r[2]);
    }
    close(x, 16, 12);
}
REG(ScreenFillColor, false, nullptr)

/* 0882FEA0 (f, w, h): stores w and h in a file's header (reading the header first when the file starts with its
 * mark); 0 when there is no file */
static void swap_FileHeaderSizeSet(SwapCtx &x) {
    const uint32_t f = A(x, 0), w = A(x, 1), hgt = A(x, 2);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = w; x.c->r[16] = hgt;
    if (f == 0) x.c->r[2] = 0;
    else {
        x.c->r[3] = W(x, f);
        uint32_t p = f;
        if (x.c->r[3] == 0x1A464845) p = go(x, tFileHeader);
        x.at<uint16_t>(p + 20) = (uint16_t)w; x.at<uint16_t>(p + 22) = (uint16_t)hgt;
        x.c->r[2] = 1;
    }
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(FileHeaderSizeSet, false, nullptr)

/* 0885E0F0 (a, v, w): sets a sound level of v * 10 / 58 (86 for a negative v) */
static void swap_SoundLevelScale(SwapCtx &x) {
    const uint32_t v = A(x, 1), w = A(x, 2);
    x.c->r[29] -= 16; W(x, x.c->r[29] + 12) = x.c->r[31]; W(x, x.c->r[29] + 8) = x.c->r[17];
    W(x, x.c->r[29] + 4) = x.c->r[16]; x.c->r[17] = w;
    if ((int32_t)v >= 0) {
        x.c->r[3] = v * 10; x.c->r[2] = 58;
        divide(x, (int32_t)x.c->r[3], 58);
        x.c->r[16] = x.c->lo;
    } else x.c->r[16] = 86;
    const uint32_t base = go(x, tSoundBase);
    x.c->r[3] = 0x100000;
    x.callLocal(tSoundLevel, base | 0x100000, base | 0x100000, x.c->r[16], 0, w & 0xFFFF, R(x, 9), R(x, 10), R(x, 11));
    x.c->r[31] = W(x, x.c->r[29] + 12); x.c->r[17] = W(x, x.c->r[29] + 8); x.c->r[16] = W(x, x.c->r[29] + 4);
    x.c->r[29] += 16;
}
REG(SoundLevelScale, false, nullptr)

/* 08851B34 (o): 0 when the object's flag bit 1 is set; else 1 unless flag bit 2 is set and its word at +164 is not
 * negative */
static void swap_ObjectReadyCheck(SwapCtx &x) {
    const uint32_t o = A(x, 0);
    const uint32_t b = (uint32_t)(int32_t)x.at<int8_t>(o + 136);
    x.c->r[3] = b;
    if (b & 2) { x.ret(0); return; }
    if (!(b & 4)) { x.ret(1); return; }
    x.ret((int32_t)W(x, o + 164) < 0 ? 1 : 0);
}
REG(ObjectReadyCheck, true, nullptr)

/* 0885F5C4 (n, v): when sound object n is free and marked as waiting (0x40), attaches v to it (and marks it 0x80
 * when v is not 0) */
static void swap_SoundObjectAttach(SwapCtx &x) {
    const uint32_t v = A(x, 1);
    open(x, 16, 12, 8, v);
    const uint32_t e = go(x, fn::SoundObjectEntry16);
    if (e != 0) {
        x.c->r[3] = W(x, e);
        if (x.c->r[3] == 0) {
            x.c->r[3] = x.at<uint8_t>(e + 12) & 0x40;
            if (x.c->r[3] != 0) {
                W(x, e) = v;
                if (v != 0) { x.c->r[3] = 128; x.at<uint8_t>(e + 12) = 128; }
            }
        }
    }
    close(x, 16, 12, 8);
}
REG(SoundObjectAttach, false, nullptr)

/* 0883A534 (a, v): sends graphics commands 0x55 and 0x58 (v split 24 + 8 bits), then 0x56 and 0x57 with the low 24 */
static void swap_GpuQuad55(SwapCtx &x) {
    const uint32_t a = A(x, 0), v = A(x, 1);
    open(x, 32, 12);
    const uint32_t buf = x.c->r[29] + 16;
    for (int i = 0; i < 16; i++) x.at<uint8_t>(buf + i) = 0;
    const uint32_t lo = (v << 8) >> 8;
    W(x, buf) = lo | 0x55000000;
    x.c->r[3] = v >> 24;
    W(x, buf + 4) = x.c->r[3] | 0x58000000;
    W(x, buf + 8) = lo | 0x56000000;
    W(x, buf + 12) = lo | 0x57000000;
    go(x, tGpuSend, a, buf, 4);
    close(x, 32, 12);
}
REG(GpuQuad55, false, nullptr)

/* 08810E24 (s, a, b): a stream read: on success adds the count to the stream's position, on failure clears its
 * 0x1000 flag */
static void swap_StreamReadAdvance(SwapCtx &x) {
    const uint32_t s = A(x, 0), a = A(x, 1), b = A(x, 2);
    save4(x, s, b, a);
    const uint32_t h = go(x, tLibcHandle);
    const uint32_t r = go(x, fn::KernelCallNoteE, h, (uint32_t)(int32_t)x.at<int16_t>(s + 14), a, b);
    x.c->r[3] = r;
    if ((int32_t)r < 0) { x.c->r[2] = H(x, s + 12) & ~0x1000u; x.at<uint16_t>(s + 12) = (uint16_t)x.c->r[2]; }
    else W(x, s + 80) += r;
    x.c->r[2] = r;
    restore4(x);
}
REG(StreamReadAdvance, false, nullptr)
/* 08810F28 (s, a, b): a stream seek: on success stores the position and sets the 0x1000 flag, on failure clears it */
static void swap_StreamSeekSet(SwapCtx &x) {
    const uint32_t s = A(x, 0), a = A(x, 1), b = A(x, 2);
    save4(x, s, b, a);
    const uint32_t h = go(x, tLibcHandle);
    const uint32_t r = go(x, fn::KernelCallNoteD, h, (uint32_t)(int32_t)x.at<int16_t>(s + 14), a, b);
    x.c->r[3] = r;
    uint32_t flags = H(x, s + 12);
    if (r == 0xFFFFFFFF) flags &= ~0x1000u;
    else { W(x, s + 80) = r; flags |= 0x1000; }
    x.at<uint16_t>(s + 12) = (uint16_t)flags;
    x.c->r[2] = r;
    restore4(x);
}
REG(StreamSeekSet, false, nullptr)

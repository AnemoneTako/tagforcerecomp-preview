/* BOOT swaps: a twentieth set of short call chains: a six-card check, a sound cue's remaining length, an 8-bit
 * (UTF-8) text reader, an effect handle, a card pick mark, a raw stream write and a music channel release (see small.h,
 * README.md). */
#include "small.h"
#include <initializer_list>
#include <utility>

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

const uint32_t tCueFind = off(0x0885F360), tHandleOpen = off(0x08839098), tHandleClose = off(0x088391B0),
               tSaveBit3 = off(0x0883E29C), tCardPickCount = off(0x0884BB78), tLibcHandle = off(0x0880CDD4),
               tLibcSeek = off(0x0880CF34), tLibcWrite = off(0x08816AB4), tMusicStatus = off(0x08863398),
               tMusicStop = off(0x088632E8);
const uint32_t kBadChar8 = 0x088F8054, kEffectHandle = 0x088F8880, kCardPick = 0x08BF0CDC, kCardPickFlags = 0x08BF0CDE,
               kCardPickCount = 0x08BF0D3A;

/* a stack frame of `size` bytes keeping ra and the listed (register, slot) pairs */
void push(SwapCtx &x, uint32_t size, uint32_t raSlot, std::initializer_list<std::pair<int, uint32_t>> regs) {
    x.c->r[29] -= size; W(x, x.c->r[29] + raSlot) = x.c->r[31];
    for (auto &p : regs) W(x, x.c->r[29] + p.second) = x.c->r[p.first];
}
void pop(SwapCtx &x, uint32_t size, uint32_t raSlot, std::initializer_list<std::pair<int, uint32_t>> regs) {
    x.c->r[31] = W(x, x.c->r[29] + raSlot);
    for (auto &p : regs) x.c->r[p.first] = W(x, x.c->r[29] + p.second);
    x.c->r[29] += size;
}
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* 0884E660 (id): 1 for cards 6062, 6061, 5274, 5273, 5272 and 5271 */
static void swap_CardIsSixD(SwapCtx &x) {
    const uint32_t id = A(x, 0);
    x.c->r[2] = 0;
    for (uint32_t v : {6062u, 6061u, 5274u, 5273u, 5272u, 5271u}) if (id == v) x.c->r[2] = 1;
}
REG(CardIsSixD, true, nullptr)

/* 0885E098 (cue): for a playing cue of kind 3 or 4, how much is left (+172 minus +180); -1 otherwise */
static void swap_SoundCueRemaining(SwapCtx &x) {
    push(x, 16, 12, {});
    const uint32_t e = go(x, tCueFind);
    if (e == 0) x.c->r[2] = 0xFFFFFFFF;
    else {
        const uint32_t kind = x.at<uint8_t>(e + 51);
        x.c->r[4] = kind;
        x.c->r[3] = kind == 3 ? 3 : 4;
        if (kind == 3 || kind == 4) { x.c->r[3] = W(x, e + 172); x.c->r[2] = x.c->r[3] - W(x, e + 180); }
        else x.c->r[2] = 0xFFFFFFFF;
    }
    pop(x, 16, 12, {});
}
REG(SoundCueRemaining, false, nullptr)

/* 08818F54 (pp): reads one character of 8-bit (UTF-8) text at *pp and moves *pp on; a bad first byte gives the
 * replacement character and moves on by one byte */
static void swap_TextNextChar8(SwapCtx &x) {
    uint32_t *r = x.c->r;
    const uint32_t pp = A(x, 0);
    const uint32_t p = W(x, pp);
    r[7] = pp;
    r[3] = x.at<uint8_t>(p);
    r[5] = p + 1;
    r[6] = (uint32_t)(int32_t)(int8_t)r[3];
    r[4] = r[3];
    if ((int32_t)r[6] < 0) {
        r[6] = r[3] + 62;
        r[8] = (r[6] & 0xFF) < 51 ? 1 : 0;
        r[6] = 64;
        r[4] = r[3] & 0x7F;
        if (r[8] == 0) { r[3] = 0x08900000; r[4] = W(x, kBadChar8); }
        else {
            /* each following byte adds six bits until the value fits below the next limit */
            do {
                r[12] = x.at<uint8_t>(r[5]);
                r[14] = r[6] - 1;
                r[13] = r[4] & r[14];
                r[10] = r[13] << 6;
                r[11] = r[12] & 0x3F;
                r[4] = r[10] | r[11];
                r[6] = r[6] << 5;
                r[9] = r[4] < r[6] ? 1 : 0;
                r[5] = r[5] + 1;
            } while (r[9] == 0);
        }
    }
    r[2] = r[4];
    W(x, pp) = r[5];
}
REG(TextNextChar8, false, nullptr)

/* 08822F70 (a, b, c, kind): kind 5 opens a handle for the value at c+16 and keeps it (answers 0x80000000); kind 6
 * closes the kept handle (answers 0); 0 for other kinds */
static void swap_EffectHandleOpenClose(SwapCtx &x) {
    const uint32_t c = A(x, 2), kind = A(x, 3);
    push(x, 16, 12, {});
    if (kind == 6) {
        go(x, tHandleClose, W(x, kEffectHandle));
        W(x, kEffectHandle) = 0;
        x.c->r[2] = 0;
    } else if (kind == 5) {
        const uint32_t h = go(x, tHandleOpen, W(x, c + 16), 0);
        x.c->r[3] = 0x08900000;
        W(x, kEffectHandle) = h;
        x.c->r[2] = 0x80000000;
    } else x.c->r[2] = 0;
    pop(x, 16, 12, {});
}
REG(EffectHandleOpenClose, false, nullptr)

/* 088588D8 (): when the picked card has save bit 3 and a count of at least 2, sets the pick flag 2, keeps the count
 * and answers 1; otherwise 0 */
static void swap_CardPickMark(SwapCtx &x) {
    push(x, 16, 12, {});
    if (go(x, tSaveBit3, x.at<uint16_t>(kCardPick)) == 0) x.c->r[2] = 0;
    else {
        const uint32_t n = go(x, tCardPickCount, x.at<uint16_t>(kCardPick)) & 0xFFFF;
        x.c->r[6] = n;
        x.c->r[1] = (int32_t)n < 2 ? 1 : 0;
        if (x.c->r[1] != 0) x.c->r[2] = 0;
        else {
            x.c->r[5] = x.at<uint8_t>(kCardPickFlags);
            x.c->r[4] = (x.c->r[5] & 0xFFFFFFFD) | 2;
            x.at<uint8_t>(kCardPickFlags) = (uint8_t)x.c->r[4];
            x.c->r[3] = 0x08BF0000;
            x.at<uint16_t>(kCardPickCount) = (uint16_t)n;
            x.c->r[2] = 1;
        }
    }
    pop(x, 16, 12, {});
}
REG(CardPickMark, false, nullptr)

/* 08810E9C (f, buf, n): writes n bytes straight to a C library stream's file; an append stream first seeks to the
 * end. Clears the stream's "position known" flag (0x1000) */
static void swap_StreamWriteRaw(SwapCtx &x) {
    const uint32_t f = A(x, 0), buf = A(x, 1), n = A(x, 2);
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    x.c->r[18] = n; x.c->r[17] = buf; x.c->r[16] = f;
    x.c->r[3] = x.at<uint16_t>(f + 12);
    if (x.c->r[3] & 0x100) {
        const uint32_t h = go(x, tLibcHandle);
        go(x, tLibcSeek, h, (uint32_t)(int32_t)x.at<int16_t>(f + 14), 0, 2);
        x.c->r[3] = x.at<uint16_t>(f + 12);
    }
    x.at<uint16_t>(f + 12) = (uint16_t)(x.c->r[3] & ~0x1000u);
    x.c->r[2] = x.c->r[3] & ~0x1000u;
    const uint32_t h = go(x, tLibcHandle);
    go(x, tLibcWrite, h, (uint32_t)(int32_t)x.at<int16_t>(f + 14), buf, n);
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}
REG(StreamWriteRaw, false, nullptr)

/* 08863750 (i): if music channel i is marked in use, stops its music when it is still playing and clears the mark */
static void swap_MusicChannelRelease(SwapCtx &x) {
    const uint32_t i = A(x, 0);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[5] = kSoundChannels;
    x.c->r[3] = i << 2;
    const uint32_t mark = kSoundChannels + (i << 2);
    x.c->r[17] = mark;
    x.c->r[3] = W(x, mark);
    if (x.c->r[3] != 0) {
        const uint32_t rec = kSoundChannels + (i << 7) + 16;
        x.c->r[16] = rec;
        x.c->r[3] = W(x, rec);
        if (x.c->r[3] != 0) {
            if (go(x, tMusicStatus, W(x, rec + 4)) != 0) go(x, tMusicStop, W(x, rec + 4));
        }
        W(x, mark) = 0;
    }
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(MusicChannelRelease, false, nullptr)

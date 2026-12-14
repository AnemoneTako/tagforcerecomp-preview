/* BOOT swaps: a thirty-first set of short call chains: a signed number as 16-bit text, setting up a texture area,
 * reading whole sectors, a shadow strength from a colour and opening a movie file in the game's language (see
 * small.h, README.md). */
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

const uint32_t tReverseText = off(0x08840B3C), tAreaSet = off(0x0883482C), tFileRead = off(0x08850724),
               tFill = off(0x0880E140), tLanguage = off(0x088403FC), tCopyText = off(0x0881128C),
               tReadStart = off(0x0882EAD0);
const uint32_t kMovieNames = 0x088EDC50, kMovieReadChunk = 0x08852048;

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

/* 088413C8 (value, text): writes the value as 16-bit text with a leading '-' when it is negative; answers text */
static void swap_SignedToText16(SwapCtx &x) {
    int32_t v = (int32_t)A(x, 0);
    const uint32_t text = A(x, 1);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = text;
    const bool neg = v < 0;
    if (neg) v = (int32_t)(0u - (uint32_t)v);
    uint32_t n = 0;
    do {
        divide(x, v, 10);
        x.c->r[3] = x.c->hi + 48;
        x.at<uint16_t>(text + (n << 1)) = (uint16_t)x.c->r[3];
        n++;
        v = (int32_t)x.c->lo;
    } while (v > 0);
    if (neg) {
        x.c->r[3] = 45;
        x.at<uint16_t>(text + (n << 1)) = 45;
        n++;
    }
    x.c->r[2] = text + (n << 1);
    x.at<uint16_t>(x.c->r[2]) = 0;
    x.c->r[5] = 10; x.c->r[6] = neg ? 1 : 0; x.c->r[7] = n;
    go(x, tReverseText, text);
    x.c->r[2] = text;
    pop(x, 16, 12, {{16, 8}});
}
REG(SignedToText16, false, nullptr)

/* 088340EC (a, base, size, w, h, kind): passes on to the texture area setup. A size of -1 means 0x110000; a size of
 * -2 means the area after base rounded up to 32 KB (w*h, with 4 bytes a pixel for kind 3 and 2 otherwise) */
static void swap_TextureAreaSetup(SwapCtx &x) {
    const uint32_t base = A(x, 1), size = A(x, 2), w = A(x, 3), h = x.c->r[8], kind = x.c->r[9];
    x.c->r[11] = base; x.c->r[10] = w;
    uint32_t sz = size;
    if (size == 0xFFFFFFFF) { x.c->r[2] = 0xFFFFFFFF; sz = 0x110000; }
    else if (size == 0xFFFFFFFE) {
        const uint32_t pix = kind == 3 ? w << 2 : w << 1;
        const int64_t p = (int64_t)(int32_t)h * (int32_t)pix;
        x.c->lo = (uint32_t)p; x.c->hi = (uint32_t)(p >> 32);
        x.c->r[2] = 0xFFFF8000;
        sz = (base + x.c->lo + 32767) & 0xFFFF8000;
    } else x.c->r[2] = 0xFFFFFFFE;
    x.c->r[3] = sz;
    x.c->r[5] = kind; x.c->r[6] = base; x.c->r[7] = sz; x.c->r[8] = w;
    go(x, tAreaSet);
}
REG(TextureAreaSetup, false, nullptr)

/* 0884EEF4 (buffer, sector, file): reads from the file at sector*2048 into the buffer; answers the read error, or the
 * number of whole sectors read, or -1 when the amount was not a whole number of sectors */
static void swap_SectorRead(SwapCtx &x) {
    const uint32_t buffer = A(x, 0), sector = A(x, 1), file = A(x, 2);
    push(x, 16, 12, {});
    const uint32_t n = go(x, tFileRead, file, buffer, sector << 11);
    if ((int32_t)n >= 0) {
        x.c->r[3] = (n & 0x7FF) == 0 ? (uint32_t)((int32_t)n >> 11) : 0xFFFFFFFF;
        x.c->r[2] = x.c->r[3];
    }
    pop(x, 16, 12, {});
}
REG(SectorRead, false, nullptr)

/* 088479D4 (colour): a shadow strength from a colour: the colour's alpha scaled to a quarter for a dark colour
 * (brightness below 128) and to half for a bright one, in the top byte */
static void swap_ShadowAlphaFromColor(SwapCtx &x) {
    const uint32_t c = A(x, 0);
    const uint32_t r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF, a = (c >> 24) & 0xFF;
    x.c->r[6] = a;
    x.c->r[5] = r * 299;
    x.c->r[4] = r * 299 + g * 587;
    const uint32_t sum = x.c->r[4] + b * 114;
    divideU(x, sum, 1000);
    x.c->r[1] = x.c->lo < 128 ? 1 : 0;
    x.c->r[3] = x.c->r[1] ? a << 6 : a << 7;
    divideU(x, x.c->r[3], 255);
    x.c->r[2] = x.c->lo << 24;
}
REG(ShadowAlphaFromColor, true, nullptr)

/* 08851998 (movie, value, flag): clears a movie record, marks it as kind 3 with the value and flag, copies in the
 * file name for the game's language and starts reading it in 2 KB pieces; answers the record */
static void swap_MovieOpenLocalized(SwapCtx &x) {
    const uint32_t m = A(x, 0), value = A(x, 1), flag = A(x, 2);
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    x.c->r[17] = value; x.c->r[18] = flag; x.c->r[16] = m;
    go(x, tFill, m, 0, 220);
    W(x, m + 128) = 3;
    W(x, m + 132) = value;
    x.c->r[3] = ((uint32_t)(int32_t)(int8_t)flag & 1) << 2;
    x.c->r[4] = (uint32_t)(int32_t)(int8_t)x.at<uint8_t>(m + 136);
    x.c->r[2] = (x.c->r[4] & 0xFFFFFFFB) | x.c->r[3];
    x.at<uint8_t>(m + 136) = (uint8_t)x.c->r[2];
    const uint32_t lang = go(x, tLanguage);
    x.c->r[3] = lang << 2;
    x.c->r[2] = kMovieNames + x.c->r[3];
    go(x, tCopyText, m, W(x, x.c->r[2]));
    x.c->r[8] = 2048; x.c->r[9] = kMovieReadChunk; x.c->r[10] = m;
    go(x, tReadStart, W(x, m + 128), m, m + 172, 0);
    x.c->r[2] = m;
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}
REG(MovieOpenLocalized, false, nullptr)

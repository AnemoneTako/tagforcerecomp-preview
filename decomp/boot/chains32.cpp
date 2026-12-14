/* BOOT swaps: a thirty-second set of short call chains: a second localized movie open, reading a number from 16-bit
 * text, registering a file key and checking for an identity matrix (see small.h, README.md). */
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

const uint32_t tFill = off(0x0880E140), tLanguage = off(0x088403FC), tCopyText = off(0x0881128C),
               tReadStart = off(0x0882EAD0);
const uint32_t kMovieNamesB = 0x088EDCE0, kMovieReadChunkB = 0x08852048, kFileKeys = 0x08903124;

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

/* 08851A50 (movie, value, flag): like the first localized movie open, with a second table of file names per
 * language; answers the record */
static void swap_MovieOpenLocalizedB(SwapCtx &x) {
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
    x.c->r[2] = kMovieNamesB + x.c->r[3];
    go(x, tCopyText, m, W(x, x.c->r[2]));
    x.c->r[8] = 2048; x.c->r[9] = kMovieReadChunkB; x.c->r[10] = m;
    go(x, tReadStart, W(x, m + 128), m, m + 172, 0);
    x.c->r[2] = m;
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}
REG(MovieOpenLocalizedB, false, nullptr)

/* 08840BB0 (text, out): reads a decimal number (with an optional leading '-') from 16-bit text into *out, stopping
 * at the first character that is not a digit */
static void swap_TextToNumber16(SwapCtx &x) {
    const uint32_t text = A(x, 0), out = A(x, 1);
    W(x, out) = 0;
    x.c->r[6] = x.at<uint16_t>(text);
    x.c->r[3] = 45;
    const bool neg = x.c->r[6] == 45;
    x.c->r[8] = neg ? 1 : 0;
    uint32_t i = neg ? 1 : 0;
    for (;;) {
        x.c->r[2] = i;
        x.c->r[7] = text + (i << 1);
        x.c->r[6] = x.at<uint16_t>(x.c->r[7]);
        x.c->r[3] = (int32_t)x.c->r[6] < 48 ? 1 : 0;
        if (x.c->r[3] != 0) break;
        x.c->r[1] = (int32_t)x.c->r[6] < 58 ? 1 : 0;
        if (x.c->r[1] == 0) break;
        const uint32_t digit = x.c->r[6];
        i++;
        x.c->r[6] = W(x, out) * 10;
        W(x, out) = x.c->r[6];
        x.c->r[3] = x.c->r[6] + (digit - 48);
        W(x, out) = x.c->r[3];
    }
    if (neg) {
        x.c->r[3] = 0u - W(x, out);
        W(x, out) = x.c->r[3];
    }
}
REG(TextToNumber16, false, nullptr)

/* 08833020 (bytes, value): reads a 4-byte key; answers 0 when it is already in the file key table, otherwise adds the
 * key with its value at the end and answers 1 */
static void swap_FileKeyRegister(SwapCtx &x) {
    const uint32_t p = A(x, 0), value = A(x, 1);
    const uint32_t key = x.at<uint8_t>(p) + (x.at<uint8_t>(p + 1) << 8) + (x.at<uint8_t>(p + 2) << 16) +
                         ((uint32_t)x.at<uint8_t>(p + 3) << 24);
    x.c->r[6] = key;
    x.c->r[3] = kFileKeys;
    const uint32_t count = W(x, kFileKeys + 4);
    x.c->r[4] = count;
    for (uint32_t i = 0; (int32_t)i < (int32_t)count; i++) {
        x.c->r[7] = i;
        if (W(x, kFileKeys + 8 + (i << 2)) == key) { x.c->r[2] = 0; return; }
    }
    x.c->r[7] = (int32_t)count > 0 ? count : 0;
    W(x, kFileKeys + 8 + (count << 2)) = key;
    W(x, kFileKeys + 40 + (W(x, kFileKeys + 4) << 2)) = value;
    x.c->r[4] = W(x, kFileKeys + 4) + 1;
    W(x, kFileKeys + 4) = x.c->r[4];
    x.c->r[2] = 1;
}
REG(FileKeyRegister, false, nullptr)

/* 0881C830 (m): 1 when the 4x4 matrix is the identity (1.0 on the diagonal, every other word 0), else 0 */
static void swap_MatrixIsIdentity(SwapCtx &x) {
    const uint32_t m = A(x, 0);
    auto *r = x.c->r;
    r[8] = m; r[5] = 0x3F800000; r[3] = W(x, m); r[4] = 0; r[2] = 0;
    if (r[3] != 0x3F800000) return;
    r[2] = W(x, m + 20); if (r[2] != r[3]) { r[2] = 0; return; }
    r[3] = W(x, m + 40); if (r[3] != r[2]) { r[2] = 0; return; }
    r[5] = W(x, m + 60); if (r[5] != r[3]) { r[2] = 0; return; }
    r[4] = W(x, m + 4); r[2] = W(x, m + 8); r[12] = W(x, m + 12); r[10] = W(x, m + 16);
    r[11] = r[4] | r[2]; r[3] = W(x, m + 24); r[6] = r[11] | r[12]; r[7] = W(x, m + 28); r[9] = r[6] | r[10];
    r[25] = W(x, m + 32); r[5] = r[9] | r[3]; r[15] = W(x, m + 36); r[24] = r[5] | r[7]; r[13] = W(x, m + 44);
    r[14] = r[24] | r[25]; r[11] = W(x, m + 48); r[12] = r[14] | r[15]; r[10] = W(x, m + 52); r[4] = r[12] | r[13];
    r[9] = W(x, m + 56); r[3] = r[4] | r[11]; r[7] = r[3] | r[10]; r[6] = r[7] | r[9];
    r[4] = r[6] < 1 ? 1 : 0;
    r[2] = r[4];
}
REG(MatrixIsIdentity, true, nullptr)

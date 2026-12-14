/* BOOT swaps: a twenty-third set of short call chains: making a sound id, drawing a label by kind, seeking a movie
 * frame, swapping two blocks, resetting every card's flags, a record field address and a sound range index
 * (see small.h, README.md). */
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

const uint32_t tSoundSerial = off(0x0885BC3C), tSoundBusy = off(0x0885BF28), tLabelFind = off(0x08834D34),
               tLabelDraw = off(0x08856208), tJobPost = off(0x0882EAD0), tTempAlloc = off(0x088372CC),
               tCopy = off(0x0880DD1C), tTempFree = off(0x08837404), tCardFlagSet = off(0x0883E3DC),
               tFlagLookup = off(0x0884055C), tFlagApply = off(0x0883E35C), tRecordBase = off(0x0883F4EC),
               tRecordFind = off(0x0886351C), tRecordData = off(0x0885ECF8);
const uint32_t kSoundCount = 0x08C2416C, kSoundTable = 0x08C2414C, kLabelSource = 0x08BF07BC,
               kLabelStyles = 0x088EE220, kMovieSeekDone = 0x088523F4, kCardFlagPairs = 0x08873080;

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

/* 0885F2DC (v): when bit 0x10000000 is clear, adds a serial (bits 16 and up) and that bit, bit 0x100000 when the
 * result is not below the sound count, and bit 0x200000 when the sound is busy. Answers the id */
static void swap_SoundIdMake(SwapCtx &x) {
    const uint32_t v = A(x, 0);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = v;
    x.c->r[2] = v & 0x10000000;
    if (x.c->r[2] != 0) x.c->r[2] = v;
    else {
        const uint32_t s = go(x, tSoundSerial);
        x.c->r[3] = v | (s << 16);
        uint32_t id = x.c->r[3] | 0x10000000;
        x.c->r[2] = id < W(x, kSoundCount) ? 1 : 0;
        if (x.c->r[2] == 0) { x.c->r[2] = 0x100000; id |= 0x100000; }
        x.c->r[16] = id;
        if (go(x, tSoundBusy, id, 32) != 0) { x.c->r[2] = 0x200000; id |= 0x200000; }
        x.c->r[16] = id;
        x.c->r[2] = id;
    }
    pop(x, 16, 12, {{16, 8}});
}
REG(SoundIdMake, false, nullptr)

/* 08854004 (a, b, c, kind): for kinds 13 and 14 finds a label for a and draws it with style 34 or 35; other kinds
 * just answer a */
static void swap_LabelKindDraw(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), c = A(x, 2), kind = A(x, 3);
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    x.c->r[17] = b; x.c->r[16] = c;
    x.c->r[3] = kLabelSource;
    x.c->r[2] = 14;
    if (kind == 14) x.c->r[18] = 35;
    else {
        x.c->r[2] = 13;
        if (kind == 13) x.c->r[18] = 34;
    }
    if (kind != 13 && kind != 14) x.c->r[2] = a;
    else {
        const uint32_t l = go(x, tLabelFind, a, W(x, kLabelSource));
        x.c->r[3] = x.c->r[18] << 3;
        x.c->r[2] = kLabelStyles;
        go(x, tLabelDraw, l, b, c, kLabelStyles + x.c->r[3]);
    }
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}
REG(LabelKindDraw, false, nullptr)

/* 08852370 (m, n): when the movie is not closing (bit 3 at +136), keeps frame n and posts a read of that frame's
 * 2 KB-aligned data; otherwise marks the frame as -1 */
static void swap_MovieSeekFrame(SwapCtx &x) {
    const uint32_t m = A(x, 0), n = A(x, 1);
    push(x, 16, 12, {});
    x.c->r[3] = (uint32_t)((int32_t)((uint32_t)(int32_t)x.at<int8_t>(m + 136) << 28) >> 31);
    x.c->r[10] = m;
    if (x.c->r[3] != 0) {
        x.c->r[3] = 0xFFFFFFFF;
        W(x, m + 164) = 0xFFFFFFFF;
    } else {
        W(x, m + 164) = n;
        const uint32_t size = W(x, m + 204);
        const int64_t p = (int64_t)(int32_t)n * (int32_t)size;
        x.c->lo = (uint32_t)p; x.c->hi = (uint32_t)(p >> 32);
        const uint32_t start = (W(x, m + 188) + 2047) & 0xFFFFF800;
        const uint32_t at = x.c->lo << 11;
        x.c->r[3] = at;
        x.c->r[2] = size * 5;
        x.callLocal(tJobPost, W(x, m + 128), m, W(x, m + 148) + at, start + at, (size * 5) << 12, kMovieSeekDone, m,
                    R(x, 11));
    }
    pop(x, 16, 12, {});
}
REG(MovieSeekFrame, false, nullptr)

/* 08843A04 (heap, p, q, size): swaps two blocks of `size` bytes through a temporary block, which is then freed */
static void swap_BlockSwap(SwapCtx &x) {
    const uint32_t heap = A(x, 0), p = A(x, 1), q = A(x, 2), size = A(x, 3);
    push(x, 32, 28, {{20, 24}, {19, 20}, {18, 16}, {17, 12}, {16, 8}});
    x.c->r[17] = size; x.c->r[19] = p; x.c->r[18] = q; x.c->r[20] = heap;
    const uint32_t t = go(x, tTempAlloc, heap, size);
    x.c->r[16] = t;
    go(x, tCopy, t, p, size);
    go(x, tCopy, p, q, size);
    go(x, tCopy, q, t, size);
    if (t != 0) go(x, tTempFree, heap, t);
    pop(x, 32, 28, {{20, 24}, {19, 20}, {18, 16}, {17, 12}, {16, 8}});
}
REG(BlockSwap, false, nullptr)

/* 0883E468 (): sets flag 3 for every card id 4007 to 6957, then the 83 (card, flag) pairs of a fixed table, and
 * applies flag group 23 */
static void swap_CardFlagsResetAll(SwapCtx &x) {
    push(x, 16, 12, {{16, 8}});
    for (uint32_t id = 4007; id < 6958; id++) {
        x.c->r[16] = id;
        go(x, tCardFlagSet, id & 0xFFFF, 3);
        x.c->r[16] = id + 1;
        x.c->r[2] = (int32_t)(id + 1) < 6958 ? 1 : 0;
    }
    for (uint32_t i = 0; i < 166; i += 2) {
        x.c->r[16] = i;
        x.c->r[3] = i << 1;
        const uint32_t e = kCardFlagPairs + x.c->r[3];
        x.c->r[2] = e;
        go(x, tCardFlagSet, x.at<uint16_t>(e), x.at<uint16_t>(e + 2));
        x.c->r[16] = i + 2;
        x.c->r[2] = (i + 2) < 166 ? 0x08870000 : 0;
    }
    go(x, tFlagApply, go(x, tFlagLookup, 23));
    pop(x, 16, 12, {{16, 8}});
}
REG(CardFlagsResetAll, false, nullptr)

/* 0886355C (i, offset): finds the record named by the two values at +288 of entry i (396 bytes each) and answers
 * its data address plus offset, or 0 */
static void swap_RecordFieldAddress(SwapCtx &x) {
    const uint32_t i = A(x, 0), offset = A(x, 1);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = i; x.c->r[16] = offset;
    const uint32_t base = go(x, tRecordBase);
    x.c->r[3] = i * 396;
    const uint32_t e = base + x.c->r[3];
    x.c->r[2] = e;
    const uint32_t r = go(x, tRecordFind, x.at<uint16_t>(e + 288), x.at<uint16_t>(e + 290));
    if (r == 0) x.c->r[2] = 0;
    else {
        const uint32_t d = go(x, tRecordData, r);
        x.c->r[2] = d == 0 ? 0 : d + offset;
    }
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(RecordFieldAddress, false, nullptr)

/* 0885BCC4 (v): in the sorted table of sound range starts, the index of the range that holds v (16 bits); -1 when
 * there is no table */
static void swap_SoundRangeIndex(SwapCtx &x) {
    const uint32_t v = A(x, 0);
    const uint32_t count = W(x, kSoundCount), table = W(x, kSoundTable);
    x.c->r[6] = count; x.c->r[5] = table;
    if (table == 0 || count == 0) { x.c->r[2] = 0xFFFFFFFF; return; }
    x.c->r[4] = v & 0xFFFF;
    int32_t i = 0;
    for (; i < (int32_t)count; i++) {
        x.c->r[3] = (uint32_t)i << 1;
        const uint32_t start = x.at<uint16_t>(W(x, table + 32) + x.c->r[3]);
        x.c->r[1] = x.c->r[4] < start ? 1 : 0;
        if (x.c->r[1] != 0) { x.c->r[7] = (uint32_t)i; x.c->r[2] = (uint32_t)i - 1; return; }
    }
    x.c->r[7] = (uint32_t)i;
    x.c->r[2] = (uint32_t)i - 1;
}
REG(SoundRangeIndex, true, nullptr)

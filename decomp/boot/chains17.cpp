/* BOOT swaps: a seventeenth set of short call chains: two effect commands, reading and resetting a file header's
 * size, random capital letters, a save entry flag and finding a sound by its id (see small.h, README.md). */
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

const uint32_t tEffectRun = off(0x08825774), tFileHeader = off(0x0882F924), tFileSize = off(0x0882FAC0),
               tFileSend = off(0x0883246C), tMemSet = off(0x0880E140), tSaveEntry = off(0x0883DE3C);
const uint32_t kEffectPair = 0x088F8888, kFileBusy = 0x089020C8, kFileMark = 0x1A464845, kSoundRecords = 0x08C21A98;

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
/* 08825928 / 08825A60 (a, b, s, k): kind 5 runs the effect with s's three values (B also passes s's fourth
 * value onwards and 1); kind 6 clears the effect pair; others do nothing */
void effectCommand(SwapCtx &x, bool more) {
    const uint32_t s = A(x, 2), k = A(x, 3);
    push(x, 16, 12, {});
    x.c->r[4] = kEffectPair; x.c->r[3] = s + 16;
    if (k == 5) {
        x.callLocal(tEffectRun, W(x, s + 16), W(x, s + 20), W(x, s + 24), more ? s + 28 : 0, more ? 1 : 0, R(x, 9),
                    R(x, 10), R(x, 11));
    } else {
        if (k == 6) { W(x, kEffectPair) = 0; W(x, kEffectPair + 4) = 0; }
        x.c->r[2] = 0;
    }
    pop(x, 16, 12, {});
}
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

static void swap_EffectCommandA(SwapCtx &x) { effectCommand(x, false); }
REG(EffectCommandA, false, nullptr)
static void swap_EffectCommandB(SwapCtx &x) { effectCommand(x, true); }
REG(EffectCommandB, false, nullptr)

/* 0882FE30 (f, w, h): reads the width and height stored in a file's header (reading the header first when the file
 * starts with its mark); both -1 when there is no file */
static void swap_FileHeaderSizeGet(SwapCtx &x) {
    uint32_t f = A(x, 0);
    const uint32_t pw = A(x, 1), ph = A(x, 2);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = pw; x.c->r[16] = ph;
    if (f == 0) {
        x.c->r[3] = 0xFFFFFFFF; W(x, ph) = 0xFFFFFFFF; W(x, pw) = 0xFFFFFFFF;
    } else {
        x.c->r[5] = W(x, f); x.c->r[3] = kFileMark;
        if (x.c->r[5] == kFileMark) { f = go(x, tFileHeader); x.c->r[4] = f; }
        W(x, pw) = H(x, f + 32);
        x.c->r[3] = H(x, f + 34); W(x, ph) = x.c->r[3];
    }
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(FileHeaderSizeGet, false, nullptr)

/* 0882FD78 (f): puts a file's header size back to its start value and sends the file on again */
static void swap_FileHeaderReset(SwapCtx &x) {
    const uint32_t f = A(x, 0);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = f;
    if (f != 0) {
        x.c->r[3] = W(x, f); x.c->r[2] = kFileMark;
        const uint32_t hd = x.c->r[3] == kFileMark ? go(x, tFileHeader) : f;
        x.c->r[16] = hd;
        W(x, kFileBusy) = 0;
        const uint32_t v = (uint32_t)(int32_t)x.at<int16_t>(hd + 36);
        x.c->r[2] = v; x.at<uint16_t>(hd + 32) = (uint16_t)v;
        go(x, tFileSize, f, H(x, hd + 32));
        go(x, tFileSend, hd, W(x, hd), 0);
    }
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(FileHeaderReset, false, nullptr)

/* 08869208 (buf): clears 8 bytes and fills the start with 1 to 8 random capital letters; answers 0 */
static void swap_RandomLetters(SwapCtx &x) {
    const uint32_t buf = A(x, 0);
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    x.c->r[18] = buf;
    const uint32_t n = go(x, fn::RandomRange, 1, 8);
    x.c->r[16] = n;
    go(x, tMemSet, buf, 0, 8);
    uint32_t i = 0;
    for (; i < n; i++) {
        x.c->r[17] = i;
        const uint32_t ch = go(x, fn::RandomRange, 65, 90);
        x.c->r[3] = buf + i; x.at<uint8_t>(buf + i) = (uint8_t)ch;
    }
    x.c->r[17] = i; x.c->r[2] = 0;
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    x.c->r[2] = 0;
}
REG(RandomLetters, false, nullptr)

/* 0883E15C (id, on): sets or clears the 0x80 flag of save entry id */
static void swap_SaveEntryFlagSet(SwapCtx &x) {
    const uint32_t id = A(x, 0), on = A(x, 1);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = on;
    const uint32_t e = go(x, tSaveEntry, id & 0xFFFF);
    if (e != 0) {
        x.c->r[4] = on != 0 ? 128 : 0;
        x.c->r[5] = x.at<uint8_t>(e + 1);
        x.c->r[3] = (x.c->r[5] & 0xFFFFFF7Fu) | x.c->r[4];
        x.at<uint8_t>(e + 1) = (uint8_t)x.c->r[3];
    }
    pop(x, 16, 12, {{16, 8}});
}
REG(SaveEntryFlagSet, false, nullptr)

/* 0885F274 (id): the 280-byte sound record that sound id points to, when the record still holds that id; 0 for ids
 * without the 0x20000000 mark (a record whose number byte is negative is answered as it is) */
static void swap_SoundIdRecord(SwapCtx &x) {
    const uint32_t id = A(x, 0);
    if (!(id & 0x20000000)) { x.ret(0); return; }
    const uint32_t n = (id >> 16) & 0xFF;
    x.c->r[5] = n;
    const uint32_t p = kSoundRecords + n * 280;
    const uint32_t b = (uint32_t)(int32_t)x.at<int8_t>(p + 48);
    x.c->r[3] = b;
    if ((int32_t)b < 0) { x.ret(p); return; }
    if (b != n) { x.ret(0); return; }
    x.c->r[3] = id & 0xFFFF;
    x.c->r[4] = H(x, p + 28);
    x.ret(x.c->r[4] == x.c->r[3] ? p : 0);
}
REG(SoundIdRecord, true, nullptr)

/* BOOT swaps: a thirty-fourth set of short call chains: finding a chunk of one of two kinds, filling in a command
 * header (two variants) and checking a peer name against the known peers (see small.h, README.md). */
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

const uint32_t tChunkFind = off(0x08835424), tFillBytes = off(0x0880E140), tBytesCompare = off(0x0880DC98);
const uint32_t kCmdHeader = 0x08BF0CCC, kPeerTable = 0x08E26970;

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

/* 088354E0 (obj, kind): looks up the object's chunks of kind 5 and kind 4; for kind 4 or 5 answers that chunk's
 * data (its start plus the offset stored in it), otherwise 0 */
static void swap_ChunkPairFind(SwapCtx &x) {
    const uint32_t obj = A(x, 0), kind = A(x, 1);
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    const uint32_t base = obj + 16;
    x.c->r[18] = base; x.c->r[16] = kind; x.c->r[17] = base + 4;
    const uint32_t c5 = go(x, tChunkFind, base, base + W(x, obj + 20), 5, 0);
    x.c->r[3] = W(x, base + 4);
    x.c->r[17] = c5;
    const uint32_t c4 = go(x, tChunkFind, base, base + x.c->r[3], 4, 0);
    x.c->r[3] = 4;
    if (kind == 4) {
        x.c->r[3] = W(x, c4 + 12);
        x.c->r[2] = c4 + x.c->r[3];
    } else if (kind == 5) {
        x.c->r[2] = c5 + W(x, c5 + 12);
    } else {
        x.c->r[2] = 0;
    }
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}
REG(ChunkPairFind, false, nullptr)

/* shared by the two header setters: clears the 16-byte command header, stores the 6-bit command, the value and the
 * length (16 when 0 is given) and sets the low two bits of the mode byte to `mode` */
static void commandHeaderSet(SwapCtx &x, uint32_t mode) {
    const uint32_t cmd = A(x, 0), value = A(x, 1), len = A(x, 2);
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    x.c->r[18] = cmd; x.c->r[17] = value; x.c->r[16] = len;
    go(x, tFillBytes, kCmdHeader, 0, 16);
    x.c->r[6] = x.at<uint8_t>(kCmdHeader);
    x.c->r[5] = cmd & 0x3F;
    x.c->r[4] = (x.c->r[6] & 0xFFFFFFC0) | x.c->r[5];
    x.at<uint8_t>(kCmdHeader) = (uint8_t)x.c->r[4];
    W(x, kCmdHeader + 4) = value;
    if ((len & 0xFFFF) != 0) {
        x.at<uint16_t>(kCmdHeader + 10) = (uint16_t)len;
    } else {
        x.c->r[4] = 16;
        x.at<uint16_t>(kCmdHeader + 10) = 16;
    }
    x.c->r[5] = x.at<uint8_t>(kCmdHeader + 12);
    x.c->r[4] = (x.c->r[5] & 0xFFFFFFFC) | mode;
    x.at<uint8_t>(kCmdHeader + 12) = (uint8_t)x.c->r[4];
    x.c->r[3] = 0x08BF0000;
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}

/* 088573A0 (command, value, length): fills in the command header with mode 1 */
static void swap_CommandHeaderSetOn(SwapCtx &x) { commandHeaderSet(x, 1); }
REG(CommandHeaderSetOn, false, nullptr)

/* 088572EC (command, value, length): fills in the command header with mode 0 */
static void swap_CommandHeaderSetOff(SwapCtx &x) { commandHeaderSet(x, 0); }
REG(CommandHeaderSetOff, false, nullptr)

/* 08866B3C (name): 1 when one of the 9 peer slots (164 bytes each) is in state 5 and holds this 6-byte name, else 0 */
static void swap_PeerNameKnown(SwapCtx &x) {
    const uint32_t name = A(x, 0);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = name;
    for (uint32_t i = 0; i < 9; i++) {
        x.c->r[16] = i;
        const uint32_t slot = kPeerTable + i * 164;
        x.c->r[3] = i * 164; x.c->r[4] = slot;
        x.c->r[3] = W(x, slot);
        x.c->r[2] = 5;
        if (x.c->r[3] != 5) continue;
        if (go(x, tBytesCompare, name, slot + 8, 6) == 0) {
            x.c->r[2] = 1;
            pop(x, 16, 12, {{17, 8}, {16, 4}});
            return;
        }
    }
    x.c->r[16] = 9;
    x.c->r[2] = 0;
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(PeerNameKnown, false, nullptr)

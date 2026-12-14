/* BOOT swaps: a thirtieth set of short call chains: counting down peer timeouts, two more fixed card sets, a lookup
 * by byte key and a small message handler for an on/off value (see small.h, README.md). */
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

const uint32_t tPeerExpire = off(0x08868A78);
const uint32_t kPeerTable = 0x08E26970, kByteKeyTable = 0x088ECC48;

/* 1 when id is one of the eight, else 0 */
void inSet(SwapCtx &x, uint32_t id, const uint32_t (&set)[8]) {
    x.c->r[2] = 0;
    for (uint32_t v : set)
        if (id == v) { x.c->r[2] = 1; return; }
}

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

/* 08866D70 (): for each of the 9 peers in state 2, counts its timer down by one; a peer whose timer has run out is
 * passed to the expiry function instead */
static void swap_PeerTimeoutTick(SwapCtx &x) {
    push(x, 16, 12, {{16, 8}});
    for (uint32_t i = 0; i < 9; i++) {
        x.c->r[16] = i;
        const uint32_t rec = kPeerTable + i * 164;
        x.c->r[5] = rec;
        x.c->r[4] = W(x, rec);
        x.c->r[3] = 2;
        if (x.c->r[4] != 2) continue;
        x.c->r[3] = W(x, rec + 4);
        x.c->r[4] = rec + 4;
        if ((int32_t)x.c->r[3] > 0) {
            x.c->r[3]--;
            W(x, rec + 4) = x.c->r[3];
        } else {
            go(x, tPeerExpire, i);
        }
    }
    x.c->r[16] = 9;
    x.c->r[3] = 0;
    pop(x, 16, 12, {{16, 8}});
}
REG(PeerTimeoutTick, false, nullptr)

/* 0884E1F8 (card): 1 for cards 5648, 5649, 5653, 5658, 5781, 5854, 6250 and 6531, else 0 */
static void swap_CardInSetB(SwapCtx &x) {
    static const uint32_t kSet[8] = {6531, 6250, 5854, 5781, 5658, 5653, 5649, 5648};
    inSet(x, A(x, 0), kSet);
}
REG(CardInSetB, true, nullptr)

/* 0884E4D8 (card): 1 for cards 4115, 4264, 4275, 4648, 6044, 6256, 6257 and 6258, else 0 */
static void swap_CardInSetC(SwapCtx &x) {
    static const uint32_t kSet[8] = {6258, 6257, 6256, 6044, 4648, 4275, 4264, 4115};
    inSet(x, A(x, 0), kSet);
}
REG(CardInSetC, true, nullptr)

/* 088406E8 (key): finds the key among the 111 sorted 6-byte entries of a fixed table (the key is the first byte) and
 * answers the low 4 bits of the entry's fifth byte, or -1 (binary search) */
static void swap_ByteKeyLookup(SwapCtx &x) {
    const uint32_t key = A(x, 0);
    x.c->r[5] = kByteKeyTable;
    int32_t lo = 0, hi = 110;
    for (;;) {
        x.c->r[7] = (uint32_t)hi; x.c->r[8] = (uint32_t)lo;
        x.c->r[1] = hi < lo ? 1 : 0;
        if (x.c->r[1] != 0) { x.c->r[2] = 0xFFFFFFFF; return; }
        int32_t s = lo + hi;
        if (s < 0) s++;
        const int32_t mid = s >> 1;
        x.c->r[6] = (uint32_t)mid;
        const uint32_t entry = kByteKeyTable + (uint32_t)mid * 6;
        x.c->r[3] = entry;
        const uint32_t v = x.at<uint8_t>(entry);
        if (v == key) { x.c->r[2] = x.at<uint8_t>(entry + 4) & 0xF; return; }
        x.c->r[2] = v;
        x.c->r[1] = (int32_t)v < (int32_t)key ? 1 : 0;
        if (x.c->r[1] == 0) hi = mid - 1;
        else lo = mid + 1;
    }
}
REG(ByteKeyLookup, true, nullptr)

/* 0884AFA0 (value, _, item, message): handles the messages of an on/off value: 258 turns it off and 257 on (both
 * answer 0), 5 answers 1 when it is off, 2 copies the item's word at +16 into it and 1 just answers 4; other
 * messages answer 0 */
static void swap_FlagMessageHandle(SwapCtx &x) {
    const uint32_t value = A(x, 0), item = A(x, 2), msg = A(x, 3);
    switch (msg) {
    case 258: x.c->r[2] = 258; W(x, value) = 0; x.c->r[2] = 0; return;
    case 257: W(x, value) = 1; x.c->r[2] = 0; return;
    case 5: x.c->r[2] = W(x, value) == 0 ? 1 : 0; return;
    case 2: x.c->r[3] = W(x, item + 16); W(x, value) = x.c->r[3]; x.c->r[2] = 4; return;
    case 1: x.c->r[2] = 4; return;
    default: x.c->r[2] = 0; return;
    }
}
REG(FlagMessageHandle, false, nullptr)

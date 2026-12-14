/* BOOT swaps: a nineteenth set of short call chains: three six-card checks, removing an item from a linked list,
 * adding to a capped save value, running a kind 5 effect and a card's save word address (see small.h, README.md). */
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

const uint32_t tSystemSave = off(0x0883D698), tCardIndex = off(0x0884B434), tAttrIs9 = off(0x0884C1BC),
               tSaveBase = off(0x0883F7D4), tEffectRun = off(0x088249C0);
const uint32_t kEffectState = 0x088F8884;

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
/* answers 1 when id is one of the six listed card ids */
void sixCheck(SwapCtx &x, std::initializer_list<uint32_t> ids) {
    const uint32_t id = A(x, 0);
    for (uint32_t v : ids) if (id == v) { x.c->r[2] = 1; return; }
    x.c->r[2] = 0;
}
}  // namespace

#define REG(Name, pure, regions) static SwapReg reg_##Name({"BOOT." #Name, MODULE, fn::Name, swap_##Name, pure, regions});

/* 0884C690 (id): 1 for cards 6334, 6111, 5972, 5817, 5816 and 4475 */
static void swap_CardIsSixA(SwapCtx &x) { sixCheck(x, {6334, 6111, 5972, 5817, 5816, 4475}); }
REG(CardIsSixA, true, nullptr)

/* 0884CC38 (id): 1 for cards 6322, 6321, 6089, 6088, 6087 and 5422 */
static void swap_CardIsSixB(SwapCtx &x) { sixCheck(x, {6322, 6321, 6089, 6088, 6087, 5422}); }
REG(CardIsSixB, true, nullptr)

/* 0884CF50 (id): 1 for cards 6957, 6956, 6955, 6954, 4756 and 4753 */
static void swap_CardIsSixC(SwapCtx &x) { sixCheck(x, {6957, 6956, 6955, 6954, 4756, 4753}); }
REG(CardIsSixC, true, nullptr)

/* 0885C1D4 (list, item): takes item out of a two-way linked list (its links sit at the list's link offset) and
 * lowers the list's count */
static void swap_ListRemove(SwapCtx &x) {
    const uint32_t list = A(x, 0), item = A(x, 1);
    const uint32_t off16 = x.at<uint16_t>(list + 10);
    const uint32_t link = item + off16;
    /* each link is read again after every write: an item may point at itself */
    x.c->r[6] = off16; x.c->r[7] = link; x.c->r[5] = item;
    const uint32_t prev = W(x, link);
    if (prev != 0) { x.c->r[5] = prev + off16; W(x, prev + off16 + 4) = W(x, link + 4); }
    else W(x, list) = W(x, link + 4);
    const uint32_t next = W(x, link + 4);
    x.c->r[6] = next;
    if (next != 0) { x.c->r[5] = next + x.at<uint16_t>(list + 10); W(x, x.c->r[5]) = W(x, link); }
    else W(x, list + 4) = W(x, link);
    W(x, link + 4) = 0;
    W(x, link) = 0;
    x.c->r[3] = (uint32_t)x.at<uint16_t>(list + 8) - 1;
    x.at<uint16_t>(list + 8) = (uint16_t)x.c->r[3];
}
REG(ListRemove, false, nullptr)

/* 0883FE2C (i, d): adds d to save entry i's value, keeping it between 0 and 8000 */
static void swap_SaveEntryAddCapped(SwapCtx &x) {
    const uint32_t i = A(x, 0), d = A(x, 1);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = i; x.c->r[16] = d;
    const uint32_t base = go(x, tSaveBase, i, d);
    const uint32_t p = base + i * 18;
    x.c->r[4] = p;
    const uint32_t v = x.at<uint16_t>(p + 16) + d;
    x.c->r[3] = v;
    if ((int32_t)v >= 0) {
        x.at<uint16_t>(p + 16) = (uint16_t)v;
        x.c->r[3] = x.at<uint16_t>(p + 16);
        x.c->r[1] = (int32_t)x.c->r[3] < 8001 ? 1 : 0;
        if (x.c->r[1] == 0) { x.c->r[3] = 8000; x.at<uint16_t>(p + 16) = 8000; }
    } else x.at<uint16_t>(p + 16) = 0;
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(SaveEntryAddCapped, false, nullptr)

/* 08824ACC (a, b, c, kind): for kind 5 runs the effect with the three values at c+16 (the third only when the effect
 * state's mode is not 1); answers 0 for other kinds */
static void swap_EffectKind5Run(SwapCtx &x) {
    const uint32_t c = A(x, 2), kind = A(x, 3);
    push(x, 16, 12, {});
    const uint32_t st = W(x, kEffectState);
    x.c->r[3] = st;
    const uint32_t v = c + 16;
    x.c->r[6] = v;
    if (kind != 5) x.c->r[2] = 0;
    else {
        x.c->r[3] = x.at<uint8_t>(st + 24);
        x.c->r[2] = 1;
        go(x, tEffectRun, W(x, v), W(x, v + 4), x.c->r[3] != 1 ? W(x, v + 8) : 0);
    }
    pop(x, 16, 12, {});
}
REG(EffectKind5Run, false, nullptr)

/* 0883DE3C (id): the address of the card's word in the system save (+5468, four bytes per card), or 0 for no card
 * or a card with attribute 9 */
static void swap_CardSaveWordAddress(SwapCtx &x) {
    const uint32_t id = A(x, 0);
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    x.c->r[18] = id;
    x.c->r[17] = go(x, tSystemSave, id);
    x.c->r[16] = go(x, tCardIndex, id);
    if (x.c->r[16] == 0) x.c->r[2] = 0;
    else if (go(x, tAttrIs9, id) == 0) x.c->r[2] = x.c->r[17] + (x.c->r[16] << 2) + 5468;
    else x.c->r[2] = 0;
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}
REG(CardSaveWordAddress, false, nullptr)

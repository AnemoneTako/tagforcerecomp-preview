/* BOOT swaps: a sixteenth set of short call chains: a handle pass-on, free sound slots, a sound entry's address,
 * a sound player state, a panel's last value, a frame slot check, the steps on entering a scene and a sound group
 * start (see small.h, README.md). */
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

const uint32_t tHandleGet = off(0x0883599C), tHandleUse = off(0x088399A4), tSoundFirst = off(0x0885BE3C),
               tSoundFind = off(0x0885BD30), tSoundPlayer = off(0x0883F4EC), tPanelAlloc = off(0x0883CC7C),
               tSlotBusy = off(0x08866B3C), tSlotFree = off(0x08866BCC), tSceneA = off(0x08833E88),
               tSceneB = off(0x0882E88C), tSceneC = off(0x08856DA0), tSceneD = off(0x08838DA8),
               tSceneE = off(0x08838920), tSceneF = off(0x08835578), tGroupHandle = off(0x08834D34),
               tGroupPlay = off(0x08856208);
const uint32_t kSoundUsed = 0x08C21914, kSlotCount = 0x08E2692C, kSlotTable = 0x08E26930, kGroupOn = 0x08BF07D4,
               kGroupInfo = 0x08BF07BC, kGroupNotes = 0x088EE7C8;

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

/* 08836B60 (a, b..h): gets a handle for a, then passes the handle on with the other seven arguments */
static void swap_PassHandleOn(SwapCtx &x) {
    uint32_t v[7];
    for (int i = 0; i < 7; i++) v[i] = A(x, i + 1);
    push(x, 32, 28, {{22, 24}, {21, 20}, {20, 16}, {19, 12}, {18, 8}, {17, 4}, {16, 0}});
    for (int i = 0; i < 7; i++) x.c->r[22 - i] = v[i];
    const uint32_t hd = go(x, tHandleGet);
    x.callLocal(tHandleUse, hd, v[0], v[1], v[2], v[3], v[4], v[5], v[6]);
    pop(x, 32, 28, {{22, 24}, {21, 20}, {20, 16}, {19, 12}, {18, 8}, {17, 4}, {16, 0}});
}
REG(PassHandleOn, false, nullptr)

/* 0885E9C0 (n): the bits of the first n free sound slots (bits that are 0 in the used mask), or 0 when there are
 * fewer than n */
static void swap_SoundFreeSlots(SwapCtx &x) {
    int32_t n = (int32_t)A(x, 0);
    uint32_t r3 = W(x, kSoundUsed), r5 = 1, r2 = 0, r6 = ~r3;
    for (;;) {
        if (r6 == 0) { r2 = 0; break; }
        r3 = r6 & 1;
        if (r3 != 0) {
            n--;
            r2 |= r5;
            if (n <= 0) break;
        }
        r6 >>= 1; r5 <<= 1;
    }
    x.c->r[3] = r3; x.c->r[4] = (uint32_t)n; x.c->r[5] = r5; x.c->r[6] = r6;
    x.ret(r2);
}
REG(SoundFreeSlots, true, nullptr)

/* 0885BE7C (id): the address of sound id's 32-byte record inside its group, or 0 */
static void swap_SoundEntryAddress(SwapCtx &x) {
    const uint32_t id = A(x, 0);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = id;
    const uint32_t first = go(x, tSoundFirst);
    x.c->r[16] = first;
    const uint32_t e = go(x, tSoundFind, id);
    if ((int32_t)first < 0 || e == 0) x.c->r[2] = 0;
    else {
        x.c->r[4] = W(x, e + 8);
        x.c->r[3] = ((id & 0xFFFF) - first) << 5;
        x.c->r[2] = e + x.c->r[4] + x.c->r[3];
    }
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(SoundEntryAddress, false, nullptr)

/* 088634C4 (): 2 when the sound player is in mode 2; else 1 when both its counts are at least 2, otherwise 0 */
static void swap_SoundPlayerState(SwapCtx &x) {
    push(x, 16, 12, {});
    const uint32_t p = go(x, tSoundPlayer);
    x.c->r[3] = x.at<uint8_t>(p + 282);
    uint32_t r = 2;
    if (x.c->r[3] != 2) {
        x.c->r[3] = H(x, p + 288);
        if ((int32_t)x.c->r[3] < 2) r = 0;
        else r = (int32_t)H(x, p + 684) < 2 ? 0 : 1;
    }
    x.c->r[4] = r; x.c->r[2] = r;
    pop(x, 16, 12, {});
}
REG(SoundPlayerState, false, nullptr)

/* 08851880 (k): the value of the panel's last entry when it has kind k, else 15 */
static void swap_PanelLastValue(SwapCtx &x) {
    const uint32_t k = A(x, 0);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = k;
    const uint32_t p = go(x, tPanelAlloc);
    x.c->r[3] = W(x, p);
    if (x.c->r[3] == 0) x.c->r[2] = 15;
    else {
        const uint32_t q = p + (x.c->r[3] - 1) * 8;
        x.c->r[4] = q + 12;
        x.c->r[3] = H(x, q + 16);
        x.c->r[2] = k & 0xFFFF;
        x.c->r[2] = x.c->r[3] == x.c->r[2] ? H(x, q + 14) : 15;
    }
    pop(x, 16, 12, {{16, 8}});
}
REG(PanelLastValue, false, nullptr)

/* 08866D08 (): frees every frame slot (6-byte entries) that is no longer busy */
static void swap_FrameSlotsCheck(SwapCtx &x) {
    push(x, 16, 12, {{16, 8}});
    uint32_t i = 0;
    while ((int32_t)i < (int32_t)W(x, kSlotCount)) {
        x.c->r[16] = i;
        if (go(x, tSlotBusy, kSlotTable + 6 * i) == 0) go(x, tSlotFree, i);
        i++;
    }
    x.c->r[16] = i; x.c->r[3] = 0;
    pop(x, 16, 12, {{16, 8}});
}
REG(FrameSlotsCheck, false, nullptr)

/* 0883C0A0 (s): the steps on entering scene s: its timing (30 or 60 a second), setup, two values, its area and two
 * resets; answers 1 */
static void swap_SceneEnterSteps(SwapCtx &x) {
    const uint32_t s = A(x, 0);
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = s;
    go(x, tSceneA, W(x, s + 20), W(x, s + 24) == 30 ? 30 : 60);
    go(x, tSceneB, s);
    go(x, tSceneC, W(x, s + 4), W(x, s + 8));
    go(x, tSceneD, s + 12);
    go(x, tSceneE);
    go(x, tSceneF);
    pop(x, 16, 12, {{16, 8}});
    x.c->r[2] = 1;
}
REG(SceneEnterSteps, false, nullptr)

/* 088569A8 (a, b, c, d): when sound groups are on, plays a with b, c and note entry d (8-byte entries) */
static void swap_SoundGroupStart(SwapCtx &x) {
    const uint32_t a = A(x, 0), b = A(x, 1), cc = A(x, 2), d = A(x, 3);
    push(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
    x.c->r[17] = b; x.c->r[16] = cc; x.c->r[18] = d;
    x.c->r[3] = kGroupInfo;
    if (W(x, kGroupOn) == 0) x.c->r[2] = a;
    else {
        const uint32_t hd = go(x, tGroupHandle, a, W(x, kGroupInfo + 24));
        x.c->r[3] = d << 3;
        go(x, tGroupPlay, hd, b, cc, kGroupNotes + (d << 3));
    }
    pop(x, 16, 12, {{18, 8}, {17, 4}, {16, 0}});
}
REG(SoundGroupStart, false, nullptr)

/* BOOT swaps: a twenty-fifth set of short call chains: giving sound channels to a record, a sound's state flags,
 * composing a 4x4 matrix, refreshing the peer list and copying a directory entry's name (see small.h, README.md). */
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

const uint32_t tSoundRecord = off(0x0885F360), tMatIdentity = off(0x0881C3C0), tMatFromAxes = off(0x0881B6D8),
               tVecNormal = off(0x0881B7DC), tMatTranslate = off(0x0881C5E8), tMatCopy = off(0x0881C5B0),
               tPeerBegin = off(0x08866D08), tAddressFind = off(0x08866C8C), tPeerDrop = off(0x088687C8),
               tPeerEvent = off(0x088674A8), tNameCopy = off(0x0881128C);
const uint32_t kChannelMask = 0x08C21914, kSoundRecords = 0x08C21A98, kPeers = 0x08E26970, kPeerDirty = 0x08E26FF4;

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

/* 0885EA10 (mask, n): marks the channels in mask as used and points each of them (12-byte entries after the mask) at
 * sound record n (280 bytes each), clearing its two state bytes */
static void swap_SoundChannelsAssign(SwapCtx &x) {
    uint32_t mask = A(x, 0);
    const uint32_t n = A(x, 1);
    W(x, kChannelMask) = W(x, kChannelMask) | mask;
    const uint32_t rec = kSoundRecords + n * 280;
    x.c->r[6] = rec;
    x.c->r[5] = kChannelMask;
    x.c->r[3] = kSoundRecords;
    uint32_t i = 0;
    while (mask != 0) {
        x.c->r[3] = mask & 1;
        if (x.c->r[3] != 0) {
            x.c->r[3] = kChannelMask + i * 12;
            W(x, x.c->r[3] + 4) = rec;
            x.at<uint8_t>(x.c->r[3] + 8) = 0;
            x.at<uint8_t>(x.c->r[3] + 9) = 0;
        }
        mask >>= 1;
        i++;
    }
    x.c->r[4] = 0;
    x.c->r[7] = i;
}
REG(SoundChannelsAssign, false, nullptr)

/* 0885EBB0 (id): the state flags of a sound: 1 or 32 (bit 0x2000 set or not), plus 4 for bit 0x80 and 2 for bit
 * 0x1000; 0 when the sound is missing or free */
static void swap_SoundStateFlags(SwapCtx &x) {
    push(x, 16, 12, {{16, 8}});
    x.c->r[16] = 0;
    const uint32_t r = go(x, tSoundRecord);
    uint32_t f = 0;
    if (r != 0 && x.at<int8_t>(r + 48) >= 0) {
        const uint32_t s = x.at<uint16_t>(r + 40);
        x.c->r[3] = s;
        f = (s & 0x2000) ? 1 : 32;
        if (s & 0x80) f |= 4;
        if (s & 0x1000) f |= 2;
    } else if (r != 0) x.c->r[3] = (uint32_t)(int32_t)x.at<int8_t>(r + 48);
    x.c->r[16] = f;
    x.c->r[2] = f;
    pop(x, 16, 12, {{16, 8}});
}
REG(SoundStateFlags, false, nullptr)

/* 0881DC60 (out, pos, dir, up): builds a matrix from two direction vectors and a position on the stack and copies it
 * to out; answers out */
static void swap_Matrix4Compose(SwapCtx &x) {
    const uint32_t out = A(x, 0), pos = A(x, 1), dir = A(x, 2), up = A(x, 3);
    push(x, 112, 100, {{20, 96}, {19, 92}, {18, 88}, {17, 84}, {16, 80}});
    const uint32_t sp = x.c->r[29];
    x.c->r[19] = out; x.c->r[18] = dir; x.c->r[16] = up; x.c->r[20] = pos;
    x.c->r[17] = sp + 64;
    go(x, tMatIdentity, sp);
    go(x, tMatFromAxes, sp + 64, up, dir);
    x.c->r[17] = sp + 32;
    go(x, tVecNormal, sp, sp + 64);
    go(x, tVecNormal, sp + 32, dir);
    go(x, tMatFromAxes, sp + 16, sp + 32, sp);
    go(x, tMatTranslate, sp, sp, pos);
    go(x, tMatCopy, out, sp);
    x.c->r[2] = out;
    pop(x, 112, 100, {{20, 96}, {19, 92}, {18, 88}, {17, 84}, {16, 80}});
}
REG(Matrix4Compose, false, nullptr)

/* 08867960 (): for each of the 9 peers (164 bytes each) in state 5 whose address is no longer in the address list,
 * drops the peer; then clears the dirty mark and raises event 22 */
static void swap_PeerListRefresh(SwapCtx &x) {
    push(x, 16, 12, {{16, 8}});
    go(x, tPeerBegin);
    for (uint32_t i = 0; i < 9; i++) {
        x.c->r[16] = i;
        const uint32_t e = kPeers + i * 164;
        x.c->r[3] = W(x, e);
        x.c->r[2] = 5;
        if (x.c->r[3] != 5) continue;
        if ((int32_t)go(x, tAddressFind, e + 8) < 0) go(x, tPeerDrop, i);
    }
    x.c->r[16] = 9;
    W(x, kPeerDirty) = 0;
    x.c->r[2] = 0x08E20000;
    go(x, tPeerEvent, 22);
    pop(x, 16, 12, {{16, 8}});
}
REG(PeerListRefresh, false, nullptr)

/* 088339AC (dir, n, name): walks the 8-byte entries from +16 of dir up to entry n (stopping at an empty one); copies
 * that entry's name to `name` and answers the address of its data, or 0 when the entry is empty */
static void swap_DirEntryNameCopy(SwapCtx &x) {
    const uint32_t dir = A(x, 0), n = A(x, 1), name = A(x, 2);
    push(x, 16, 12, {{17, 8}, {16, 4}});
    x.c->r[17] = dir;
    uint32_t e = dir + 16, i = 0, v;
    for (;;) {
        v = W(x, e);
        x.c->r[3] = v;
        if (v == 0) break;
        x.c->r[2] = (int32_t)i < (int32_t)n ? 1 : 0;
        if (x.c->r[2] == 0) break;
        i++;
        e += 8;
    }
    x.c->r[16] = e;
    x.c->r[4] = i;
    if (v == 0) x.c->r[2] = 0;
    else {
        go(x, tNameCopy, name, dir + v);
        x.c->r[2] = dir + W(x, e + 4);
    }
    pop(x, 16, 12, {{17, 8}, {16, 4}});
}
REG(DirEntryNameCopy, false, nullptr)

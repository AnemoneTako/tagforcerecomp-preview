/* Packed native target references and command submission. */
#include "card_descriptor.h"
#include <algorithm>
#include <cstddef>
#include <cstring>

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace fn {
constexpr uint32_t ResolveAndValidateFieldOperand = offsetOf(0x09F0E974);
constexpr uint32_t AppendPackedCardRef = offsetOf(0x09F0E618);
constexpr uint32_t ReadPersistedOperandIdentity = offsetOf(0x09F0E918);
constexpr uint32_t EnqueueSelectedOperandCommand = offsetOf(0x09F2FDC8);
constexpr uint32_t EnqueueNativeActionPacket = offsetOf(0x09F38F00);
}
constexpr uint32_t kOperandCount = 7;
constexpr uint32_t kInlineOperands = 8;
constexpr uint32_t kInlineCapacity = 5;
constexpr uint32_t kOverflowToken = 0x12;
constexpr uint32_t kOverflowRing = 0x10CE78;
constexpr uint32_t kRingSize = 128;
constexpr uint32_t kPhysicalKeyMask = 0x1FF;
constexpr uint32_t kSelectionCommand = 0x29;
constexpr uint32_t kCommandOwner = 0x8000;

/* a0=context, a1=owner, a2=zone, a3=key. No r2 assignment in the native
 * helper. No independent bounds check: caller owns the operand capacity. */
void swap_AppendPackedCardRef(SwapCtx &x) {
    const uint32_t context = x.arg(0);
    const uint16_t packed = uint16_t((x.arg(1) & 1u) | ((x.arg(2) & 15u) << 1)
        | ((x.arg(3) & kPhysicalKeyMask) << 5));
    GuestStack frame(x, 16);
    x.at<uint16_t>(frame.addr() + 12) = packed;
    const uint8_t count = x.at<uint8_t>(context + kOperandCount);
    x.at<uint8_t>(context + kOperandCount) = uint8_t(count + 1);
    x.at<uint16_t>(context + kInlineOperands + 2u * count) = packed;
}
SwapReg reg_AppendPackedCardRef({"libduel_eng.AppendPackedCardRef", MODULE,
    fn::AppendPackedCardRef, swap_AppendPackedCardRef});

struct OperandContext {
    uint8_t unknown00[6];
    uint8_t count6, count7;
    uint16_t operands[kInlineCapacity];
    uint16_t overflowToken;
};
static_assert(offsetof(OperandContext, count6) == 6 && offsetof(OperandContext, count7) == kOperandCount);
static_assert(offsetof(OperandContext, operands) == kInlineOperands);
static_assert(offsetof(OperandContext, overflowToken) == kOverflowToken);

uint32_t operandAddress(SwapCtx &x, uint32_t context, uint32_t index) {
    // A negative signed index still selects the inline address calculation.
    if (int32_t(index) < int32_t(kInlineCapacity))
        return context + kInlineOperands + 2u * index;
    const auto token = x.at<OperandContext>(context).overflowToken;
    const int32_t position = int32_t(token + index - kInlineCapacity) % int32_t(kRingSize);
    return x.addr(kOverflowRing) + 2u * uint32_t(position);
}

uint32_t operandKey(SwapCtx &x, uint32_t address) {
    return (x.at<uint16_t>(address) >> 5) & kPhysicalKeyMask;
}

void swap_ReadPersistedOperandIdentity(SwapCtx &x) {
    x.ret(operandKey(x, operandAddress(x, x.arg(0), x.arg(1))));
}
SwapReg reg_ReadPersistedOperandIdentity({"libduel_eng.ReadPersistedOperandIdentity", MODULE,
    fn::ReadPersistedOperandIdentity, swap_ReadPersistedOperandIdentity, true});

constexpr uint32_t kSerialCardTable = 0x110458;
constexpr uint32_t kFieldOffset = kFieldCardSlots - kDuelPlayerRecords;
static_assert(kFieldOffset == 48 && offsetof(DuelCardUidEntry, uidLowSource) == 1);

void coordinateRegion(SwapCtx &x, Regions &out) {
    if (x.arg(2)) out.emplace_back(x.arg(2), sizeof(uint32_t));
}

uint32_t operandZone(uint8_t low) { return (low >> 1) & 15u; }

// EU A3174: r4 context, r5 signed index, r6 optional coordinate. The write
// precedes every rejection. The final register values depend on the exit.
void resolveAndValidateFieldOperand(SwapCtx &x) {
    const auto context = x.arg(0), index = x.arg(1), output = x.arg(2);
    const auto address = operandAddress(x, context, index);
    auto &r = x.c->r;
    if (output) {
        const auto low = x.at<uint8_t>(address);
        r[7] = low & 1u;
        const uint32_t coordinate = r[7] | (operandZone(low) << 8);
        // Output can overlap the context. Subsequent reads see the new bytes.
        std::memcpy(x.mem(output), &coordinate, sizeof(coordinate));
    }

    const auto &counts = x.at<OperandContext>(context);
    r[6] = counts.count6;
    r[1] = counts.count6 < counts.count7;
    if (int32_t(index) >= std::max(counts.count6, counts.count7)) {
        r[3] = 0;
        return x.ret(0);
    }

    const auto low = x.at<uint8_t>(address);
    const auto zone = operandZone(low);
    r[5] = zone;
    r[1] = zone < uint32_t(kFieldZoneCount);
    if (!r[1]) {
        r[3] = zone;
        r[4] = low;
        return x.ret(0);
    }

    const auto owner = low & 1u;
    const auto player = descriptorPlayerRecord(x, owner);
    x.c->hi = 0;
    x.c->lo = owner * kPlayerRecordStride;
    r[7] = descriptorPlayerRecord(x, 0);
    r[4] = player;
    r[6] = player + zone * kFieldCardSlotStride;
    const auto slot = r[6] + kFieldOffset;
    if (!descriptorCardId(x, slot)) {
        r[3] = 0;
        return x.ret(0);
    }

    const auto actualKey = descriptorPhysicalKey(x, slot);
    const auto savedKey = operandKey(x, address);
    r[3] = actualKey;
    r[4] = actualKey & 1u;
    r[5] = savedKey;
    if (savedKey != actualKey) return x.ret(0);

    const auto &serial = x.at<DuelCardUidEntry>(x.addr(kSerialCardTable) + savedKey * sizeof(DuelCardUidEntry));
    const auto metadata = (serial.uidLowSource >> 5) & 3u;
    r[3] = metadata;
    x.ret((x.at<uint8_t>(address + 1) >> 6) == metadata);
}
SwapReg fieldOperand({"libduel_eng.ResolveAndValidateFieldOperand", MODULE,
    fn::ResolveAndValidateFieldOperand, resolveAndValidateFieldOperand, false, coordinateRegion});

/* Native tail call: owner is tested for nonzero, not masked to one bit.
 * The ordinal is incremented before truncation to the packet halfword. */
void swap_EnqueueSelectedOperandCommand(SwapCtx &x) {
    const uint32_t command = kSelectionCommand | (x.arg(0) ? kCommandOwner : 0u);
    x.ret(x.callLocal(fn::EnqueueNativeActionPacket, command,
        uint16_t(x.arg(1)), uint16_t(x.arg(2)), uint16_t(x.arg(3) + 1u),
        x.arg(4), x.arg(5), x.arg(6), x.arg(7)));
}
SwapReg reg_EnqueueSelectedOperandCommand({"libduel_eng.EnqueueSelectedOperandCommand", MODULE,
    fn::EnqueueSelectedOperandCommand, swap_EnqueueSelectedOperandCommand});
} // namespace

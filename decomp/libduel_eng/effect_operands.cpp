/* Packed native target references and command submission. */
#include "duel_data.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace fn {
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

/* a0=context, a1=index; r2=nine-bit key, not the complete packed reference.
 * Native index comparison and ring remainder are signed. Preserve the
 * signed remainder even outside the ordinary nonnegative index domain. */
void swap_ReadPersistedOperandIdentity(SwapCtx &x) {
    const uint32_t context = x.arg(0), index = x.arg(1);
    uint32_t address;
    if (index < kInlineCapacity || index >= 0x80000000u) {
        address = context + kInlineOperands + 2u * index;
    } else {
        const uint32_t sum = uint32_t(x.at<uint16_t>(context + kOverflowToken))
            + index - kInlineCapacity;
        uint32_t ringIndex = sum & (kRingSize - 1);
        if ((sum & 0x80000000u) && ringIndex)
            ringIndex -= kRingSize;
        address = x.addr(kOverflowRing) + 2u * ringIndex;
    }
    x.ret((x.at<uint16_t>(address) >> 5) & kPhysicalKeyMask);
}
SwapReg reg_ReadPersistedOperandIdentity({"libduel_eng.ReadPersistedOperandIdentity", MODULE,
    fn::ReadPersistedOperandIdentity, swap_ReadPersistedOperandIdentity, true});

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

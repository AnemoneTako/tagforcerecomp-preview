/* Shared native packet and context adapters. Preserve residual register values. */
#pragma once
#include "effect_context.h"
namespace duel_eng {
namespace native_adapter {
constexpr uint32_t kEnqueue=0xCD700, kOwnerFlag=0x8000;
constexpr uint32_t kAppendCoordinate=0xA2D1C,kPersistCoordinate=0xA2EAC;
inline uint32_t commandFor(uint32_t command,uint32_t owner) { return command | (owner ? kOwnerFlag : 0); }
inline uint32_t pairBytes(uint32_t low,uint32_t high) { return (low & 255u) | ((high & 255u) << 8); }
inline void enqueue(SwapCtx &x,uint32_t command,uint32_t first,uint32_t second,uint32_t third,uint32_t nativeR2) {
    x.ret(nativeR2);
    x.ret(contextCall(x,kEnqueue,command,first,second,third));
}
/* Byte +21 encodes the owner in bit1 and the four-bit coordinate in bits2–5.
 * Reset both counts only for the native reset-and-persist entry. */
template<bool Reset> inline void payloadCoordinate(SwapCtx &x) {
    GuestStack frame(x,16);
    const uint32_t context=x.arg(0);
    if (Reset) {x.at<uint8_t>(context+6)=0; x.at<uint8_t>(context+7)=0;}
    const uint32_t packed=x.at<uint8_t>(context+21);
    x.ret(packed<<26);
    contextCall(x,Reset?kPersistCoordinate:kAppendCoordinate,context,(packed>>1)&1u,(packed>>2)&15u,x.arg(3));
    x.ret(1);
}
} // namespace native_adapter
} // namespace duel_eng

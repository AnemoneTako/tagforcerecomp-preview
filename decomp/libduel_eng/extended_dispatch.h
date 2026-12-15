#pragma once
#include "effect_context.h"
#include <stddef.h>

namespace duel_eng::extended_dispatch {
// All addresses below are relative to the EU module base. Unknown native
// helpers retain descriptive caller-side labels until their contracts are mapped.
struct Context {
    uint16_t cardId, packedSource, serialFlags;
    uint8_t unknown06[14];
    uint32_t payload;
};
static_assert(sizeof(Context)==24 && offsetof(Context,payload)==20);
inline Context &ctx(SwapCtx &x,uint32_t a) { return x.at<Context>(a); }
inline uint32_t source(SwapCtx &x,uint32_t a) { return ctx(x,a).packedSource & 255u; }
inline uint32_t event(SwapCtx &x,uint32_t a) { return (ctx(x,a).packedSource>>6)&63u; }
inline uint32_t owner(SwapCtx &x,uint32_t a) { return source(x,a)&1u; }
inline uint32_t zone(SwapCtx &x,uint32_t a) { return (source(x,a)>>1)&31u; }
inline uint32_t payloadByte21(SwapCtx &x,uint32_t a) { return (ctx(x,a).payload>>8)&255u; }
constexpr uint32_t kPhase=0x111C6C,kTurnPlayer=0x111C60,kBattleSide=0x10C5A0,kDispatchWord=0x10CF94;
constexpr uint32_t kRecordStride=0xFAC,kRecordCount=0x10E4F8,kRecordGate=0x10E4FC,kSlotId=0x10E522,kSlotWord=0x10E528,kSlotStride=20;
inline uint32_t word(SwapCtx &x,uint32_t offset) { return x.at<uint32_t>(x.addr(offset)); }
inline uint32_t recordWord(SwapCtx &x,uint32_t offset,uint32_t player) { return word(x,offset+player*kRecordStride); }
inline uint32_t invoke(SwapCtx &x,uint32_t fn,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3) { return contextCall(x,fn,a0,a1,a2,a3); }
inline uint32_t call(SwapCtx &x,uint32_t fn) { return invoke(x,fn,x.arg(0),x.arg(1),x.arg(2),x.arg(3)); }
inline uint32_t first(SwapCtx &x,uint32_t fn,uint32_t a0) { return invoke(x,fn,a0,x.arg(1),x.arg(2),x.arg(3)); }
inline uint32_t pair(SwapCtx &x,uint32_t fn,uint32_t a0,uint32_t a1) { return invoke(x,fn,a0,a1,x.arg(2),x.arg(3)); }
inline int32_t signedValue(uint32_t v) { return static_cast<int32_t>(v); }
namespace native {
constexpr uint32_t Query5B564=0x5B564, RequestBD2E8=0xBD2E8, Query5C4D8=0x5C4D8, Dispatch5DB80=0x5DB80, Request2DF0C=0x2DF0C, Request2DD64=0x2DD64;
constexpr uint32_t Query677A4=0x677A4, Request2DEC4=0x2DEC4, Query5BE3C=0x5BE3C, Request2DDDC=0x2DDDC, Query5C4A0=0x5C4A0, Dispatch62AC8=0x62AC8, Dispatch610BC=0x610BC, Query5C440=0x5C440;
constexpr uint32_t Query6779C=0x6779C, QueryFixedCard=0xE0F04, Query67910=0x67910, QueryE2580=0xE2580, QueryE1AB0=0xE1AB0, QueryD8574=0xD8574, QueryE8644=0xE8644, QueryB8C28=0xB8C28, Query67844=0x67844;
constexpr uint32_t Query6A070=0x6A070, QueryE2354=0xE2354, Query6799C=0x6799C, Query678B8=0x678B8, QueryDF2F8=0xDF2F8, Query5BEB4=0x5BEB4, QueryE8818=0xE8818, QueryE2D00=0xE2D00, QueryE950C=0xE950C;
constexpr uint32_t Query6FB8C=0x6FB8C, Query49480=0x49480, QueryDEFA0=0xDEFA0, QueryDA28C=0xDA28C, QueryD8914=0xD8914, Query67A50=0x67A50, QueryE2BB0=0xE2BB0, Query705FC=0x705FC, Query67810=0x67810, Query49118=0x49118, QueryEA298=0xEA298;
constexpr uint32_t RequestC0AF4=0xC0AF4, RequestBE1CC=0xBE1CC, Dispatch7B33C=0x7B33C, Dispatch7A2DC=0x7A2DC, Dispatch7B748=0x7B748, Dispatch79EA0=0x79EA0, Dispatch8EF2C=0x8EF2C, Dispatch93090=0x93090;
}
// All chained calls restore original a0/a1; residual a2..a7 and r2
// remain those left by the gate. Do not normalize its result before calling.
enum class Gate { Nonzero, One, Nonpositive };
inline bool passes(uint32_t v,Gate g) { return g==Gate::Nonzero?v!=0:g==Gate::One?v==1:signedValue(v)<=0; }
template<uint32_t GateFn,uint32_t Next,Gate Policy=Gate::Nonzero,bool Boolean=false> void chained(SwapCtx &x) {
    GuestStack frame(x,16);const auto a=x.arg(0),b=x.arg(1),v=call(x,GateFn);
    if(!passes(v,Policy)){x.ret(Policy==Gate::One?v:0);return;}
    const auto result=pair(x,Next,a,b);x.ret(Boolean?uint32_t(result!=0):result);
}
template<uint32_t GateFn,uint32_t Next> void ownerChained(SwapCtx &x) {
    GuestStack frame(x,16);const auto a=x.arg(0),b=x.arg(1),s=source(x,a);x.ret(s);
    if(!first(x,GateFn,s&1u)){x.ret(0);return;}x.ret(pair(x,Next,a,b));
}
template<uint32_t Event,uint32_t Yes,uint32_t No> void eventDispatch(SwapCtx &x) {
    GuestStack frame(x,16);const auto e=event(x,x.arg(0));x.ret(Event);x.ret(call(x,e==Event?Yes:No));
}
template<uint32_t Fn> void recordGate(SwapCtx &x) {
    GuestStack frame(x,16);const auto player=owner(x,x.arg(0));const auto v=recordWord(x,kRecordGate,player);
    x.ret(v);if(v)x.ret(invoke(x,Fn,x.arg(0),x.arg(1),player,x.arg(3)));
}
} // namespace duel_eng::extended_dispatch

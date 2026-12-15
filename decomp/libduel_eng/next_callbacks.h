#pragma once
#include "effect_context.h"
#include <stddef.h>
namespace duel_eng::next_callbacks {
// Exact-width guest fields; unresolved native helpers retain address-derived names.
struct SourceHeader { uint16_t cardId, packedSource, serialFlags; };
struct SourceBytes { uint16_t cardId; uint8_t sourceLow, sourceHigh; };
struct PayloadView { uint8_t unknown00[21]; uint8_t payload21, payload22; };
static_assert(offsetof(SourceHeader, packedSource) == 2 && offsetof(SourceHeader, serialFlags) == 4);
static_assert(offsetof(SourceBytes, sourceLow) == 2 && offsetof(SourceBytes, sourceHigh) == 3);
static_assert(offsetof(PayloadView, payload21) == 21 && offsetof(PayloadView, payload22) == 22);
inline uint32_t card(SwapCtx &x,uint32_t a){return x.at<SourceHeader>(a).cardId;}
inline uint32_t packed(SwapCtx &x,uint32_t a){return x.at<SourceHeader>(a).packedSource;}
inline uint32_t source(SwapCtx &x,uint32_t a){return x.at<SourceBytes>(a).sourceLow;}
inline uint32_t owner(SwapCtx &x,uint32_t a){return source(x,a)&1u;}
inline uint32_t event(SwapCtx &x,uint32_t a){return (packed(x,a)>>6)&63u;}
inline uint32_t serial(SwapCtx &x,uint32_t a){return (x.at<SourceHeader>(a).serialFlags>>6)&511u;}
inline uint32_t sourceHigh(SwapCtx &x,uint32_t a){return x.at<SourceBytes>(a).sourceHigh;}
inline uint32_t payload21(SwapCtx &x,uint32_t a){return x.at<PayloadView>(a).payload21;}
inline uint32_t payload22(SwapCtx &x,uint32_t a){return x.at<PayloadView>(a).payload22;}
constexpr uint32_t kPhase=0x111C6C,kTurnPlayer=0x111C60;
inline uint32_t word(SwapCtx &x,uint32_t o){return x.at<uint32_t>(x.addr(o));}
inline int32_t signedValue(uint32_t v){return static_cast<int32_t>(v);}
inline uint32_t invoke(SwapCtx &x,uint32_t fn,uint32_t a,uint32_t b,uint32_t c,uint32_t d){return contextCall(x,fn,a,b,c,d);}
inline uint32_t call(SwapCtx &x,uint32_t fn){return invoke(x,fn,x.arg(0),x.arg(1),x.arg(2),x.arg(3));}
inline uint32_t first(SwapCtx &x,uint32_t fn,uint32_t a){return invoke(x,fn,a,x.arg(1),x.arg(2),x.arg(3));}
inline uint32_t pair(SwapCtx &x,uint32_t fn,uint32_t a,uint32_t b){return invoke(x,fn,a,b,x.arg(2),x.arg(3));}
constexpr uint32_t Dispatch5887C=0x5887C;
constexpr uint32_t Dispatch5C3F8=0x5C3F8;
constexpr uint32_t Dispatch6F2FC=0x6F2FC;
constexpr uint32_t Dispatch7263C=0x7263C;
constexpr uint32_t Gate5A540=0x5A540;
constexpr uint32_t Gate5BAB8=0x5BAB8;
constexpr uint32_t Gate5BE3C=0x5BE3C;
constexpr uint32_t Gate5C4D8=0x5C4D8;
constexpr uint32_t Gate6779C=0x6779C;
constexpr uint32_t Gate67844=0x67844;
constexpr uint32_t Gate678B8=0x678B8;
constexpr uint32_t Gate67A50=0x67A50;
constexpr uint32_t Gate6E984=0x6E984;
constexpr uint32_t GateE80AC=0xE80AC;
constexpr uint32_t Query49118=0x49118;
constexpr uint32_t Query49480=0x49480;
constexpr uint32_t Query5BEB4=0x5BEB4;
constexpr uint32_t Query6C8C0=0x6C8C0;
constexpr uint32_t QueryB8C28=0xB8C28;
constexpr uint32_t QueryD8574=0xD8574;
constexpr uint32_t QueryD8914=0xD8914;
constexpr uint32_t QueryDA7EC=0xDA7EC;
constexpr uint32_t QueryDADC0=0xDADC0;
constexpr uint32_t QueryDAFF0=0xDAFF0;
constexpr uint32_t QueryDF088=0xDF088;
constexpr uint32_t QueryDF1D4=0xDF1D4;
constexpr uint32_t QueryE0F04=0xE0F04;
constexpr uint32_t QueryE1AB0=0xE1AB0;
constexpr uint32_t QueryE2290=0xE2290;
constexpr uint32_t QueryE2F08=0xE2F08;
constexpr uint32_t QueryE381C=0xE381C;
constexpr uint32_t QueryE8290=0xE8290;
constexpr uint32_t QueryE8818=0xE8818;
constexpr uint32_t QueryE98CC=0xE98CC;
constexpr uint32_t Request2DD64=0x2DD64;
constexpr uint32_t Request2DDDC=0x2DDDC;
constexpr uint32_t RequestC04EC=0xC04EC;
constexpr uint32_t RequestC14B4=0xC14B4;
constexpr uint32_t RequestC16C8=0xC16C8;
constexpr uint32_t RequestC388C=0xC388C;
constexpr uint32_t RequestC3B18=0xC3B18;
constexpr uint32_t RequestCA7A4=0xCA7A4;
template<uint32_t Gate,uint32_t Request,uint32_t Flag> void requestPositiveCount(SwapCtx &x){
    const auto a=x.arg(0);
    if(event(x,a)!=35){
        x.ret(35);const auto count=call(x,Gate);
        if(signedValue(count)>0)invoke(x,Request,owner(x,a),count,0,Flag);
    }
    x.ret(1);
}
template<uint32_t Request> void dispatchResolvedSerial(SwapCtx &x){
    const auto a=x.arg(0);x.ret(uint32_t(x.at<SourceHeader>(a).serialFlags)<<17);
    const auto index=pair(x,QueryDF088,owner(x,a),serial(x,a));
    if(signedValue(index)>=0)pair(x,Request,owner(x,a),index);
    x.ret(1);
}
template<uint32_t Gate,uint32_t Next,uint32_t Card> void coordinateCardGate(SwapCtx &x){
    const auto a=x.arg(0),b=x.arg(1),s=source(x,a);x.ret(s<<26);
    if(!invoke(x,Gate,s&1u,(s>>1)&31u,Card,x.arg(3))){x.ret(0);return;}
    x.ret(pair(x,Next,a,b));
}
} // namespace duel_eng::next_callbacks

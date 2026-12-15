#pragma once
#include "effect_context.h"
#include <stddef.h>
namespace duel_eng::player_gates {
struct SourceHeader { uint16_t cardId, packedSource, serialFlags; };
struct SourceBytes { uint16_t cardId; uint8_t low, high; };
struct PayloadView { uint8_t unknown00[21]; uint8_t byte21; };
struct PlayerRecordPrefix { uint32_t lifePoints, unknown04, unknown08, handCount, deckCount, graveyardCount, unknown18, unknown1C; };
static_assert(offsetof(SourceHeader, serialFlags)==4 && offsetof(SourceBytes,high)==3);
static_assert(offsetof(PayloadView,byte21)==21 && offsetof(PlayerRecordPrefix,unknown1C)==28);
constexpr uint32_t kPlayerRecords=0x10E4EC,kStride=0xFAC,kTurn=0x111C60,kPhase=0x111C6C;
inline uint32_t low(SwapCtx &x,uint32_t a){return x.at<SourceBytes>(a).low;}
inline uint32_t owner(SwapCtx &x,uint32_t a){return low(x,a)&1u;}
inline uint32_t card(SwapCtx &x,uint32_t a){return x.at<SourceHeader>(a).cardId;}
inline uint32_t event(SwapCtx &x,uint32_t a){return (x.at<SourceHeader>(a).packedSource>>6)&63u;}
inline uint32_t serialFlags(SwapCtx &x,uint32_t a){return x.at<SourceHeader>(a).serialFlags;}
inline uint32_t payload(SwapCtx &x,uint32_t a){return x.at<PayloadView>(a).byte21;}
inline uint32_t word(SwapCtx &x,uint32_t o){return x.at<uint32_t>(x.addr(o));}
inline const PlayerRecordPrefix &record(SwapCtx &x,uint32_t p){return x.at<PlayerRecordPrefix>(x.addr(kPlayerRecords+p*kStride));}
inline int32_t signedValue(uint32_t v){return static_cast<int32_t>(v);}
inline uint32_t invoke(SwapCtx &x,uint32_t fn,uint32_t a,uint32_t b,uint32_t c,uint32_t d){return contextCall(x,fn,a,b,c,d);}
inline uint32_t call(SwapCtx &x,uint32_t fn){return invoke(x,fn,x.arg(0),x.arg(1),x.arg(2),x.arg(3));}
inline uint32_t pair(SwapCtx &x,uint32_t fn,uint32_t a,uint32_t b){return invoke(x,fn,a,b,x.arg(2),x.arg(3));}
// Caller-side labels only: full semantics of native callees remain unproved.
constexpr uint32_t Dispatch67810=0x67810;
constexpr uint32_t Dispatch678B8=0x678B8;
constexpr uint32_t Dispatch67910=0x67910;
constexpr uint32_t Dispatch6799C=0x6799C;
constexpr uint32_t Dispatch67A50=0x67A50;
constexpr uint32_t Dispatch6A070=0x6A070;
constexpr uint32_t Dispatch6F990=0x6F990;
constexpr uint32_t Dispatch709BC=0x709BC;
constexpr uint32_t Dispatch71864=0x71864;
constexpr uint32_t Dispatch79CE4=0x79CE4;
constexpr uint32_t Gate5D938=0x5D938;
constexpr uint32_t Query491C8=0x491C8;
constexpr uint32_t QueryD8574=0xD8574;
constexpr uint32_t QueryD8878=0xD8878;
constexpr uint32_t QueryD8914=0xD8914;
constexpr uint32_t QueryDADC0=0xDADC0;
constexpr uint32_t QueryDEFA0=0xDEFA0;
constexpr uint32_t QueryE1B00=0xE1B00;
constexpr uint32_t QueryE243C=0xE243C;
constexpr uint32_t QueryE2F08=0xE2F08;
constexpr uint32_t QueryE93F0=0xE93F0;
constexpr uint32_t RequestC04EC=0xC04EC;
constexpr uint32_t RequestC16C8=0xC16C8;
constexpr uint32_t RequestC4F70=0xC4F70;
constexpr uint32_t kCriterion52BA8=0x52BA8;
constexpr uint32_t kCriterion54AF4=0x54AF4;
constexpr uint32_t kCriterionFC1A0=0xFC1A0;
constexpr uint32_t kCriterionFC328=0xFC328;
template<uint32_t Limit,uint32_t Next,bool Opponent=false> void deckGate(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0),p=owner(x,a);
    const auto count=record(x,Opponent?1u-p:p).deckCount;
    if(count<Limit){x.ret(0);return;}
    x.ret(count); x.ret(invoke(x,Next,a,x.arg(1),p,x.arg(3)));
}
template<uint32_t Gap> void lifePointGap(SwapCtx &x){
    const auto p=owner(x,x.arg(0));
    // Native addition wraps before the signed comparison.
    x.ret(signedValue(record(x,1u-p).lifePoints)>=signedValue(record(x,p).lifePoints+Gap));
}
template<uint32_t Next,bool RequirePresent> void coordinateGate(SwapCtx &x){
    GuestStack frame(x,16); const auto a=x.arg(0),b=x.arg(1),s=low(x,a); x.ret(s<<26);
    const auto result=invoke(x,QueryDADC0,s&1u,(s>>1)&31u,card(x,a),x.arg(3));
    if((result!=0)!=RequirePresent){x.ret(0);return;} x.ret(pair(x,Next,a,b));
}
} // namespace duel_eng::player_gates

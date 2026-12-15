/* EU source-state feasibility leaves. Unknown words retain neutral names. */
#include "card_descriptor.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
constexpr uint32_t kUnknownC5A0=0x10C5A0, kUnknownC5A4=0x10C5A4;
constexpr uint32_t kUnknownC5A8=0x10C5A8, kUnknownC5C0=0x10C5C0;
constexpr uint32_t kUnknownC610=0x10C610, kUnknownC5F0=0x10C5F0;
constexpr uint32_t kCountA=0x10E4FC, kCountB=0x10E4F8;
constexpr uint32_t kUnknownE508=0x10E508, kUnknownE500=0x10E500;
constexpr uint32_t kFlags=0x10E608;
uint32_t stride(SwapCtx &x,uint32_t owner) {
    const auto offset=(owner&1u)*kPlayerRecordStride;
    x.c->hi=0; x.c->lo=offset; return offset;
}
void event20SourceHalfword(SwapCtx &x) {
    x.c->r[3]=ctx::event(x,x.arg(0));
    if(x.c->r[3]!=20)return x.ret(0);
    x.c->r[3]=ctx::word(x,kUnknownC5A0);
    if(x.c->r[3]==ctx::word(x,kUnknownC5A4))return x.ret(0);
    const auto source=ctx::source(x,x.arg(0));
    const auto offset=stride(x,source);
    const auto zone=(source>>1)&31u;
    x.c->r[3]=zone;
    x.c->r[4]=x.addr(0x10E522)+offset;
    x.c->r[5]=offset; x.c->r[6]=source;
    x.ret(x.at<uint16_t>(x.c->r[4]+zone*kFieldCardSlotStride)!=0);
}
void event14PayloadThreshold(SwapCtx &x) {
    const auto source=x.arg(0), operand=x.arg(1);
    if(operand){x.c->r[3]=x.at<uint16_t>(operand); if(x.c->r[3]!=ctx::card(x,source))return x.ret(0);}
    x.c->r[3]=ctx::event(x,source);
    if(x.c->r[3]!=14)return x.ret(0);
    const auto owner=ctx::owner(x,source), payload=ctx::payload22(x,source);
    x.c->r[4]=payload; x.c->r[5]=owner; x.c->r[6]=source+20;
    x.c->r[3]=payload&1u;
    if(x.c->r[3]!=1u-owner)return x.ret(0);
    if(((payload>>5)&1u)!=owner)return x.ret(0);
    x.ret(x.at<uint16_t>(source+20)>=2000);
}
template<bool FaceUp>
void selectedSlotHalfwords(SwapCtx &x) {
    if(ctx::word(x,kUnknownC5A8))return x.ret(0);
    const auto zone=ctx::word(x,kUnknownC5C0);
    x.c->r[4]=zone*kFieldCardSlotStride;
    const auto offset=stride(x,ctx::word(x,kUnknownC5A4));
    x.c->r[3]=offset;
    const auto slot=x.addr(0x10E522)+offset+x.c->r[4];
    const bool visible=x.at<uint16_t>(slot+2)!=0;
    if(visible!=FaceUp)return x.ret(0);
    x.ret(x.at<uint16_t>(slot)!=0);
}
void sourceCountEvent35(SwapCtx &x) {
    const auto context=x.arg(0);
    const auto offset=stride(x,ctx::owner(x,context));
    x.c->r[5]=offset; x.c->r[3]=kPlayerRecordStride;
    x.c->r[1]=ctx::word(x,kCountA+offset)<2;
    if(x.c->r[1])return x.ret(0);
    x.c->r[3]=ctx::event(x,context);
    if(x.c->r[3]==35)return x.ret(1);
    if(ctx::word(x,kUnknownE508+offset)<4)return x.ret(0);
    x.ret(ctx::word(x,kUnknownE500+offset)==0);
}
void event22SelectedWord10(SwapCtx &x) {
    x.c->r[3]=ctx::event(x,x.arg(0));
    if(x.c->r[3]!=22)return x.ret(0);
    const auto key=x.at<uint16_t>(x.arg(0)+20)&511u;
    x.c->r[4]=ctx::word(x,kUnknownC610)==key;
    x.c->r[3]=x.c->r[4]*56;
    x.ret(ctx::word(x,kUnknownC5F0+x.c->r[3])==10);
}
void sourceSlotStateBits(SwapCtx &x) {
    const auto source=ctx::source(x,x.arg(0));
    const auto offset=stride(x,source), zone=(source>>1)&31u;
    x.c->r[4]=x.addr(0x10E52C)+offset;
    x.c->r[5]=offset; x.c->r[6]=source;
    x.c->r[3]=x.at<uint32_t>(x.c->r[4]+zone*kFieldCardSlotStride);
    x.ret((x.c->r[3]&((1u<<16)|(1u<<17)))!=0);
}
void eitherPlayerCount(SwapCtx &x) {
    const auto owner=ctx::owner(x,x.arg(0));
    x.c->r[5]=owner; x.c->r[4]=kPlayerRecordStride;
    auto offset=stride(x,owner); x.c->r[3]=offset;
    if(ctx::word(x,kCountA+offset))return x.ret(1);
    offset=stride(x,1u-owner); x.c->r[3]=offset;
    x.ret(ctx::word(x,kCountB+offset)!=0);
}
void event35OrSourceFlagClear(SwapCtx &x) {
    x.c->r[3]=ctx::event(x,x.arg(0));
    if(x.c->r[3]==35)return x.ret(1);
    x.c->r[4]=ctx::owner(x,x.arg(0));
    const auto offset=stride(x,x.c->r[4]); x.c->r[3]=offset;
    x.ret((ctx::word(x,kFlags+offset)&(1u<<18))==0);
}
SwapReg a({"libduel_eng.Event20SourceHalfword","libduel_eng",0x6C8C0,event20SourceHalfword,true});
SwapReg b({"libduel_eng.Event14PayloadThreshold","libduel_eng",0x6DC3C,event14PayloadThreshold,true});
SwapReg c({"libduel_eng.SelectedSlotHiddenHalfword","libduel_eng",0x6DE44,selectedSlotHalfwords<false>,true});
SwapReg d({"libduel_eng.SourceCountEvent35","libduel_eng",0x70BB8,sourceCountEvent35,true});
SwapReg e({"libduel_eng.Event22SelectedWord10","libduel_eng",0x7108C,event22SelectedWord10,true});
SwapReg f({"libduel_eng.SourceSlotStateBits","libduel_eng",0x72200,sourceSlotStateBits,true});
SwapReg g({"libduel_eng.SelectedSlotVisibleHalfword","libduel_eng",0x72950,selectedSlotHalfwords<true>,true});
SwapReg h({"libduel_eng.EitherPlayerCount","libduel_eng",0x73354,eitherPlayerCount,true});
SwapReg i({"libduel_eng.Event35OrSourceFlagClear","libduel_eng",0x76D28,event35OrSourceFlagClear,true});
}

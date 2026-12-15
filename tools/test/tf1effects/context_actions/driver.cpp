#include "duel_data.h"
#include <iostream>
#include <stdexcept>
static std::array<uint32_t,2> returns;
static unsigned count;
static uint32_t clobber;
static std::vector<std::array<uint32_t,14>> trace;
uint32_t SwapCtx::callLocal(uint32_t fn,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,uint32_t a4,uint32_t a5,uint32_t a6,uint32_t a7){
    trace.push_back({fn,c->r[2],c->r[29],a0,a1,a2,a3,a4,a5,a6,a7,at<uint16_t>(0x160008),at<uint16_t>(0x16000A),at<uint32_t>(0x160014)});
    if(count>=returns.size())throw std::runtime_error("unexpected third native call");
    const uint32_t args[]={a0,a1,a2,a3,a4,a5,a6,a7};
    for(unsigned i=0;i<8;++i)c->r[4+i]=clobber?args[i]^(clobber+0x1010101u*i+count):args[i];
    c->r[2]=returns[count++]; return c->r[2];
}
int main(){
    uint32_t off,base,src,card,serial,payload,phase,turn,battle,state,record0,record1,gate0,gate1,deck0,deck1,grave0,grave1,other0,other1,slotId,slotWord;
    std::vector<uint8_t> memory(0x1b0000);
    while(std::cin>>off>>base>>src>>card>>serial>>payload>>phase>>turn>>battle>>state>>record0>>record1>>gate0>>gate1>>deck0>>deck1>>grave0>>grave1>>other0>>other1>>slotId>>slotWord>>returns[0]>>returns[1]>>clobber){
        CPU cpu;SwapCtx x{&cpu,base,&memory};std::cin>>cpu.r[2];
        for(unsigned i=4;i<12;++i)std::cin>>cpu.r[i];
        cpu.r[29]=0x1a0000;cpu.r[31]=0xABCDEF00;
        x.at<uint16_t>(cpu.r[4])=uint16_t(card);x.at<uint16_t>(cpu.r[4]+2)=uint16_t(src);x.at<uint16_t>(cpu.r[4]+4)=uint16_t(serial);x.at<uint32_t>(cpu.r[4]+20)=payload; x.at<uint16_t>(cpu.r[4]+10)=uint16_t(slotId); x.at<uint16_t>(cpu.r[4]+12)=uint16_t(slotWord); x.at<uint16_t>(cpu.r[4]+8)=uint16_t(serial); x.at<uint16_t>(0x161000)=uint16_t(card^0x1234);
        x.at<uint32_t>(base+0x111C6C)=phase;x.at<uint32_t>(base+0x111C60)=turn;x.at<uint32_t>(base+0x10C5A0)=battle;x.at<uint32_t>(base+0x10CF94)=state;
        x.at<uint32_t>(base+0x10E4EC)=record0;x.at<uint32_t>(base+0x10E4EC+0xFAC)=record1;
        x.at<uint32_t>(base+0x10E4F8)=gate0;x.at<uint32_t>(base+0x10E4F8+0xFAC)=gate1;
        x.at<uint32_t>(base+0x10E4FC)=deck0;x.at<uint32_t>(base+0x10E4FC+0xFAC)=deck1;
        x.at<uint32_t>(base+0x10E500)=grave0;x.at<uint32_t>(base+0x10E500+0xFAC)=grave1;
        x.at<uint32_t>(base+0x10E508)=other0;x.at<uint32_t>(base+0x10E508+0xFAC)=other1;
        const uint32_t index=(src&1u)*0xFAC+((src>>1)&31u)*20;
        x.at<uint16_t>(base+0x10E522+index)=uint16_t(slotId);x.at<uint32_t>(base+0x10E528+index)=slotWord;
        count=0;trace.clear();registry().at(off)(x);
        std::cout<<cpu.r[2]<<' '<<cpu.r[29]<<' '<<count;
        for(const auto &item:trace)for(auto v:item)std::cout<<' '<<v;
        std::cout<<' '<<x.at<uint16_t>(0x160008)<<' '<<x.at<uint16_t>(0x16000A)<<' '<<x.at<uint32_t>(0x160014)<<'\n';
    }
}

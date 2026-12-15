#include "duel_data.h"
#include <iostream>
#include <algorithm>
#include <stdexcept>
static std::array<uint32_t,2> returns;
static unsigned count;
static std::vector<std::array<uint32_t,11>> trace;
uint32_t SwapCtx::callLocal(uint32_t fn,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,uint32_t a4,uint32_t a5,uint32_t a6,uint32_t a7){
    trace.push_back({fn,c->r[2],c->r[29],a0,a1,a2,a3,a4,a5,a6,a7});
    if(count>=returns.size())throw std::runtime_error("unexpected third native call");
    c->r[2]=returns[count++];c->r[4]=a0;c->r[5]=a1;c->r[6]=a2;c->r[7]=a3;return c->r[2];
}
int main(){
    uint32_t off,base,src,card,payload,phase,record0,record1,battle0,battle1;
    std::vector<uint8_t> memory(0x180000);
    while(std::cin>>off>>base>>src>>card>>payload>>phase>>record0>>record1>>battle0>>battle1>>returns[0]>>returns[1]){
        CPU cpu;SwapCtx x{&cpu,base,&memory};std::cin>>cpu.r[2];
        for(unsigned i=4;i<12;++i)std::cin>>cpu.r[i];
        cpu.r[29]=0x170000;cpu.r[31]=0xABCDEF00;
        x.at<uint16_t>(cpu.r[4])=uint16_t(card);x.at<uint16_t>(cpu.r[4]+2)=uint16_t(src);x.at<uint8_t>(cpu.r[4]+21)=uint8_t(payload);
        x.at<uint32_t>(base+0x111C6C)=phase;x.at<uint32_t>(base+0x10E4F8)=record0;x.at<uint32_t>(base+0x10E4F8+0xFAC)=record1;
        x.at<uint32_t>(base+0x10C5A4)=battle0;x.at<uint32_t>(base+0x10C5C0)=battle1;
        count=0;trace.clear();registry().at(off)(x);
        std::cout<<cpu.r[2]<<' '<<cpu.r[29]<<' '<<count;
        for(const auto &item:trace)for(auto v:item)std::cout<<' '<<v;
        std::cout<<'\n';
    }
}

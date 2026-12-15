#include "duel_data.h"
#include <algorithm>
#include <iostream>
#include <zlib.h>

namespace {
constexpr uint32_t Stack=0x208000, Memory=0x210000;
uint32_t leafResult;
std::vector<std::array<uint32_t,12>> trace;
uint32_t digest(SwapCtx &x){
    return crc32(crc32(0,x.memory->data()+x.base+0x10C000,0x6900),
                 x.memory->data()+0x200000,0x1000);
}
}
uint32_t SwapCtx::callLocal(uint32_t fn,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,
                            uint32_t a4,uint32_t a5,uint32_t a6,uint32_t a7){
    const uint32_t args[]={a0,a1,a2,a3,a4,a5,a6,a7};
    std::copy(args,args+8,c->r+4);
    trace.push_back({fn,a0,a1,a2,a3,a4,a5,a6,a7,c->r[2],c->r[29],digest(*this)});
    ret(leafResult);return leafResult;
}
int main(){
    uint32_t entry,base;
    while(std::cin>>entry>>base){
        CPU cpu;std::vector<uint8_t> mem(Memory);SwapCtx x{&cpu,base,&mem};cpu.r[29]=Stack;
        std::cin>>cpu.r[2];for(int i=4;i<12;++i)std::cin>>cpu.r[i];
        std::cin>>leafResult;unsigned n;std::cin>>n;
        for(unsigned i=0;i<n;++i){uint32_t a,v;std::cin>>a>>v;x.at<uint32_t>(a)=v;}
        trace.clear();registry().at(entry)(x);assert(cpu.r[29]==Stack);
        std::cout<<cpu.r[2]<<' '<<digest(x)<<' '<<trace.size();
        for(const auto &t:trace)for(auto v:t)std::cout<<' '<<v;
        std::cout<<'\n'<<std::flush;
    }
}

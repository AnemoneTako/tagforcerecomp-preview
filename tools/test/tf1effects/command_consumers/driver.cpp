#include "duel_data.h"
#include <iostream>
#include <algorithm>
#include <zlib.h>

namespace {
constexpr uint32_t Stack = 0x208000, Memory = 0x210000;
std::map<uint32_t,uint32_t> results;
std::vector<std::array<uint32_t,12>> trace;
uint32_t digest(SwapCtx &x) {
    return crc32(0,x.memory->data()+x.base+0x10C000,0x6900);
}
}
uint32_t SwapCtx::callLocal(uint32_t fn,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,
                            uint32_t a4,uint32_t a5,uint32_t a6,uint32_t a7) {
    const uint32_t args[]={a0,a1,a2,a3,a4,a5,a6,a7};
    std::copy(args,args+8,c->r+4);
    uint32_t h=digest(*this);
    if(fn==0xF68AC) h=crc32(h,memory->data()+a0,a1);
    if(fn==0xF7650) h=crc32(h,memory->data()+a1,a2);
    trace.push_back({fn,a0,a1,a2,a3,a4,a5,a6,a7,c->r[2],c->r[29],h});
    uint32_t result=results.at(fn);
    if(fn==0xF7650) std::memmove(memory->data()+a0,memory->data()+a1,a2);
    if(fn==0xEF910){
        registry().at(fn)(*this);
        result=c->r[2];
    }
    if(fn==0xE0C90 && a1==5515)result=results.at(0x100);
    if(fn==0xFC0F0)result=(a0&1)?22:21;
    if(fn==0xB88B4)++at<uint32_t>(base+0x10D8E8);
    if(fn==0xDF794)at<uint32_t>(base+0x111C58)^=result;
    ret(result);return result;
}
int main(){
    uint32_t entry,base;
    while(std::cin>>entry>>base){
        CPU cpu;std::vector<uint8_t> mem(Memory);SwapCtx x{&cpu,base,&mem};cpu.r[29]=Stack;
        std::cin>>cpu.r[2];for(int i=4;i<12;++i)std::cin>>cpu.r[i];
        unsigned n;std::cin>>n;results.clear();trace.clear();
        for(unsigned i=0;i<n;++i){uint32_t f,v;std::cin>>f>>v;results[f]=v;}
        std::cin>>n;for(unsigned i=0;i<n;++i){uint32_t a,v;std::cin>>a>>v;x.at<uint32_t>(a)=v;}
        assert(registry().count(entry));registry().at(entry)(x);
        assert(cpu.r[29]==Stack);
        std::cout<<cpu.r[2]<<' '<<digest(x)<<' '<<trace.size();
        for(const auto &t:trace)for(auto v:t)std::cout<<' '<<v;
        if(entry==0xEF910)std::cout<<' '<<cpu.r[4];
        std::cout<<'\n'<<std::flush;
    }
}

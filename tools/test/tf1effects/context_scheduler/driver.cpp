#include "duel_data.h"
#include <iostream>
#include <zlib.h>
#include <algorithm>
namespace {
constexpr uint32_t kStack=0x208000, kMemory=0x210000;
std::map<uint32_t,uint32_t> results;
uint32_t previousCard,previousClass;
std::vector<std::array<uint32_t,6>> trace;
uint32_t digest(SwapCtx &x){
    const auto *m=x.memory->data();
    uint32_t h=crc32(0,m+x.base+0x10C000,0x5D00);
    return crc32(h,m+0x200000,0x1000);
}
}
uint32_t SwapCtx::callLocal(uint32_t fn,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,
                            uint32_t a4,uint32_t a5,uint32_t a6,uint32_t a7){
    const uint32_t args[]={a0,a1,a2,a3,a4,a5,a6,a7};
    std::copy(args,args+8,c->r+4);
    uint32_t h=digest(*this);
    if(fn==0xEFA80)h=crc32(h,memory->data()+a2,12);
    trace.push_back({fn,a0,a1,a2,a3,h});
    assert(results.count(fn));
    uint32_t value=results.at(fn);
    if(fn==0xF7644){assert(uint64_t(a0)+a1<=memory->size());std::memset(memory->data()+a0,0,a1);}
    if(fn==0xF7650){assert(uint64_t(a0)+a2<=memory->size()&&uint64_t(a1)+a2<=memory->size());std::memmove(memory->data()+a0,memory->data()+a1,a2);}
    if(fn==0xFC1E8 && a0==previousCard)value=previousClass;
    ret(value);return value;
}
int main(){
    uint32_t entry,base;
    while(std::cin>>entry>>base){
        CPU cpu;std::vector<uint8_t> mem(kMemory);SwapCtx x{&cpu,base,&mem};cpu.r[29]=kStack;
        std::cin>>cpu.r[2];for(int i=4;i<12;++i)std::cin>>cpu.r[i];
        std::cin>>previousCard>>previousClass;
        unsigned n;std::cin>>n;results.clear();trace.clear();
        for(unsigned i=0;i<n;++i){uint32_t f,v;std::cin>>f>>v;results[f]=v;}
        std::cin>>n;for(unsigned i=0;i<n;++i){uint32_t a,v;std::cin>>a>>v;x.at<uint32_t>(a)=v;}
        assert(registry().count(entry));registry().at(entry)(x);
        assert(cpu.r[29]==kStack);
        std::cout<<cpu.r[2]<<' '<<digest(x)<<' '<<trace.size();
        for(const auto &t:trace)for(auto v:t)std::cout<<' '<<v;
        std::cout<<'\n'<<std::flush;
    }
}

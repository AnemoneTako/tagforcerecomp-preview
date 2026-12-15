#include "duel_data.h"
#include <iostream>
#include <zlib.h>
#include <algorithm>
namespace {
constexpr uint32_t kStack=0x208000, kMemory=0x210000;
std::map<uint32_t,uint32_t> results;
uint32_t matchId, otherClass, effectiveIndex;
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
    trace.push_back({fn,a0,a1,a2,a3,digest(*this)});
    uint32_t value=c->r[2];
    switch(fn){
    case 0xDE644: at<uint32_t>(a0)=at<uint32_t>(a1);break;
    case 0xDE650: std::swap(at<uint32_t>(a0),at<uint32_t>(a1));break;
    case 0xDE664: value=at<uint32_t>(a0)==at<uint32_t>(a1);break;
    case 0x478B8: assert(a0);value=results.at(fn)%a0;break;
    case 0xE1220: case 0xE1718: case 0xE193C: value=a0==0?results.at(fn):otherClass;break;
    case 0xDF5F4: value=a1%3==effectiveIndex?results.at(fn):0;break;
    case 0xE415C: value=a1%2;break;
    case 0xFC0F8: case 0xFC2D0: case 0xFC100:
    case 0xFC148: case 0xFC150: case 0xFC0F0:
        value=a0==matchId?results.at(fn):otherClass;break;
    case 0xDF3F0: value=a1==effectiveIndex?results.at(fn):otherClass;break;
    case 0xE9078: { // model the original delete helper, separately tested as an entry
        uint32_t r=base+0x10E4EC+(a0&1)*0xFAC;auto &count=at<uint32_t>(r+0x14);
        if(a1>=count){value=0;break;}
        --count;for(uint32_t i=a1;i<count;++i)at<uint32_t>(r+0x710+i*4)=at<uint32_t>(r+0x710+(i+1)*4);
        value=1;break;
    }
    default: value=results.at(fn);break;
    }
    ret(value);return value;
}
int main(){
    uint32_t entry,base;
    while(std::cin>>entry>>base){
        CPU cpu;std::vector<uint8_t> mem(kMemory);SwapCtx x{&cpu,base,&mem};cpu.r[29]=kStack;
        std::cin>>cpu.r[2];for(int i=4;i<12;++i)std::cin>>cpu.r[i];
        std::cin>>matchId>>otherClass>>effectiveIndex;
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

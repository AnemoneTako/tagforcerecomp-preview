#include "duel_data.h"
#include <algorithm>
#include <iostream>
#include <zlib.h>

namespace {
constexpr uint32_t kStack = 0x208000, kMemory = 0x210000;
std::map<uint32_t, uint32_t> results;
std::vector<std::array<uint32_t, 12>> trace;
uint32_t digest(SwapCtx &x) {
    const auto *m = x.memory->data();
    uint32_t h = crc32(0, m+x.base+0x10C000, 0x6900);
    return crc32(h, m+0x200000, 0x1000);
}
}
uint32_t SwapCtx::callLocal(uint32_t fn, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3,
                            uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7) {
    const uint32_t args[] = {a0,a1,a2,a3,a4,a5,a6,a7};
    std::copy(args,args+8,c->r+4);
    uint32_t h = digest(*this);
    if (fn==0xEFA80) h=crc32(h,memory->data()+a2-2,8);
    trace.push_back({fn,a0,a1,a2,a3,a4,a5,a6,a7,c->r[2],c->r[29],h});
    if (fn==0xEAF98) {
        at<uint32_t>(a2+28)=results.at(0x100);
        at<uint32_t>(a2+32)=results.at(0x104);
    }
    if (fn==0xF7650) {
        assert(uint64_t(a0)+a2<=memory->size() && uint64_t(a1)+a2<=memory->size());
        std::memmove(memory->data()+a0,memory->data()+a1,a2);
    }
    const uint32_t value=results.at(fn);
    ret(value); return value;
}
int main() {
    uint32_t entry,base;
    while (std::cin>>entry>>base) {
        CPU cpu; std::vector<uint8_t> mem(kMemory); SwapCtx x{&cpu,base,&mem}; cpu.r[29]=kStack;
        std::cin>>cpu.r[2]; for(int i=4;i<12;++i) std::cin>>cpu.r[i];
        unsigned n; std::cin>>n; results.clear(); trace.clear();
        for(unsigned i=0;i<n;++i){uint32_t f,v;std::cin>>f>>v;results[f]=v;}
        std::cin>>n;for(unsigned i=0;i<n;++i){uint32_t a,v;std::cin>>a>>v;x.at<uint32_t>(a)=v;}
        assert(registry().count(entry));registry().at(entry)(x);
        assert(cpu.r[29]==kStack);
        std::cout<<cpu.r[2]<<' '<<digest(x)<<' '<<trace.size();
        for(const auto &t:trace)for(auto v:t)std::cout<<' '<<v;
        std::cout<<'\n'<<std::flush;
    }
}

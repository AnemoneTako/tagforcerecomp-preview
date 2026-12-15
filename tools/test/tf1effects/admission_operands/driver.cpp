#include "duel_data.h"
#include <iostream>
#include <algorithm>
#include <array>
#include <iomanip>
static uint32_t responses, coordinate;
static std::vector<uint32_t> trace;
uint32_t SwapCtx::callLocal(uint32_t off,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,uint32_t a4,uint32_t a5,uint32_t a6,uint32_t a7) {
    uint32_t args[]{a0,a1,a2,a3,a4,a5,a6,a7};std::copy(args,args+8,c->r+4);
    trace.push_back(off);for(int i=0;i<4;i++)trace.push_back(args[i]);
    switch(off){
    case 0x654b0: for(int i=0;i<24;i++)trace.push_back(at<uint8_t>(a0+i));return responses;
    case 0xcd700: return responses;
    case 0xa3174: at<uint32_t>(a2)=coordinate;return responses&1;
    case 0x48f78: return responses&2;
    case 0xca1ac: return responses&4;
    case 0x780d8: return responses;
    case 0xeb5a8: at<uint32_t>(a2+20)=responses;at<uint32_t>(a2+24)=coordinate;return 0;
    default: throw std::logic_error("unexpected callee");
    }
}
int main(){
 uint32_t base,off,n;while(std::cin>>std::hex>>base>>off>>responses>>coordinate){
  CPU cpu{};std::vector<uint8_t> mem(0x210000);SwapCtx x{&cpu,base,&mem};cpu.r[29]=base+0x208000;cpu.r[2]=0x12345678;trace.clear();
  for(int i=4;i<12;i++)std::cin>>cpu.r[i];
  std::cin>>n;
  for(uint32_t i=0;i<n;i++){uint32_t addr,value;std::cin>>addr>>value;x.at<uint8_t>(base+addr)=uint8_t(value);}
  const auto it=std::find_if(registered.begin(),registered.end(),[&](const Swap&s){return s.offset==off;});assert(it!=registered.end());it->fn(x);assert(cpu.r[29]==base+0x208000);
  std::cout<<std::hex<<cpu.r[2]<<' '<<trace.size();for(auto v:trace)std::cout<<' '<<v;for(int i=0;i<544;i++)std::cout<<' '<<uint32_t(mem[0x201000+i]);std::cout<<'\n';
 }
}

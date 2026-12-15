#include "common/swap.h"
#include <array>
#include <vector>
#include <random>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#undef TRC
#undef HOOK
#define TRC(a) ((void)0)
#define HOOK(a) ((void)0)
void libduel_eng_f_09f4c238(CPU *);
void libduel_eng_f_09eb5640(CPU *);
#include "enumeration.inc"
uint8_t *g_mem;
static Swap swap;
void decomp_register(const Swap &s){swap=s;}
using Trace=std::array<uint32_t,36>;
static std::vector<Trace> trace;
static std::mt19937 calls;
static uint32_t mask;
static unsigned queryIndex;
static void invoke(CPU *c,uint32_t fn){
 Trace t{};t[0]=fn;std::memcpy(t.data()+1,c->r,sizeof(c->r));t[33]=c->hi;t[34]=c->lo;
 t[35]=LW(0x09f7d460);trace.push_back(t);
 const uint32_t result=fn==0xe0a38?((mask>>(queryIndex++))&1u):calls();
 for(unsigned j=2;j<=15;++j)c->r[j]=calls();
 c->hi=calls();c->lo=calls();c->r[2]=result;
 // A callee can change the turn and descriptors before the next read.
 SW(0x09f7d460,calls()&3u);
 for(unsigned p=0;p<2;++p)for(unsigned z=0;z<5;++z){
 SW(0x09f79cec+p*4012+48+z*20,calls());}
}
void libduel_eng_f_09f4c238(CPU *c){invoke(c,0xe0a38);}
void libduel_eng_f_09eb5640(CPU *c){invoke(c,0x49e40);}
uint32_t SwapCtx::callLocal(uint32_t off,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,uint32_t a4,uint32_t a5,uint32_t a6,uint32_t a7){
 const uint32_t args[]={a0,a1,a2,a3,a4,a5,a6,a7};std::memcpy(c->r+4,args,sizeof(args));invoke(c,off);return c->r[2];}
int main(){
 g_mem=static_cast<uint8_t *>(std::calloc(0x10000000,1));if(!g_mem)return 2;
 std::mt19937 rng(133);
 for(unsigned i=0;i<16384;++i){
 std::vector<uint8_t> initial(0x5000);for(auto &b:initial)b=rng();
 std::memcpy(mem_ptr(0x09f79000),initial.data(),initial.size());
 *reinterpret_cast<uint32_t *>(mem_ptr(0x09f7d460))=i&3u;std::memcpy(initial.data(),mem_ptr(0x09f79000),initial.size());
 CPU original{};original.mem=g_mem;for(auto &r:original.r)r=rng();
 original.r[0]=0;original.r[4]=(i>>2)&7u;original.r[5]=(i>>5)&7u;original.r[29]=0x08810000;
 original.hi=rng();original.lo=rng();CPU actual=original;
 mask=i&1023u;queryIndex=0;calls.seed(i);trace.clear();
 libduel_eng_f_09f24ff4(&original);const auto expectedTrace=trace;
 std::vector<uint8_t> expected(0x5000);std::memcpy(expected.data(),mem_ptr(0x09f79000),expected.size());
 uint8_t stack[32];std::memcpy(stack,mem_ptr(0x08810000-32),32);
 std::memcpy(mem_ptr(0x09f79000),initial.data(),initial.size());
 queryIndex=0;calls.seed(i);trace.clear();SwapCtx x{&actual,nullptr,0x09e6b800};swap.fn(x);
 if(expectedTrace!=trace||std::memcmp(original.r,actual.r,sizeof(actual.r))||original.hi!=actual.hi||original.lo!=actual.lo||
 std::memcmp(expected.data(),mem_ptr(0x09f79000),expected.size())||std::memcmp(stack,mem_ptr(0x08810000-32),32)){
 std::fprintf(stderr,"case %u traces %zu/%zu\n",i,expectedTrace.size(),trace.size());
 for(unsigned k=0;k<32;++k)if(original.r[k]!=actual.r[k])std::fprintf(stderr,"r%u %x %x\n",k,original.r[k],actual.r[k]);
 for(unsigned k=0;k<expectedTrace.size()&&k<trace.size();++k)for(unsigned j=0;j<36;++j)if(expectedTrace[k][j]!=trace[k][j]){std::fprintf(stderr,"call%u field%u %x %x\n",k,j,expectedTrace[k][j],trace[k][j]);return 4;}
 return 4;}
 }
 std::free(g_mem);std::puts("16384 differential cases, zero differences");
}

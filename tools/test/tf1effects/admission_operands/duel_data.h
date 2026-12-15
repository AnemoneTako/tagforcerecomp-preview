#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <cassert>
#include <stdexcept>
struct CPU { uint32_t r[32]{}; };
struct SwapCtx {
    CPU* c; uint32_t base; std::vector<uint8_t>* memory;
    uint32_t arg(int i) const { return c->r[4+i]; }
    void ret(uint32_t v) { c->r[2]=v; }
    uint32_t addr(uint32_t off) const { return base+off; }
    template<class T> T& at(uint32_t a) const {
        if(a<base || uint64_t(a-base)+sizeof(T)>memory->size()) throw std::out_of_range("address");
        return *reinterpret_cast<T*>(memory->data()+a-base);
    }
    uint32_t callLocal(uint32_t off,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,uint32_t a4,uint32_t a5,uint32_t a6,uint32_t a7);
    uint32_t callAddr(uint32_t a,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,uint32_t a4,uint32_t a5,uint32_t a6,uint32_t a7) { return callLocal(a-base,a0,a1,a2,a3,a4,a5,a6,a7); }
};
struct GuestStack { SwapCtx& x; uint32_t size; GuestStack(SwapCtx& ctx,uint32_t n):x(ctx),size(n){x.c->r[29]-=n;} ~GuestStack(){x.c->r[29]+=size;} uint32_t addr() const { return x.c->r[29]; } };
struct Swap { const char* name;const char* module;uint32_t offset;void(*fn)(SwapCtx&);bool pure=false; };
inline std::vector<Swap> registered;
struct SwapReg { explicit SwapReg(const Swap& s){registered.push_back(s);} };
namespace duel_eng { constexpr uint32_t offsetOf(uint32_t a){return a-0x09E6B800;} }

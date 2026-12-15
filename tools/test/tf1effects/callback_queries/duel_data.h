#pragma once
#include <cstdint>
#include <vector>
#include <map>
#include <array>
#include <cassert>
struct CPU { uint32_t r[32]{}; };
struct SwapCtx {
    CPU *c; uint32_t base; std::vector<uint8_t> *memory;
    uint32_t arg(int i) const { return c->r[4+i]; }
    void ret(uint32_t v) { c->r[2]=v; }
    uint32_t addr(uint32_t o) const { return base+o; }
    template<class T> T &at(uint32_t a) const {
        assert(uint64_t(a)+sizeof(T)<=memory->size());
        return *reinterpret_cast<T*>(memory->data()+a);
    }
    uint32_t callLocal(uint32_t fn,uint32_t a0,uint32_t a1,uint32_t a2,uint32_t a3,
                       uint32_t a4,uint32_t a5,uint32_t a6,uint32_t a7);
};
struct GuestStack {
    CPU *c; uint32_t n;
    GuestStack(SwapCtx &x,uint32_t size):c(x.c),n(size){c->r[29]-=n;}
    ~GuestStack(){c->r[29]+=n;}
};
struct Swap { const char *name,*module; uint32_t offset; void(*fn)(SwapCtx&); };
inline std::map<uint32_t,void(*)(SwapCtx&)> &registry(){
    static std::map<uint32_t,void(*)(SwapCtx&)> r;return r;
}
struct SwapReg { SwapReg(const Swap &s){assert(registry().emplace(s.offset,s.fn).second);} };
namespace duel_eng {
constexpr uint32_t kModuleBase=0x09E6B800;
constexpr uint32_t kDuelTurnPlayer=0x09F7D460, kDuelPhase=0x09F7D46C;
constexpr uint32_t kPlayerRecordStride=0xFAC;
constexpr uint32_t offsetOf(uint32_t a){return a-kModuleBase;}
}

/* Test double used only in a temporary directory. Not a runtime header. */
#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <stdexcept>

struct CPU {
    uint32_t r[32]{};
};

struct SwapCtx {
    CPU *c;
    uint32_t base;
    std::vector<uint32_t> *memory;

    uint32_t arg(int i) const { return c->r[4+i]; }
    void ret(uint32_t value) { c->r[2] = value; }
    uint32_t addr(uint32_t offset) const { return base + offset; }
    template<class T> T& at(uint32_t address) const {
        return *reinterpret_cast<T*>(&memory->at((address-base)/4));
    }
    uint32_t callLocal(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                       uint32_t, uint32_t, uint32_t, uint32_t);
    uint32_t callAddr(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                      uint32_t, uint32_t, uint32_t, uint32_t);
};

struct GuestStack {
    SwapCtx &x;
    uint32_t bytes;
    GuestStack(SwapCtx &context, uint32_t size) : x(context), bytes(size) {
        x.c->r[29] -= bytes;
    }
    ~GuestStack() { x.c->r[29] += bytes; }
};

struct Swap {
    const char* name;
    const char* module;
    uint32_t offset;
    void (*fn)(SwapCtx&);
    bool pure = false;
};
inline Swap registered{};
struct SwapReg {
    explicit SwapReg(const Swap &swap) { registered = swap; }
};

namespace duel_eng {
constexpr uint32_t offsetOf(uint32_t address) { return address - 0x09E6B800; }
}

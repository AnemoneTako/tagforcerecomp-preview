/* Synthetic callback fixture. No game code or assets are embedded. */
#include "effect_program.h"
#include <iostream>
#include <algorithm>
#include <cassert>

namespace {
constexpr uint32_t kContext = 0x100, kRow = 0x200;
constexpr uint32_t kFeasibility = 0x300, kCandidate = 0x400, kAlternate = 0x500;
constexpr uint32_t kActive = 0x10CE6C, kMode = 0x10CFA0;
uint32_t hasRow, hasFeas, hasCand, result, acceptAt, mutate, count;

void setArgs(CPU *cpu, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3,
             uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7) {
    const uint32_t args[] = {a0,a1,a2,a3,a4,a5,a6,a7};
    std::copy(args, args+8, cpu->r+4);
}
}

uint32_t SwapCtx::callLocal(uint32_t offset, uint32_t a0, uint32_t a1, uint32_t a2,
                            uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7) {
    assert(offset == 0x48D74 && a0 == addr(kContext) && a1 == 77 && a5 == 77);
    assert(c->r[29] == addr(0x11FFE0));
    setArgs(c,a0,a1,a2,a3,a4,a5,a6,a7);
    return hasRow ? addr(kRow) : 0;
}

uint32_t SwapCtx::callAddr(uint32_t target, uint32_t a0, uint32_t a1, uint32_t a2,
                           uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7) {
    setArgs(c,a0,a1,a2,a3,a4,a5,a6,a7);
    assert(a0 == addr(kContext));
    if (target == addr(kFeasibility)) {
        assert(a1 == 77 && at<uint32_t>(addr(kActive)) == addr(kContext));
        at<uint32_t>(addr(kActive)) = 0xAAAA;
        return result;
    }

    assert(target == addr(mutate && count ? kAlternate : kCandidate));
    assert(a1 == count/11 && a2 == count%11);
    assert(at<uint32_t>(addr(kActive)) == (count ? 0xBBBB : addr(kContext)));
    if (!count)
        assert(at<uint32_t>(addr(kMode)) == 0);

    // Check that the matcher does not republish the context or reset mode
    // between candidates, and rereads the potentially changed callback.
    at<uint32_t>(addr(kActive)) = 0xBBBB;
    at<uint32_t>(addr(kMode)) = 0x1234;
    if (mutate)
        at<uint32_t>(addr(kRow+8)) = addr(kAlternate);
    return count++ == acceptAt ? 0xFFFFFFFF : 0;
}

int main() {
    uint32_t base;
    while (std::cin >> std::hex >> base >> hasRow >> hasFeas >> hasCand
                    >> result >> acceptAt >> mutate) {
        CPU cpu{};
        std::vector<uint32_t> memory(0x120000/4);
        SwapCtx x{&cpu, base, &memory};
        count = 0;
        cpu.r[4] = x.addr(kContext);
        cpu.r[5] = 77;
        cpu.r[29] = x.addr(0x120000);
        x.at<uint32_t>(x.addr(kActive)) = 0xDEAD;
        x.at<uint32_t>(x.addr(kMode)) = 0xBEEF;
        x.at<uint32_t>(x.addr(kRow+8)) = hasCand ? x.addr(kCandidate) : 0;
        x.at<uint32_t>(x.addr(kRow+12)) = hasFeas ? x.addr(kFeasibility) : 0;

        assert(registered.offset == 0x49520 && !registered.pure);
        registered.fn(x);
        assert(cpu.r[29] == x.addr(0x120000));
        std::cout << std::hex << cpu.r[2] << ' ' << count << ' '
                  << x.at<uint32_t>(x.addr(kActive)) << ' '
                  << x.at<uint32_t>(x.addr(kMode)) << ' '
                  << x.at<uint32_t>(x.addr(kRow+8)) << '\n';
    }
}

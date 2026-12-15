// Build with a temporary local include as described in LIFE_POINT_PREDICATES.md.
#include "common/swap.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <random>

#undef HOOK
#undef TRC
#define HOOK(a) ((void)0)
#define TRC(a) ((void)0)
#include "life_point_originals.inc"

uint8_t *g_mem;
static Swap swaps[4];
static unsigned count;
void decomp_register(const Swap &s) {
    if (count == 4 || !s.pure) std::abort();
    swaps[count++] = s;
}

int main() {
    constexpr uint32_t originalBase = 0x09E6B800, source = 0x08801000;
    constexpr uint32_t records = 0x10E4EC, stride = 4012;
    constexpr uint32_t edges[] = {0, 1, 499, 500, 501, 1499, 1500, 1501, 32768, 65535,
                                  65536, 0x7ffffe0b, 0x7ffffe0c, 0x7fffffff, 0x80000000, 0xffffffff};
    const FnEntry originals[] = {
        {0x09e76f30, libduel_eng_f_09e76f30}, {0x09e77028, libduel_eng_f_09e77028},
        {0x09e815b0, libduel_eng_f_09e815b0}, {0x09e8214c, libduel_eng_f_09e8214c}
    };
    if (count != 4) return 1;
    g_mem = static_cast<uint8_t *>(std::calloc(0x0a000000, 1));
    if (!g_mem) return 2;
    std::mt19937 rng(128);
    unsigned cases = 0;
    for (auto entry : originals) {
        const Swap *swap = nullptr;
        for (auto &s : swaps)
            if (s.offset + originalBase == entry.addr) swap = &s;
        if (!swap) return 3;
        for (uint32_t base : {originalBase, 0x09000000u}) {
            unsigned outcomes[2] = {};
            constexpr unsigned gridSize = 1u << 16; // Four independent 4-bit edge indices.
            for (unsigned i = 0; i < 3 * gridSize; ++i) {
                const unsigned index = i % gridSize;
                const bool edgeCase = i < 2 * gridSize;
                CPU expected{};
                expected.mem = g_mem;
                for (auto &r : expected.r) r = rng();
                expected.r[0] = 0;
                expected.r[4] = source;
                expected.hi = rng();
                expected.lo = rng();
                // Permute all source bits, then repeat the same grid with just the owner flipped.
                const uint32_t packed = ((index * 40503u) & 0xffffu) ^ unsigned(i / gridSize == 1);
                const uint32_t payload = edgeCase
                    ? (edges[index & 15] & 0xffffu) | (edges[(index >> 4) & 15] << 16)
                    : rng();
                wr32(source, (packed << 16) | (rng() & 0xffffu));
                for (unsigned offset = 4; offset < 20; offset += 4) wr32(source + offset, rng());
                wr32(source + 20, payload);
                uint8_t context[24];
                std::memcpy(context, mem_ptr(source), sizeof(context));
                const auto own = edgeCase ? edges[(index >> 8) & 15] : uint32_t(rng());
                const auto other = edgeCase ? edges[index >> 12] : uint32_t(rng());
                const auto first = (packed & 1) ? other : own;
                const auto second = (packed & 1) ? own : other;
                wr32(originalBase + records, first);
                wr32(originalBase + records + stride, second);
                CPU actual = expected;
                entry.fn(&expected);
                if (base != originalBase) {
                    wr32(originalBase + records, ~first);
                    wr32(originalBase + records + stride, ~second);
                    wr32(base + records, first);
                    wr32(base + records + stride, second);
                    if (expected.r[4] == originalBase + records) expected.r[4] = base + records;
                }
                SwapCtx x{&actual, nullptr, base};
                swap->fn(x);
                if (std::memcmp(expected.r, actual.r, sizeof(actual.r)) || expected.hi != actual.hi ||
                    expected.lo != actual.lo || actual.r[2] > 1 ||
                    std::memcmp(context, mem_ptr(source), sizeof(context)) ||
                    rd32(base + records) != first || rd32(base + records + stride) != second) {
                    std::fprintf(stderr, "%s base=%x case=%u\n", swap->name, base, i);
                    return 4;
                }
                outcomes[packed & 1] |= 1u << actual.r[2];
                ++cases;
            }
            if (outcomes[0] != 3 || outcomes[1] != 3) return 5;
        }
    }
    std::free(g_mem);
    std::printf("%u comparisons, zero differences\n", cases);
}

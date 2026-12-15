// Compile with the local EU bodies as described in FIELD_CANDIDATE_PREDICATES.md.
#include "common/swap.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

#undef TRC
#undef HOOK
#define TRC(a) ((void)0)
#define HOOK(a) ((void)0)
#include "field_candidates.inc"

uint8_t *g_mem;
static Swap swaps[10];
static unsigned count;
void decomp_register(const Swap &s) {
    if (count == 10 || !s.pure || s.regions) std::abort();
    swaps[count++] = s;
}

int main() {
    constexpr uint32_t eu = 0x09E6B800, players = 0x10E4EC, source = 0x08801000;
    const FnEntry originals[] = {
        {0x09ebe580, libduel_eng_f_09ebe580}, {0x09ebe884, libduel_eng_f_09ebe884},
        {0x09ebfdb8, libduel_eng_f_09ebfdb8}, {0x09ec17f4, libduel_eng_f_09ec17f4},
        {0x09ec234c, libduel_eng_f_09ec234c}, {0x09ec2fc8, libduel_eng_f_09ec2fc8},
        {0x09ec3edc, libduel_eng_f_09ec3edc}, {0x09ec3f8c, libduel_eng_f_09ec3f8c},
        {0x09ec5814, libduel_eng_f_09ec5814}, {0x09ec5bc8, libduel_eng_f_09ec5bc8}
    };
    constexpr uint32_t sides[] = {0, 1, 2, 3, 0xffffffffu};
    constexpr uint32_t zones[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0xffffffffu};
    constexpr uint16_t flags[] = {0, 1, 256, 65535};
    if (count != 10) return 1;
    g_mem = static_cast<uint8_t *>(std::calloc(0x0a000000, 1));
    if (!g_mem) return 2;
    std::mt19937 rng(130);
    unsigned total = 0;
    for (auto entry : originals) {
        const Swap *swap = nullptr;
        for (auto &s : swaps)
            if (s.offset + eu == entry.addr) swap = &s;
        if (!swap) return 3;
        for (uint32_t base : {eu, 0x09000000u}) {
            unsigned outcomes[2] = {};
            for (auto side : sides) for (auto zone : zones) {
                const uint32_t player = players + (side & 1) * 4012;
                const uint32_t offset = player + 48 + zone * 20;
                for (unsigned i = 0; i < 4096; ++i) {
                    const unsigned owner = i & 1;
                    const auto event = i < 2048 ? 15u : ((i >> 4) & 63u);
                    const auto packed = (rng() & 0xf03eu) | (event << 6) | owner;
                    const auto key = rng() & 511u;
                    const auto sourceKey = key ^ ((i & 2) ? 1u : 0u);
                    const auto id = (i & 4) ? 8191u : 0u;
                    const auto coordinate = (i & 8) ? (side & 1) | ((zone & 15) << 1) : rng() & 31u;
                    wr32(source, (packed << 16) | (rng() & 65535));
                    wr32(source + 4, (rng() & ~0x7fc0u) | (sourceKey << 6));
                    wr32(source + 20, (rng() & ~0x1f0000u) | (coordinate << 16));
                    wr32(eu + offset, (rng() & 0xc03fc000u) | id | ((key & 1) << 13) | ((key >> 1) << 22));
                    wr32(eu + offset + 4, uint32_t(flags[(i >> 4) & 3]) << 16);
                    wr32(eu + offset + 8, flags[(i >> 6) & 3]);
                    uint8_t context[24], slot[20];
                    std::memcpy(context, mem_ptr(source), sizeof(context));
                    std::memcpy(slot, mem_ptr(eu + offset), sizeof(slot));

                    CPU expected{};
                    expected.mem = g_mem;
                    for (auto &r : expected.r) r = rng();
                    expected.hi = rng();
                    expected.lo = rng();
                    expected.r[0] = 0;
                    expected.r[4] = source;
                    expected.r[5] = side;
                    expected.r[6] = zone;
                    CPU actual = expected;
                    entry.fn(&expected);
                    if (base != eu) {
                        std::memcpy(mem_ptr(base + offset), slot, sizeof(slot));
                        std::memset(mem_ptr(eu + offset), 0, sizeof(slot));
                        // Only these two residual registers can be player-relative addresses.
                        for (int j : {3, 4})
                            if (expected.r[j] == eu + player || expected.r[j] == eu + players ||
                                expected.r[j] == eu + offset - 48) expected.r[j] += base - eu;
                    }
                    SwapCtx x{&actual, nullptr, base};
                    swap->fn(x);
                    if (std::memcmp(expected.r, actual.r, sizeof(actual.r)) || expected.hi != actual.hi ||
                        expected.lo != actual.lo || actual.r[2] > 1 ||
                        std::memcmp(context, mem_ptr(source), sizeof(context)) ||
                        std::memcmp(slot, mem_ptr(base + offset), sizeof(slot))) {
                        std::fprintf(stderr, "%s base=%x side=%x zone=%x case=%u\n", swap->name, base, side, zone, i);
                        return 4;
                    }
                    outcomes[owner] |= 1u << actual.r[2];
                    ++total;
                }
            }
            if (outcomes[0] != 3 || outcomes[1] != 3) return 5;
        }
    }
    std::free(g_mem);
    std::printf("%u comparisons, zero differences\n", total);
}

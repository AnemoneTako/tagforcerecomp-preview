// Standalone EU differential test. See docs/tf1effects/FIELD_OPERAND.md.
#include "common/swap.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

#undef HOOK
#undef TRC
#define HOOK(a) ((void)0)
#define TRC(a) ((void)0)
#include "field_operand_originals.inc"

uint8_t *g_mem;
static Swap validator, identity;
void decomp_register(const Swap &s) {
    if (s.offset == 0xA3174) validator = s;
    if (s.offset == 0xA3118) identity = s;
}
// Other swaps in this translation unit may call the game. Neither test subject may.
uint32_t SwapCtx::callLocal(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                            uint32_t, uint32_t, uint32_t, uint32_t) {
    std::abort();
}

int main() {
    constexpr uint32_t eu = 0x09E6B800, context = 0x08801000;
    constexpr uint32_t players = 0x10E4EC, pool = 0x10CE78, serials = 0x110458;
    constexpr uint32_t indices[] = {0, 4, 5, 6, 127, 128, 254, 255, 0xffffffff, 0x80000000,
                                    0x7fffffff, 0x7ffffff0};
    constexpr unsigned ram = 0x0a000000;
    g_mem = static_cast<uint8_t *>(std::calloc(ram, 1));
    auto *reference = static_cast<uint8_t *>(std::calloc(ram, 1));
    if (!reference || !g_mem || !validator.fn || validator.pure || !validator.regions || !identity.fn) return 1;
    std::mt19937 random(129);
    unsigned cases = 0;
    for (uint32_t base : {eu, 0x09000000u}) {
        unsigned outcomes[2] = {};
        for (unsigned scenario = 0; scenario < 12; ++scenario) {
            for (unsigned packed = 0; packed <= 0xffff; ++packed) {
                const uint32_t index = indices[scenario];
                const uint16_t token = scenario == 2 ? 127 : uint16_t(random());
                const uint32_t owner = packed & 1, zone = packed >> 1 & 15, key = packed >> 5 & 511;
                const uint32_t slot = base + players + owner * 4012 + 48 + zone * 20;
                const uint32_t outputOptions[] = {context + 32, 0, context + 4, context + 8};
                const auto output = scenario < 4 ? outputOptions[scenario % 2] : outputOptions[random() % 4];
                for (unsigned i = 0; i < 40; i += 4) wr32(context + i, random());
                g_mem[context + 6] = scenario < 4 ? 8 : uint8_t(random());
                g_mem[context + 7] = scenario < 4 ? 0 : uint8_t(random());
                std::memcpy(mem_ptr(context + 18), &token, 2);
                const auto position = int32_t(index + token - 5) % 128;
                const auto address = int32_t(index) < 5 ? context + 8 + index * 2
                                                       : base + pool + uint32_t(position) * 2;
                const uint16_t operand = uint16_t(packed);
                std::memcpy(mem_ptr(address), &operand, 2);
                const auto liveKey = scenario == 2 ? key ^ 1u : key;
                const auto id = scenario == 3 ? 0u : 4172u;
                wr32(slot, id | ((liveKey & 1) << 13) | ((liveKey >> 1) << 22));
                const auto metadata = (packed >> 14) ^ unsigned(scenario == 1);
                wr32(base + serials + key * 4, metadata << 13);

                // The oracle uses the original fixed addresses on a separate guest image.
                std::memcpy(reference + context, mem_ptr(context), 40);
                constexpr unsigned start = pool - 256, bytes = serials + 2048 - start;
                std::memcpy(reference + eu + start, mem_ptr(base + start), bytes);
                CPU expected{};
                expected.mem = reference;
                for (auto &v : expected.r) v = random();
                expected.r[0] = 0;
                expected.r[4] = context;
                expected.r[5] = index;
                expected.r[6] = output;
                expected.hi = random();
                expected.lo = random();
                CPU actual = expected;
                actual.mem = g_mem;
                SwapCtx x{&actual, nullptr, base};

                CPU oldOracle = expected, oldSwap = actual;
                SwapCtx old{&oldSwap, nullptr, base};
                libduel_eng_f_09f0e918(&oldOracle);
                identity.fn(old);
                if (oldOracle.r[2] != oldSwap.r[2]) return 2;

                Regions regions;
                validator.regions(x, regions);
                if (output ? regions != Regions{{output, 4}} : !regions.empty()) return 3;
                libduel_eng_f_09f0e974(&expected);
                if (expected.r[7] == eu + players && expected.r[6] >= eu + players &&
                    expected.r[6] < eu + players + 2 * 4012) {
                    for (int i : {4, 6, 7})
                        if (expected.r[i] >= eu + players) expected.r[i] += base - eu;
                }
                validator.fn(x);
                if (std::memcmp(expected.r, actual.r, sizeof(actual.r)) || expected.hi != actual.hi ||
                    expected.lo != actual.lo || std::memcmp(reference + context, mem_ptr(context), 40) ||
                    std::memcmp(reference + eu + start, mem_ptr(base + start), bytes)) {
                    std::fprintf(stderr, "base=%x scenario=%u packed=%x\n", base, scenario, packed);
                    return 4;
                }
                outcomes[owner] |= 1u << actual.r[2];
                ++cases;
            }
        }
        if (outcomes[0] != 3 || outcomes[1] != 3) return 5;
    }
    std::free(reference);
    std::free(g_mem);
    std::printf("%u validator and %u identity comparisons, zero differences\n", cases, cases);
}

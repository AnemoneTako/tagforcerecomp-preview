// Compile with the local EU bodies as described in
// REMAINING_LEAF_PREDICATES.md.
#include "common/swap.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

#undef TRC
#undef HOOK
#define TRC(a) ((void)0)
#define HOOK(a) ((void)0)
#include "remaining_leaf.inc"

uint8_t *g_mem;
static Swap swaps[10];
static unsigned count;
void decomp_register(const Swap &s) {
  if (count == 10 || !s.pure || s.regions)
    std::abort();
  swaps[count++] = s;
}

int main() {
  constexpr uint32_t eu = 0x09e6b800, source = 0x08801000;
  const FnEntry originals[] = {{0x09e780d0, libduel_eng_f_09e780d0},
                               {0x09ed718c, libduel_eng_f_09ed718c},
                               {0x09edf108, libduel_eng_f_09edf108},
                               {0x09ee0a8c, libduel_eng_f_09ee0a8c},
                               {0x09ee1314, libduel_eng_f_09ee1314}};
  g_mem = static_cast<uint8_t *>(std::calloc(0x10000000, 1));
  if (!g_mem)
    return 2;
  std::mt19937 rng(13511);
  unsigned total = 0;
  for (auto entry : originals) {
    const Swap *swap = nullptr;
    for (auto &s : swaps)
      if (s.offset + eu == entry.addr)
        swap = &s;
    if (!swap)
      return 3;
    for (uint32_t base : {eu, 0x09000000u})
      for (unsigned owner = 0; owner < 2; ++owner)
        for (unsigned zone = 0; zone < 32; ++zone)
          for (unsigned i = 0; i < 128; ++i) {
            for (unsigned j = 0; j < 8400; j += 4) {
              const uint32_t v = rng();
              std::memcpy(mem_ptr(eu + 0x10e4ec + j), &v, 4);
            }
            for (unsigned j = 0; j < 192; j += 4) {
              const uint32_t v = rng();
              std::memcpy(mem_ptr(eu + 0x10c590 + j), &v, 4);
            }
            const uint32_t selected = (i % 3 == 0)   ? UINT32_MAX
                                      : (i % 3 == 1) ? 0x40000000u
                                                     : zone,
                           flag = (i & 1) ? 0u : 1u;
            std::memcpy(mem_ptr(eu + 0x10c5c0), &selected, 4);
            std::memcpy(mem_ptr(eu + 0x10c5a8), &flag, 4);
            const uint32_t a = (i & 8) ? 1u - owner : owner,
                           b = (i & 16) ? owner : 1u - owner;
            std::memcpy(mem_ptr(eu + 0x10c5a0), &a, 4);
            std::memcpy(mem_ptr(eu + 0x10c5a4), &b, 4);
            const uint32_t scanCount = i % 9;
            std::memcpy(mem_ptr(eu + 0x10cfb0), &scanCount, 4);
            for (unsigned j = 0; j < 9; ++j) {
              const uint8_t codes[] = {6, 7, 8, 31, 32, 33, 0, 255};
              mem_ptr(eu + 0x10c9e0 + 1496 + j)[0] = codes[(i + j) % 8];
              const uint32_t packed = rng();
              std::memcpy(mem_ptr(eu + 0x10c9e0 + 1528 + j * 4), &packed, 4);
            }
            const uint32_t phase = (i >> 2) & 7u, turn = (i >> 5) & 3u;
            std::memcpy(mem_ptr(eu + 0x111c6c), &phase, 4);
            std::memcpy(mem_ptr(eu + 0x111c60), &turn, 4);
            const auto key = rng() & 511u, other = key ^ ((i & 1) ? 1u : 0u);
            const uint32_t relative = 0x10e4ec + owner * 4012 + 48 + zone * 20;
            uint8_t context[24], slot[20];
            for (auto &b : context)
              b = rng();
            for (auto &b : slot)
              b = rng();
            context[2] =
                static_cast<uint8_t>((zone << 1) | owner | (rng() & 192u));
            const uint16_t events[] = {13, 18, 19, 20, 22, 27, 0, 63};
            const uint16_t event = events[(i >> 2) % 8];
            const uint16_t header =
                static_cast<uint16_t>((uint16_t(context[3]) << 8) | context[2]);
            const uint16_t tagged =
                static_cast<uint16_t>((header & ~0xfc0u) | (event << 6));
            std::memcpy(context + 2, &tagged, 2);
            for (unsigned side = 0; side < 2; ++side)
              for (uint32_t off :
                   {0x10e4fcu, 0x10e4f8u, 0x10e508u, 0x10e500u}) {
                const uint32_t v = (i >> 3) % 6;
                std::memcpy(mem_ptr(eu + off + side * 4012), &v, 4);
              }
            uint16_t serial =
                static_cast<uint16_t>((key << 6) | (rng() & 0x803fu));
            std::memcpy(context + 4, &serial, 2);
            const uint32_t packed = (rng() & 0xc03fc000u) |
                                    ((other & 1) << 13) | ((other >> 1) << 22);
            std::memcpy(slot, &packed, 4);
            const uint16_t defense =
                (i & 2) ? static_cast<uint16_t>(rng() | 1) : 0;
            std::memcpy(slot + 8, &defense, 2);
            if (i & 4)
              std::memset(context + 20, 0, 4);
            std::memcpy(mem_ptr(source), context, 24);
            std::memcpy(mem_ptr(eu + relative), slot, 20);
            const uint32_t selectedSlot =
                eu + 0x10e51c + owner * 4012 + selected * 20;
            const uint16_t occupied = (i & 32) ? 4172 : 0;
            std::memcpy(mem_ptr(selectedSlot), &occupied, 2);
            const uint16_t face = (i & 64) ? 256 : 0;
            std::memcpy(mem_ptr(selectedSlot + 6), &face, 2);
            std::memcpy(mem_ptr(selectedSlot + 8), &face, 2);
            std::memcpy(slot, mem_ptr(eu + relative), 20);
            CPU expected{};
            expected.mem = g_mem;
            for (auto &r : expected.r)
              r = rng();
            expected.r[0] = 0;
            expected.r[4] = source;
            expected.r[5] = (i & 1) ? source + 32 : 0;
            std::memcpy(mem_ptr(source + 32), context, 2);
            if (i & 2)
              mem_ptr(source + 32)[0] ^= 1;
            expected.hi = rng();
            expected.lo = rng();
            CPU actual = expected;
            if (base != eu) {
              std::memcpy(mem_ptr(base + 0x10e4ec), mem_ptr(eu + 0x10e4ec),
                          8400);
              std::memcpy(mem_ptr(base + 0x111c60), mem_ptr(eu + 0x111c60), 16);
              std::memcpy(mem_ptr(base + 0x10c590), mem_ptr(eu + 0x10c590),
                          192);
              std::memcpy(mem_ptr(base + 0x10c9e0), mem_ptr(eu + 0x10c9e0),
                          1600);
            }
            entry.fn(&expected);
            if (base != eu) {
              std::memcpy(mem_ptr(base + relative), slot, 20);
              std::memset(mem_ptr(eu + relative), 0, 20);
              if (entry.addr == 0x09e780d0)
                expected.r[13] += base - eu;
              if (entry.addr == 0x09ed718c && expected.r[4] >= eu + 0x10e4ec &&
                  expected.r[4] <= eu + 0x10e4ec + 4012)
                expected.r[4] += base - eu;
            }

            SwapCtx x{&actual, nullptr, base};
            swap->fn(x);
            if (std::memcmp(expected.r, actual.r, sizeof(actual.r)) ||
                expected.hi != actual.hi || expected.lo != actual.lo ||
                std::memcmp(context, mem_ptr(source), 24) ||
                std::memcmp(slot, mem_ptr(base + relative), 20)) {
              std::fprintf(stderr, "%x %x %u %u %u\n", entry.addr, base, owner,
                           zone, i);
              for (unsigned j = 0; j < 32; ++j)
                if (expected.r[j] != actual.r[j])
                  std::fprintf(stderr, "r%u expected=%x actual=%x\n", j,
                               expected.r[j], actual.r[j]);
              return 4;
            }
            ++total;
          }
  }
  std::free(g_mem);
  std::printf("%u comparisons, zero differences\n", total);
}

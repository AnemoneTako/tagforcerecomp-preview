#include "common/swap.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>
#undef TRC
#undef HOOK
#define TRC(a) ((void)0)
#define HOOK(a) ((void)0)
#include "field_effect_originals.inc"
uint8_t *g_mem;
static std::vector<Swap> &registeredSwaps() {
  static std::vector<Swap> values;
  return values;
}
void decomp_register(const Swap &s) { registeredSwaps().push_back(s); }
static void word(uint32_t a, uint32_t v) { std::memcpy(mem_ptr(a), &v, 4); }
static void half(uint32_t a, uint16_t v) { std::memcpy(mem_ptr(a), &v, 2); }
int main() {
  constexpr uint32_t eu = 0x09e6b800, table = 0x10e4ec, effects = 0x110c58,
                     ids = 0x110458;
  const FnEntry originals[] = {{0x09f457c8, libduel_eng_f_09f457c8},
                               {0x09f459dc, libduel_eng_f_09f459dc},
                               {0x09f46678, libduel_eng_f_09f46678},
                               {0x09f4a8fc, libduel_eng_f_09f4a8fc}};
  const uint32_t players[] = {0, 1, 2, 3, UINT32_MAX};
  const uint32_t zones[] = {0, 1, 4, 10, UINT32_MAX, 0x40000000u};
  const uint16_t chain[] = {1, 2, 7, 31, 255, 511};
  g_mem = static_cast<uint8_t *>(std::calloc(0x10000000, 1));
  if (!g_mem)
    return 2;
  std::mt19937 rng(13509);
  unsigned total = 0;
  std::array<uint8_t, 0x4000> before;
  for (auto entry : originals) {
    const Swap *swap = nullptr;
    for (auto &s : registeredSwaps())
      if (s.offset + eu == entry.addr)
        swap = &s;
    if (!swap)
      return 3;
    for (uint32_t base : {eu, 0x09000000u})
      for (unsigned i = 0; i < 8192; ++i) {
        for (unsigned j = 0; j < before.size(); j += 4) {
          const uint32_t value = rng();
          std::memcpy(before.data() + j, &value, 4);
        }
        std::memcpy(mem_ptr(eu + table), before.data(), before.size());
        const auto player = players[i % 5], zone = zones[(i >> 3) % 6];
        const uint32_t slot = eu + table + (player & 1) * 4012 + 48 + zone * 20;
        const uint32_t count = i % 7;
        for (unsigned j = 0; j < count; ++j) {
          const auto address = eu + effects + chain[j] * 8;
          half(address, static_cast<uint16_t>(rng()));
          mem_ptr(address + 2)[0] =
              static_cast<uint8_t>((rng() & 240) | ((i + j) & 15));
          half(address + 4, static_cast<uint16_t>(rng()));
          half(address + 6, j + 1 < count ? chain[j + 1] : 0);
        }
        const auto selected =
            count ? eu + effects + chain[(i >> 5) % count] * 8 : eu + effects;
        uint16_t code, value;
        std::memcpy(&code, mem_ptr(selected), 2);
        std::memcpy(&value, mem_ptr(selected + 4), 2);
        word(slot, (i & 8) ? 4172 : 0);
        half(slot + 10, count ? chain[0] : 0);
        CPU expected{};
        expected.mem = g_mem;
        for (auto &r : expected.r)
          r = rng();
        expected.r[0] = 0;
        expected.r[4] = player;
        expected.r[5] = zone;
        expected.r[6] = (i & 16) ? code & 255u : players[(i >> 7) % 5];
        expected.r[7] = (i & 32) ? code >> 8 : UINT32_MAX;
        if (entry.addr == 0x09f46678) {
          expected.r[6] = (i & 16) ? code : UINT32_MAX;
          expected.r[7] = (i & 32) ? value : UINT32_MAX;
        }
        if (entry.addr == 0x09f4a8fc) {
          const uint32_t requested = (i & 1) ? i & 8191u : UINT32_MAX;
          expected.r[4] = requested;
          for (unsigned j = 0; j < 512; ++j)
            word(eu + ids + j * 4,
                 ((i & 4) ? rng() & 8191u : 0u) | ((j % 3 == 0) ? 0x8000 : 0));
          const auto index = (i >> 2) % 512;
          half(eu + ids + index * 4,
               static_cast<uint16_t>((i & 8191u) | ((i & 2) ? 0x8000u : 0)));
        }
        expected.hi = rng();
        expected.lo = rng();
        CPU actual = expected;
        std::memcpy(before.data(), mem_ptr(eu + table), before.size());
        entry.fn(&expected);
        if (std::memcmp(before.data(), mem_ptr(eu + table), before.size()))
          return 5;
        if (base != eu) {
          std::memcpy(mem_ptr(base + table), before.data(), before.size());
          std::vector<unsigned> pointerRegs;
          if (entry.addr == 0x09f457c8)
            pointerRegs = {4, 5, 6, 7};
          if (entry.addr == 0x09f459dc)
            pointerRegs = {4, 5};
          if (entry.addr == 0x09f46678)
            pointerRegs = {3, 4, 5};
          if (entry.addr == 0x09f4a8fc)
            pointerRegs = {3, 5};
          for (auto j : pointerRegs)
            if (expected.r[j] >= eu + table &&
                expected.r[j] < eu + table + 0x4000)
              expected.r[j] += base - eu;
        }
        SwapCtx x{&actual, nullptr, base};
        swap->fn(x);
        if (std::memcmp(expected.r, actual.r, sizeof(actual.r)) ||
            expected.hi != actual.hi || expected.lo != actual.lo ||
            std::memcmp(before.data(), mem_ptr(base + table), before.size())) {
          std::fprintf(stderr, "entry %x base%x case%u\n", entry.addr, base, i);
          for (unsigned k = 0; k < 32; ++k)
            if (expected.r[k] != actual.r[k])
              std::fprintf(stderr, "r%u %x %x\n", k, expected.r[k],
                           actual.r[k]);
          return 4;
        }
        ++total;
      }
  }
  std::free(g_mem);
  std::printf("%u differential cases, zero differences\n", total);
}

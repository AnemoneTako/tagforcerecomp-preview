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
#include "early_originals.inc"
uint8_t *g_mem;
static std::vector<Swap> &registeredSwaps() {
  static std::vector<Swap> values;
  return values;
}
void decomp_register(const Swap &s) { registeredSwaps().push_back(s); }
static void word(uint32_t a, uint32_t v) { std::memcpy(mem_ptr(a), &v, 4); }
static void half(uint32_t a, uint16_t v) { std::memcpy(mem_ptr(a), &v, 2); }
int main() {
  constexpr uint32_t eu = 0x09e6b800, source = 0x08801000, operand = 0x08802000,
                     table = 0x10e4ec;
  const FnEntry originals[] = {{0x09e76f8c, libduel_eng_f_09e76f8c},
                               {0x09e778c0, libduel_eng_f_09e778c0},
                               {0x09e78790, libduel_eng_f_09e78790},
                               {0x09e78ef8, libduel_eng_f_09e78ef8},
                               {0x09e7af80, libduel_eng_f_09e7af80},
                               {0x09e7bb88, libduel_eng_f_09e7bb88},
                               {0x09e7c288, libduel_eng_f_09e7c288},
                               {0x09e82a98, libduel_eng_f_09e82a98},
                               {0x09e867fc, libduel_eng_f_09e867fc}};
  const uint32_t boundaries[] = {0, 1,          2,           3,
                                 4, 0x7fffffff, 0x80000000u, UINT32_MAX};
  const uint16_t fieldIds[] = {0, 4340, 5982, 8191};
  g_mem = static_cast<uint8_t *>(std::calloc(0x10000000, 1));
  if (!g_mem)
    return 2;
  std::mt19937 rng(135);
  unsigned total = 0;
  for (auto entry : originals) {
    const Swap *swap = nullptr;
    for (auto &s : registeredSwaps())
      if (s.offset + eu == entry.addr)
        swap = &s;
    if (!swap)
      return 3;
    for (uint32_t base : {eu, 0x09000000u})
      for (unsigned i = 0; i < 65536; ++i) {
        uint8_t context[24], other[24];
        for (auto &b : context)
          b = rng();
        for (auto &b : other)
          b = rng();
        const uint16_t header =
            static_cast<uint16_t>((i & 1) | (((i >> 1) & 63) << 6));
        std::memcpy(context + 2, &header, 2);
        const uint16_t id = static_cast<uint16_t>(i);
        std::memcpy(other, &id, 2);
        other[2] = static_cast<uint8_t>(i >> 1);
        std::memcpy(mem_ptr(source), context, 24);
        std::memcpy(mem_ptr(operand), other, 24);
        for (unsigned p = 0; p < 2; ++p) {
          const auto record = eu + table + p * 4012;
          for (unsigned j = 0; j < 28; ++j)
            word(record + j * 4, rng());
          for (unsigned z = 0; z < 11; ++z) {
            const auto slot = record + 48 + z * 20;
            word(slot, ((i >> (z % 8)) & 1) ? 4172 : 0);
            word(slot + 6, (i & (1u << (z % 8))) ? 0x1000100u : 0);
            word(slot + 16, ((i >> (z % 12)) & 1) << 20);
          }
          word(record, boundaries[(i >> (p + 1)) & 7]);
          word(record + 16, boundaries[(i >> (p + 2)) & 7]);
          word(record + 12, boundaries[(i >> (p + 3)) & 7]);
          word(record + 20, boundaries[(i >> (p + 4)) & 7]);
          half(record + 248, fieldIds[(i >> (p + 3)) & 3]);
        }
        const uint32_t playerA = (i >> 2) & 3, playerB = (i >> 4) & 3;
        const uint32_t zoneA = (i & 1) ? UINT32_MAX : (i >> 6) % 11,
                       zoneB = (i & 2) ? 0x40000000u : (i >> 10) % 11;
        word(eu + 0x10c5a0, playerA);
        word(eu + 0x10c5a4, playerB);
        word(eu + 0x10c5bc, zoneA);
        word(eu + 0x10c5c0, zoneB);
        word(eu + 0x10c5a8, boundaries[(i >> 8) & 7]);
        const uint32_t phase = (i >> 7) & 7;
        word(eu + 0x111c6c, phase);
        word(eu + 0x111c60, (i >> 5) & 3);
        word(eu + 0x110444, rng());
        uint8_t tableBefore[8400];
        std::memcpy(tableBefore, mem_ptr(eu + table), 8400);
        CPU expected{};
        expected.mem = g_mem;
        for (auto &r : expected.r)
          r = rng();
        expected.r[0] = 0;
        expected.r[4] = source;
        expected.r[5] = (entry.addr == 0x09e7af80 || (i & 8)) ? operand : 0;
        expected.hi = rng();
        expected.lo = rng();
        CPU actual = expected;
        entry.fn(&expected);
        if (base != eu) {
          std::memcpy(mem_ptr(base + table), tableBefore, 8400);
          std::memcpy(mem_ptr(base + 0x10c590), mem_ptr(eu + 0x10c590), 192);
          std::memcpy(mem_ptr(base + 0x111c60), mem_ptr(eu + 0x111c60), 16);
          std::memcpy(mem_ptr(base + 0x110444), mem_ptr(eu + 0x110444), 4);
          if (entry.addr == 0x09e76f8c && playerA != playerB) {
            expected.r[4] += base - eu;
            expected.r[5] += base - eu;
          }
          if (entry.addr == 0x09e778c0 && phase == 5) {
            expected.r[5] += base - eu;
            expected.r[6] += base - eu;
          }
          if (entry.addr == 0x09e867fc) {
            expected.r[4] += base - eu;
            expected.r[5] += base - eu;
          }
        }
        SwapCtx x{&actual, nullptr, base};
        swap->fn(x);
        if (std::memcmp(expected.r, actual.r, sizeof(actual.r)) ||
            expected.hi != actual.hi || expected.lo != actual.lo ||
            std::memcmp(context, mem_ptr(source), 24) ||
            std::memcmp(other, mem_ptr(operand), 24) ||
            std::memcmp(tableBefore, mem_ptr(base + table), 8400)) {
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
